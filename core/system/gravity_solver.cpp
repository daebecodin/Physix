#include "gravity_solver.h"
#include "bhtree.h"
#include "math/gravity_detail.h"
#include "math/ode.h"

#include <stdexcept>

namespace math
{
    void evaluate_gravity_derivatives(GravitySolver solver, std::span<const double> state,
                                      std::span<const double> masses, double G,
                                      std::span<double> derivatives, double opening_angle, double softening)
    {
        const auto count = masses.size();
        switch (solver)
        {
            case GravitySolver::Direct:
                ode_n_body_first_order(state, count, G, masses, derivatives, softening);
                return;

            case GravitySolver::BarnesHut:
            {
                const auto acceleration = prepareNBodyDerivatives(state, count, masses, derivatives);
                computeBarnesHutAccelerations(state.first(acceleration.size()), masses, G,
                                              acceleration, opening_angle, softening);
                return;
            }
        }

        throw std::invalid_argument("Unknown gravity solver.");
    }
}
