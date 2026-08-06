#include "IVFIndex.h"
#include <vector>
#include <stdexcept>
#include "Calc.h"
#include <queue>
#include <random>
#include <unordered_set>
#include <iostream>
constexpr float EPSILON = 1e-4f;
constexpr int MAX_ITERATIONS = 100;
IVFIndex::IVFIndex(size_t nlist, size_t nprobe) : nlist_(nlist), nprobe_(nprobe) {}
void IVFIndex::store(const std::vector<std::vector<float>> &vectors)
{
    if (vectors.empty())
    {
        throw std::invalid_argument("No vectors have been passed");
    }
    if (vectors_.empty())
    {
        dim_ = vectors[0].size();
    }
    vectors_.reserve(vectors_.size() + dim_ * vectors.size());
    for (const auto &vector : vectors)
    {
        if (vector.size() != dim_)
        {
            throw std::invalid_argument("The dimension of all vectors must be the same");
        }
        auto normalized = vector;
        float *norm = normalized.data();
        Calc::normalize(norm, dim_);
        vectors_.insert(vectors_.end(), normalized.begin(), normalized.end());
    }
}
void IVFIndex::build(const std::vector<std::vector<float>> &vectors)
{
    centroidIndex = FlatIndex();
    store(vectors);
    size_t numVectors = vectors_.size() / dim_;
    if (nlist_ > numVectors)
    {
        throw std::invalid_argument("nlist cannot exceed the number of vectors.");
    }
    // Now I do KMeans
    std::vector<float> centroids(nlist_ * dim_);

    // now I need to randomly assign centroids from the vectors we have , I can randomly choose the indices
    // and then assign the vectors at those indices.
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(0, static_cast<int>(numVectors) - 1);
    std::unordered_set<int> chosen;
    while (chosen.size() < nlist_)
    {
        int idx = dist(gen);
        if (chosen.find(idx) != chosen.end())
        {
            continue;
        }
        chosen.insert(idx);
    }
    int centroidIdx = 0;
    for (int idx : chosen)
    {
        const float *src = vectors_.data() + idx * dim_;
        float *dst = centroids.data() + centroidIdx * dim_;
        std::copy(src, src + dim_, dst);
        centroidIdx++;
    }
    // Ok now I have finished initializing the centroids, now I have to start assigning vectors to centroids ,
    // and update the centroid of the clusters.
    for (int iter = 0; iter < MAX_ITERATIONS; ++iter)
    {
        std::vector<float> centroidsNxt(nlist_ * dim_);
        std::vector<std::vector<int>> clusterAssignments(nlist_);
        for (size_t idx = 0; idx < numVectors; idx++)
        {
            const float *vec = vectors_.data() + idx * dim_;
            float score = -std::numeric_limits<float>::infinity();
            size_t ind;
            for (size_t cluster = 0; cluster < nlist_; cluster++)
            {
                const float *centroid = centroids.data() + cluster * dim_;
                float temp = Calc::dot_product(vec, centroid, dim_);
                if (temp > score)
                {
                    ind = cluster;
                    score = temp;
                }
            }
            clusterAssignments[ind].emplace_back(idx);
            float *dst = centroidsNxt.data() + ind * dim_;
            std::transform(dst, dst + dim_, vec, dst, std::plus<float>());
        }
        // Now I will divide the centroidsNxt with the number of elements in the cluster.
        for (size_t cluster = 0; cluster < clusterAssignments.size(); cluster++)
        {
            int sz = static_cast<int>(clusterAssignments[cluster].size());
            if (sz != 0)
            {
                float *vec = centroidsNxt.data() + cluster * dim_;
                for (size_t dim = 0; dim < dim_; dim++)
                {
                    vec[dim] /= sz;
                }
                Calc::normalize(vec, dim_);
            }
            else
            {
                float *dst = centroidsNxt.data() + cluster * dim_;
                float *src = centroids.data() + cluster * dim_;
                std::copy(src, src + dim_, dst);
            }
        }
        // Now I compare centroidsNxt with centroids for convergence criterion
        float *vec = centroids.data();
        float *nvec = centroidsNxt.data();
        float diff = Calc::dot_product(vec, nvec, dim_);
        for (size_t cluster = 1; cluster < clusterAssignments.size(); cluster++)
        {
            vec += dim_;
            nvec += dim_;
            diff = std::min(diff, Calc::dot_product(vec, nvec, dim_));
        }
        std::swap(centroids, centroidsNxt);
        if (1.0f - diff < EPSILON)
        {
            inverted_lists_ = std::move(clusterAssignments);
            break;
        }
    }
    size_t total = 0;
    for (auto &v : inverted_lists_)
        total += v.size();
    std::cout << "Debugging...\n";
    std::cout << total << '\n';
    std::vector<std::vector<float>> centroidVectors;
    centroidVectors.reserve(nlist_);
    for (size_t i = 0; i < nlist_; i++)
    {
        const float *src = centroids.data() + i * dim_;
        centroidVectors.emplace_back(src, src + dim_);
    }
    centroidIndex.build(centroidVectors);
}
std::vector<std::pair<int, float>> IVFIndex::search(const std::vector<float> &query, int k)
{
    if (vectors_.empty())
    {
        return {};
    }
    if (query.empty())
    {
        return {};
    }
    if (query.size() != dim_)
    {
        throw std::invalid_argument("Dimension Mismatch");
    }
    if (k <= 0)
    {
        throw std::invalid_argument("Ensure that argument 'k' is positive");
    }
    auto normalizedQuery = query;
    float *normquery = normalizedQuery.data();
    Calc::normalize(normquery, dim_);
    std::vector<std::pair<int, float>> nearestClusters = centroidIndex.search(query, static_cast<int>(nprobe_));
    std::priority_queue<
        std::pair<float, int>,
        std::vector<std::pair<float, int>>,
        std::greater<std::pair<float, int>>>
        topKHeap;
    for (auto [cluster, _] : nearestClusters)
    {
        for (int idx : inverted_lists_[cluster])
        {
            const float *vec = vectors_.data() + idx * dim_;
            float score = Calc::dot_product(normquery, vec, dim_);
            if (topKHeap.size() < k)
            {
                topKHeap.push({score, idx});
            }
            else
            {
                if (topKHeap.top().first < score)
                {
                    topKHeap.pop();
                    topKHeap.push({score, idx});
                }
            }
        }
    }
    std::vector<std::pair<int, float>> topKsimilar;
    topKsimilar.reserve(k);
    while (!topKHeap.empty())
    {
        auto [similarity, index] = topKHeap.top();
        topKHeap.pop();
        topKsimilar.emplace_back(index, similarity);
    }
    std::reverse(topKsimilar.begin(), topKsimilar.end());
    return topKsimilar;
}