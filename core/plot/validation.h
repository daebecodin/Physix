#pragma once

#include "plot/position_plot.h"

#include <cstddef>
#include <iterator>

namespace Physix::Plot::detail
{
    template <class... Ranges>
    bool sizes_match(std::size_t expected, const Ranges&... ranges)
    {
        return ((std::size(ranges) == expected) && ...);
    }

    inline bool coordinates_match(std::size_t x, std::size_t y, std::size_t z, Dimension dimension)
    {
        return x == y && (dimension != Dimension::ThreeD || x == z);
    }
}
