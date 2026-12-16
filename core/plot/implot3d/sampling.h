#pragma once

#include <algorithm>
#include <cstddef>
#include <span>

namespace Physix::Plot::detail::implot3d
{
    // The caller supplies sorted, nonempty times and a time within their range.
    inline std::size_t frame_at_or_before(std::span<const double> times, double time)
    {
        const auto next = std::ranges::upper_bound(times, time);
        return static_cast<std::size_t>(next - times.begin() - 1);
    }
}
