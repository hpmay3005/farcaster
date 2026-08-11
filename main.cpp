#include "FlatIndex.h"
#include "benchmark.h"
#include <chrono>
#include <iostream>
#include "IVFIndex.h"
int main()
{
    IVFIndex index(1024, 100);
    benchmark(index);
    return 0;
}
