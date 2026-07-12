#pragma once
#include <cmath>
#include <vector>
#include <stdexcept>

namespace Calc
{

    inline float dot_product(const std::vector<float> &a, const std::vector<float> &b)
    {
        float result = 0.0f;
        for (size_t i = 0; i < a.size(); i++)
        {
            result += a[i] * b[i];
        }
        return result;
    }

    inline void normalize(std::vector<float> &a)
    {
        float magnitude = 0.0f;
        for (size_t i = 0; i < a.size(); i++)
        {
            magnitude += a[i] * a[i];
        }
        if (magnitude == 0)
        {
            throw std::invalid_argument("Vector Magnitude's can't be Zero");
        }
        magnitude = std::sqrt(magnitude);
        for (size_t i = 0; i < a.size(); i++)
        {
            a[i] /= magnitude;
        }
    }
}