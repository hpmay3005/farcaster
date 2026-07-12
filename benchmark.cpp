#include <vector>
#include <random>
#include "benchmark.h"
#include "FlatIndex.h"
#include <chrono>
#include <iostream>
constexpr float LOW = -1.0;
constexpr float HIGH = 1.0;
std::vector<std::vector<float>> generateRandomVectors(size_t n, size_t dim)
{
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> dist(LOW, HIGH);
    std::vector<std::vector<float>> out;
    out.reserve(n);
    for (size_t i = 0; i < n; i++)
    {
        std::vector<float> vec;
        vec.reserve(dim);
        for (size_t j = 0; j < dim; j++)
        {
            vec.emplace_back(dist(rng));
        }
        out.emplace_back(std::move(vec));
    }
    return out;
};

std::vector<std::vector<float>> generateRandomQueries(size_t n, size_t dim)
{
    std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> dist(LOW, HIGH);
    std::vector<std::vector<float>> out;
    out.reserve(n);
    for (size_t i = 0; i < n; i++)
    {
        std::vector<float> vec;
        vec.reserve(dim);
        for (size_t j = 0; j < dim; j++)
        {
            vec.emplace_back(dist(rng));
        }
        out.emplace_back(std::move(vec));
    }
    return out;
};
constexpr long long DIM = 128;
constexpr long long NUM_QUERIES = 100;
constexpr long long NUM_VECTORS = 100000;
constexpr int K = 10;
void benchmark(FlatIndex &index)
{
    auto vectors = generateRandomVectors(NUM_VECTORS, DIM);
    auto build_start = std::chrono::high_resolution_clock::now();
    index.add(vectors);
    auto build_end = std::chrono::high_resolution_clock::now();
    auto warm_up = generateRandomQueries(NUM_QUERIES, DIM);
    for (auto query : warm_up)
    {
        index.search(query, K);
    }
    auto actual = generateRandomQueries(NUM_QUERIES, DIM);
    auto start = std::chrono::high_resolution_clock::now();
    for (auto query : actual)
    {
        index.search(query, K);
    }
    auto end = std::chrono::high_resolution_clock::now();
    auto total_time = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
    auto build_time = std::chrono::duration_cast<std::chrono::nanoseconds>(build_end - build_start);
    std::cout << "Dataset size: " << NUM_VECTORS << std::endl;
    std::cout << "Dimensions: " << DIM << std::endl;
    std::cout << std::endl;
    std::cout << "Build Time:\n"
              << build_time.count() / 1e6 << " ms" << "\n\n";
    std::cout << "Total Search Time:\n"
              << total_time.count() / 1e6 << " ms" << "\n\n";
    std::cout << "Average Latency:\n"
              << total_time.count() / (NUM_QUERIES * 1e6) << " ms" << "\n\n";
    std::cout << "Queries/sec:\n"
              << (NUM_QUERIES * 1e9) / total_time.count() << "\n\n";
}