#include <vector>
#include "FlatIndex.h"
class IVFIndex
{
public:
    IVFIndex(size_t nlist, size_t nprobe);
    void build(const std::vector<std::vector<float>> &vectors);
    std::vector<std::pair<int, float>> search(
        const std::vector<float> &query,
        int k);

private:
    void store(const std::vector<std::vector<float>> &vectors);
    size_t dim_;
    std::vector<float> vectors_;
    int nlist_;
    int nprobe_;
    // std::vector<float> centroids_;
    FlatIndex centroidIndex;
    std::vector<std::vector<int>> inverted_lists_;
};