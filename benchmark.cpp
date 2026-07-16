#include <vector>
#include <random>
#include "benchmark.h"
#include "FlatIndex.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <numeric>
constexpr float LOW = -1.0f;
constexpr float HIGH = 1.0f;
constexpr long long DIM = 128;
constexpr long long NUM_QUERIES = 100;
constexpr long long NUM_VECTORS = 100000;
constexpr int K = 10;
constexpr int THREADS = 4;
constexpr int NUM_RUNS = 10;

std::vector<std::vector<float>> generateRandomVectors(size_t n, size_t dim)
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

std::vector<std::vector<float>> generateRandomQueries(size_t n, size_t dim)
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

double mean(const std::vector<double> &values)
{
    return std::accumulate(values.begin(), values.end(), 0.0) /
           values.size();
}

double median(std::vector<double> values)
{
    std::sort(values.begin(), values.end());
    size_t n = values.size();
    if (n % 2 == 0)
        return (values[n / 2 - 1] + values[n / 2]) / 2.0;

    return values[n / 2];
}

double standardDeviation(const std::vector<double> &values)
{
    double m = mean(values);
    double var = 0.0;
    for (double x : values)
        var += (x - m) * (x - m);
    var /= values.size();
    return std::sqrt(var);
}

void benchmark(FlatIndex &index)
{
    auto vectors = generateRandomVectors(NUM_VECTORS, DIM);
    auto warm_up = generateRandomQueries(NUM_QUERIES, DIM);
    auto actual = generateRandomQueries(NUM_QUERIES, DIM);
    auto build_start = std::chrono::high_resolution_clock::now();
    index.add(vectors);
    auto build_end = std::chrono::high_resolution_clock::now();
    auto build_time =
        std::chrono::duration<double, std::milli>(build_end - build_start).count();
    std::vector<double> latencies;
    latencies.reserve(NUM_RUNS);
    std::cout << "Dataset size: " << NUM_VECTORS << '\n';
    std::cout << "Dimensions: " << DIM << '\n';
    std::cout << "Number of Threads: " << THREADS << "\n\n";
    std::cout << "Build Time:\n";
    std::cout << build_time << " ms\n\n";
    for (int run = 0; run < NUM_RUNS; ++run)
    {
        for (const auto &query : warm_up)
            index.parallel_search(query, K, THREADS);
        auto start = std::chrono::high_resolution_clock::now();
        for (const auto &query : actual)
            index.parallel_search(query, K, THREADS);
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
    auto [minIt, maxIt] =
        std::minmax_element(latencies.begin(), latencies.end());
    std::cout << "\n==============================\n";
    std::cout << "Benchmark Summary\n";
    std::cout << "==============================\n";
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "Mean Latency      : "
              << mean(latencies)
              << " ms\n";
    std::cout << "Median Latency    : "
              << median(latencies)
              << " ms\n";
    std::cout << "Std Deviation     : "
              << standardDeviation(latencies)
              << " ms\n";
    std::cout << "Minimum Latency   : "
              << *minIt
              << " ms\n";
    std::cout << "Maximum Latency   : "
              << *maxIt
              << " ms\n";
    std::cout << "Queries/sec       : "
              << (1000.0 / mean(latencies))
              << '\n';
}