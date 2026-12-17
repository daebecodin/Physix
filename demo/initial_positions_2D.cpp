#include "demo/initial_positions.h"
#include "integrators/euler.h"
#include "integrators/leapfrog.h"

#include <array>
#include <cstddef>

namespace plot =  Physix::Plot;
int main()
{
    constexpr std::size_t save_every = 5;

    const math::EulerIntegrator euler;

    const math::LeapfrogIntegrator leapfrog;

    const std::array<const math::Integrator*, 2> integrators {&euler, &leapfrog};

    return Physix::Demo::run_initial_positions(plot::Dimension::TwoD, save_every, integrators);
}
