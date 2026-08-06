#pragma once
#include <cmath>
#include <vector>
#include <stdexcept>
#include <immintrin.h>
namespace Calc
{

    inline float dot_product(const float *a, const float *b, size_t dim)
    {
        float res = 0.0f;
        for (size_t i = 0; i < dim; i++)
        {
            res += a[i] * b[i];
        }
        return res;
    }

    inline void normalize(float *a, size_t dim)
    {
        float magnitude = 0.0f;
        for (size_t i = 0; i < dim; i++)
        {
            magnitude += a[i] * a[i];
        }
        if (magnitude == 0)
        {
            throw std::invalid_argument("Vector Magnitude's can't be Zero");
        }
        magnitude = std::sqrt(magnitude);
        for (size_t i = 0; i < dim; i++)
        {
            a[i] /= magnitude;
        }
    }

    inline float hsum_avx(__m256 v)
    {
        __m128 lo = _mm256_castps256_ps128(v);
        __m128 hi = _mm256_extractf128_ps(v, 1);
        lo = _mm_add_ps(lo, hi);
        __m128 shuf = _mm_movehl_ps(lo, lo);
        lo = _mm_add_ps(lo, shuf);
        shuf = _mm_shuffle_ps(lo, lo, 1);
        lo = _mm_add_ps(lo, shuf);
        return _mm_cvtss_f32(lo);
    }

    inline float dot_product_avx2(const float *a, const float *b, int dim)
    {
        __m256 sum_vec = _mm256_setzero_ps();
        int i = 0;
        for (; i + 8 <= dim; i += 8)
        {
            __m256 va = _mm256_loadu_ps(a + i);
            __m256 vb = _mm256_loadu_ps(b + i);
            sum_vec = _mm256_fmadd_ps(va, vb, sum_vec);
        }
        float sum = hsum_avx(sum_vec);
        for (; i < dim; i++)
        {
            sum += a[i] * b[i];
        }
        return sum;
    }
}