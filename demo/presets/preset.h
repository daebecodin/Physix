#pragma once

#include <cstddef>
#include <optional>

template <class Real>
class System;

namespace Physix::Demo
{
    inline constexpr std::size_t default_disk_tracers = 4096;

    struct PresetOptions
    {
        std::optional<std::size_t> tracer_count {};
        std::optional<double> inner_radius {};
        std::optional<double> outer_radius {};
    };

}
