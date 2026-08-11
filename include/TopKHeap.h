#pragma once
#include <cmath>
#include <vector>
#include <algorithm>
#include <queue>
#include "FlatIndex.h"
#include <utility>
#include "Calc.h"
namespace TopKHeap
{
    inline std::vector<std::pair<float, int>> localTopk(
        const float *query, const float *vectors,
        int dim, int start, int end, int k)
    {
        std::priority_queue<std::pair<float, int>,
                            std::vector<std::pair<float, int>>,
                            std::greater<>>
            heap;
        for (int i = start; i < end; i++)
        {
            const float *vec = vectors + i * dim;
            float score = Calc::dot_product(query, vec, dim);
            if ((int)heap.size() < k)
            {
                heap.push({score, i});
            }
            else if (score > heap.top().first)
            {
                heap.pop();
                heap.push({score, i});
            }
        }
        std::vector<std::pair<float, int>> result;
        while (!heap.empty())
        {
            result.push_back(heap.top());
            heap.pop();
        }
        return result;
    }
}