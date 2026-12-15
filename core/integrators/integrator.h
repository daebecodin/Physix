/**
 * @file
 * @brief Placeholder for the common integration interface.
 */
#pragma once
#include <span>
#include <functional>
#include <string_view>

namespace math
{

    /*
     * StepResult
     *
     * @return the time steps between rk methods
     */
    struct StepResult
    {
        // time step for current method
        double dt_used;

        // time step for next nmethod
        double dt_next;
    };


    /**
     * @brief Placeholder for the Physix integrator base class.
     *
     * Planned features include reading command-line input, periodically writing
     * output to HDF5 or another file f:ormat, and restarting simulations.
     */
    class Integrator
    {

        public:
            Integrator() = default;

            virtual ~Integrator() = default;

            /** @brief Display name of the integration method. */
            virtual std::string_view name() const = 0;

            /*
             * function call back to allow an integrator to reuse state
             *
             * an integrator fills its own buffer
             */
            using ComputeDerivative = std::function<void(std::span<const double>, std::span<double>)>;


            /*
             * virtual step function
             */
            virtual StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const = 0;



    };
}
