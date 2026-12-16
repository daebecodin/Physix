#include "demo/initial_positions.h"
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4.h"

#include <array>
#include <cstddef>

int main(int argc, char** argv)
{
    constexpr std::size_t save_every = 10;
    const math::EulerIntegrator euler;
    const math::LeapfrogIntegrator leapfrog;
    const math::RK4Integrator rk4;
    const std::array<const math::Integrator*, 3> integrators {&euler, &leapfrog, &rk4};
    const std::array camera_offset {2.0f, -3.0f, 7.0f};
    return Physix::Demo::run_initial_positions(argc, argv, Physix::Plot::Dimension::ThreeD, save_every, integrators,
                                               camera_offset);
}
