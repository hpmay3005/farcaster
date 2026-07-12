#include "FlatIndex.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <queue>
#include "Calc.h"
void FlatIndex::add(const std::vector<std::vector<float>> &vectors)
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
        Calc::normalize(normalized);
        vectors_.insert(vectors_.end(), normalized.begin(), normalized.end());
    }
}
std::vector<std::pair<int, float>> FlatIndex::search(const std::vector<float> &query, int k)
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
    std::priority_queue<
        std::pair<float, int>,
        std::vector<std::pair<float, int>>,
        std::greater<std::pair<float, int>>>
        topKHeap;
    auto normalizedQuery = query;
    Calc::normalize(normalizedQuery);
    for (size_t index = 0; index < vectors_.size() / dim_; index++)
    {
        float current_similarity = 0.0f;
        const float *vec = vectors_.data() + index * dim_;
        for (size_t dimension = 0; dimension < dim_; dimension++)
        {
            current_similarity += normalizedQuery[dimension] * vec[dimension];
        }
        if ((int)index < k)
        {
            topKHeap.push({current_similarity, static_cast<int>(index)});
        }
        else
        {
            if (topKHeap.top().first < current_similarity)
            {
                topKHeap.pop();
                topKHeap.push({current_similarity, static_cast<int>(index)});
            }
        }
    }
    std::vector<std::pair<int, float>> topKsimilar;
    size_t K = std::min(static_cast<size_t>(k), vectors_.size() / dim_);
    topKsimilar.reserve(K);
    while (!topKHeap.empty())
    {
        auto [similarity, index] = topKHeap.top();
        topKHeap.pop();
        topKsimilar.emplace_back(index, similarity);
    }
    std::reverse(topKsimilar.begin(), topKsimilar.end());
    return topKsimilar;
}
/*
Currently writing the brute force approach to the vector search problem.
I need to find out the cosine similarity between the query vector and the
vectors_ vector , then I sort them in descending order and return the indices of the
k most similar/nearest vectors.
Cosine similarity : A.B/|A|.|B|

I already see optimizations in my code :
-> I don't need to sort and then choose top k that is naive , I can use heaps
to make the algorithm much faster
-> Using a vector of vectors is bad memory wise considering all vectors have
the same dimension , we can use a single 1D vector for this .
*/