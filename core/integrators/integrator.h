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
            virtual void step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const = 0;



    };
}
