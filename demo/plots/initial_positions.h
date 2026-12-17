#pragma once

#include "plot/position_plot.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace math
{
    class Integrator;
}

namespace Physix::Demo
{
    /** @brief Records and plots a Solar System run for each supplied integrator. */
    int run_initial_positions(Plot::Dimension dimension, std::size_t save_every,
                              std::span<const math::Integrator* const> integrators,
                              std::optional<std::array<float, 3>> camera_offset = {});
}
