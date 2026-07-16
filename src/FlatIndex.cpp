#include "FlatIndex.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <queue>
#include "Calc.h"
#include <thread>
#include "TopKHeap.h"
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
        float *norm = normalized.data();
        Calc::normalize(norm, dim_);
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
    float *normquery = normalizedQuery.data();
    Calc::normalize(normquery, dim_);
    for (size_t index = 0; index < vectors_.size() / dim_; index++)
    {
        const float *vec = vectors_.data() + index * dim_;
        float current_similarity = Calc::dot_product(normquery, vec, dim_);
        if (index < static_cast<size_t>(k))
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

std::vector<std::pair<int, float>> FlatIndex::parallel_search(const std::vector<float> &query, int k, int num_threads)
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
    std::vector<std::thread> threads;
    threads.reserve(num_threads);
    std::vector<std::vector<std::pair<float, int>>> partial_results(num_threads);
    size_t num_vectors = vectors_.size() / dim_;
    int chunk_size = (static_cast<int>(num_vectors) + num_threads - 1) / num_threads;
    auto query__ = query;
    float *normalizeQuery = query__.data();
    Calc::normalize(normalizeQuery, dim_);
    const float *query_ = normalizeQuery;
    const float *vectors = vectors_.data();
    for (int t = 0; t < num_threads; t++)
    {
        int start = t * chunk_size;
        int end = std::min(start + chunk_size, static_cast<int>(num_vectors));
        if (start >= end)
            continue;
        threads.emplace_back([&, start, end, t]()
                             { partial_results[t] = TopKHeap::localTopk(query_, vectors, dim_, start, end, k); });
    }
    for (auto &th : threads)
    {
        th.join();
    }
    std::vector<std::pair<float, int>> merged;
    merged.reserve(k * num_threads);
    for (auto &partial : partial_results)
        merged.insert(merged.end(), partial.begin(), partial.end());
    std::partial_sort(merged.begin(),
                      merged.begin() + std::min<size_t>(k, merged.size()),
                      merged.end(),
                      [](const auto &a, const auto &b)
                      { return a.first > b.first; });
    if (merged.size() > static_cast<size_t>(k))
        merged.resize(k);
    std::vector<std::pair<int, float>> result;
    result.reserve(merged.size());
    for (auto &[score, idx] : merged)
        result.emplace_back(idx, score);
    return result;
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