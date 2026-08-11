#pragma once
#include "FlatIndex.h"
#include <vector>
#include <cstddef>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <set>
constexpr float LOW = -1.0f;
constexpr float HIGH = 1.0f;
constexpr long long DIM = 128;
constexpr long long NUM_QUERIES = 100;
constexpr long long NUM_VECTORS = 100000;
constexpr int K = 10;
constexpr int NUM_RUNS = 10;
namespace benchmarkDetail
{
    inline std::vector<std::vector<float>> generateRandomVectors(size_t n, size_t dim)
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(LOW, HIGH);
        std::vector<std::vector<float>> out;
        out.reserve(n);
        for (size_t i = 0; i < n; i++)
        {
            std::vector<float> vec;
            vec.reserve(dim);
            for (size_t j = 0; j < dim; j++)
                vec.emplace_back(dist(rng));
            out.emplace_back(std::move(vec));
        }
        return out;
    }

    inline std::vector<std::vector<float>> generateRandomQueries(size_t n, size_t dim)
    {
        std::mt19937 rng(1337);
        std::uniform_real_distribution<float> dist(LOW, HIGH);
        std::vector<std::vector<float>> out;
        out.reserve(n);
        for (size_t i = 0; i < n; i++)
        {
            std::vector<float> vec;
            vec.reserve(dim);
            for (size_t j = 0; j < dim; j++)
                vec.emplace_back(dist(rng));
            out.emplace_back(std::move(vec));
        }
        return out;
    }
    inline double mean(const std::vector<double> &values)
    {
        return std::accumulate(values.begin(), values.end(), 0.0) /
               values.size();
    }

    inline double median(std::vector<double> values)
    {
        std::sort(values.begin(), values.end());
        size_t n = values.size();
        if (n % 2 == 0)
            return (values[n / 2 - 1] + values[n / 2]) / 2.0;

        return values[n / 2];
    }

    inline double standardDeviation(const std::vector<double> &values)
    {
        double m = mean(values);
        double var = 0.0;
        for (double x : values)
            var += (x - m) * (x - m);
        var /= values.size();
        return std::sqrt(var);
    }

    inline int intersection(const std::vector<std::pair<int, float>> &bf, const std::vector<std::pair<int, float>> &ann)
    {
        std::set<int> st;
        for (auto [idx, score] : bf)
        {
            st.insert(idx);
        }
        int matches = 0;
        for (auto [idx, score] : ann)
        {
            if (st.count(idx))
            {
                matches++;
            }
        }
        return matches;
    }
}
template <typename Index>
void benchmark(Index &index)
{
    auto vectors = benchmarkDetail::generateRandomVectors(NUM_VECTORS, DIM);
    auto warm_up = benchmarkDetail::generateRandomQueries(NUM_QUERIES, DIM);
    auto actual = benchmarkDetail::generateRandomQueries(NUM_QUERIES, DIM);
    FlatIndex flat;
    auto build_start = std::chrono::high_resolution_clock::now();
    index.build(vectors);
    auto build_end = std::chrono::high_resolution_clock::now();
    flat.build(vectors);
    auto build_time =
        std::chrono::duration<double, std::milli>(build_end - build_start).count();
    std::vector<double> latencies;
    latencies.reserve(NUM_RUNS);
    std::cout << "Dataset size: " << NUM_VECTORS << '\n';
    std::cout << "Dimensions: " << DIM << '\n';
    std::cout << "Build Time:\n";
    std::cout << build_time << " ms\n\n";
    float totRecall = 0.0f;
    for (int run = 0; run < NUM_RUNS; ++run)
    {
        for (const auto &query : warm_up)
            index.search(query, K);
        auto start = std::chrono::high_resolution_clock::now();
        for (const auto &query : actual)
            index.search(query, K);
        auto end = std::chrono::high_resolution_clock::now();
        double total_ms =
            std::chrono::duration<double, std::milli>(end - start).count();
        double latency = total_ms / NUM_QUERIES;
        latencies.push_back(latency);
        std::cout << "Run "
                  << std::setw(2)
                  << run + 1
                  << " : "
                  << latency
                  << " ms"
                  << std::endl;
    }
    for (const auto &query : actual)
    {
        auto bf = flat.search(query, K);
        auto ann = index.search(query, K);
        totRecall += static_cast<float>(
                         benchmarkDetail::intersection(bf, ann)) /
                     K;
        ;
    }
    float avgRecall = totRecall / NUM_QUERIES;
    auto [minIt, maxIt] =
        std::minmax_element(latencies.begin(), latencies.end());
    std::cout << "\n==============================\n";
    std::cout << "Latency\n";
    std::cout << "==============================\n";
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Mean Latency      : "
              << benchmarkDetail::mean(latencies)
              << " ms\n";
    std::cout << "Median Latency    : "
              << benchmarkDetail::median(latencies)
              << " ms\n";
    std::cout << "Std Deviation     : "
              << benchmarkDetail::standardDeviation(latencies)
              << " ms\n";
    std::cout << "Minimum Latency   : "
              << *minIt
              << " ms\n";
    std::cout << "Maximum Latency   : "
              << *maxIt
              << " ms\n";
    std::cout << "Queries/sec       : "
              << (1000.0 / benchmarkDetail::mean(latencies))
              << '\n';
    std::cout << "\n==============================\n";
    std::cout << "Accuracy\n";
    std::cout << "==============================\n";
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Recall@10         : "
              << avgRecall * 100
              << " %\n";
}