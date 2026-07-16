#pragma once

#include <vector>
#include <utility>
class FlatIndex
{
public:
    void add(const std::vector<std::vector<float>> &vectors);

    std::vector<std::pair<int, float>> search(
        const std::vector<float> &query,
        int k);

    std::vector<std::pair<int, float>> parallel_search(
        const std::vector<float> &query,
        int k, int num_threads);

private:
    size_t dim_;
    std::vector<float> vectors_;
    // std::vector<float> magnitudes_;
};