#include "demo/initial_positions.h"
#include "integrators/euler.h"
#include "integrators/leapfrog.h"

#include <array>
#include <cstddef>

int main(int argc, char** argv)
{
    constexpr std::size_t save_every = 5;
    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const std::array<const math::Integrator*, 2> integrators {&euler, &leapfrog};
    return Physix::Demo::run_initial_positions(argc, argv, Physix::Plot::Dimension::TwoD, save_every, integrators);
}
