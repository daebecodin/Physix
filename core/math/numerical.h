#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>
#include <span>

namespace math
{
    template <class... Values>
    bool positive_finite(Values... values)
    {
        return ((std::isfinite(values) && values > 0) && ...);
    }

    template <class... Values>
    bool nonnegative_finite(Values... values)
    {
        return ((std::isfinite(values) && values >= 0) && ...);
    }

    template <class Real>
    constexpr Real squaredMagnitude(Real x, Real y, Real z = Real{})
    {
        return x * x + y * y + z * z;
    }

    constexpr std::array<double, 3> cross_product(const std::array<double, 3>& a, const std::array<double, 3>& b)
    {
        const auto& [ax, ay, az] = a;
        const auto& [bx, by, bz] = b;
        return {ay * bz - az * by,
                az * bx - ax * bz,
                ax * by - ay * bx};
    }

    inline void sort_samples(std::span<double> samples)
    {
        std::sort(samples.begin(), samples.end());
    }

    /** @pre Samples must be sorted and nonempty. */
    inline double median_of_sorted_samples(std::span<double> samples)
    {
        const auto count = samples.size();
        return std::midpoint(samples[(count - 1) / 2], samples[count / 2]);
    }
}
