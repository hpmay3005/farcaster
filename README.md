Ok so with the most Naive implementation of the FlatIndex . These 
were the baseline data : 
Dataset size: 100000
Dimensions: 128

Build Time:
161.038 ms

Total Search Time:
23815.3 ms

Average Latency:
238.153 ms

Queries/sec:
4.19899

Yeah its pretty bad , but I have some optimizations I can do to this ,
instead of the naive sorting and choosing the top k , I can use a heap 
to find the top k elements , this reduces the complexity from O(nlogn)->O(nlogk)
Pretty significant considering that k is almost always less than n.

Hmm ok now I have made a slight adjustment , instead of using :
vectors_[index*dim_+dimension] , I used float* vec = vectors_.data()+index*dim_
The optimization reduces repeated address computation in the inner loop and presents the data as a simple contiguous pointer, allowing the compiler to generate a more efficient inner loop.

Dataset size: 100000
Dimensions: 128

Build Time:
168.637 ms

Total Search Time:
17718 ms

Average Latency:
177.18 ms

Queries/sec:
5.64397

Ok so now I have implemented the topKheap logic, and I was able to shave off quiet a bit : 
Dataset size: 100000
Dimensions: 128

Build Time:
165.095 ms

Total Search Time:
9978.4 ms

Average Latency:
99.784 ms

Queries/sec:
10.0216

Alright so now I have introduced normalization :
Before normalization each vector would roughly require -> 
dot product+division+magnitude lookup
After normalization each vector only requires -> dot product

Dataset size: 100000
Dimensions: 128

Build Time:
462.41 ms

Total Search Time:
8544.69 ms

Average Latency:
85.4469 ms

Queries/sec:
11.7032

The build time does increase significantly but for our purpose of building a vector 
search engine , the preprocessing tradeoff is highly favourable. This is because the vector database is built only once but queried multiple times. 
From what I can observe the Latency only decreased by 
14.4% which doesn't seem much , this would imply that the bottleneck at the moment
is the dot product operation. 
So at this point I have removed most of the unnecessary overhead and the primary bottleneck
is the computation itself. 


Ok uhh turns out I had being benchmarking Debug Build when I had to benchmark release build 
Lol .
This is the benchmark on changing from Debug build to Release build.
Dataset size: 100000
Dimensions: 128

Build Time:
183.145 ms

Total Search Time:
7094.6 ms

Average Latency:
70.946 ms

Queries/sec:
14.0952


Now I tweaked around with the compilers . On using "/O2" I got :
Dataset size: 100000
Dimensions: 128

Build Time:
44.2401 ms

Total Search Time:
1763.41 ms

Average Latency:
17.6341 ms

Queries/sec:
56.7082

On using the compiler's auto-vectorization (/O2 /arch:AVX2>) I ended up not observation any significant change at all , which suggests that /O2 did the heavy lifting here.  
Dataset size: 100000
Dimensions: 128

Build Time:
44.6922 ms

Total Search Time:
1764.63 ms

Average Latency:
17.6463 ms

Queries/sec:
56.6691

