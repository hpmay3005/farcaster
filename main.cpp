#include "FlatIndex.h"
#include "benchmark.h"
#include <chrono>
#include <iostream>

int main()
{
    FlatIndex index;
    benchmark(index);
    return 0;
}
