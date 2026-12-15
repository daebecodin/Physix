/**
 * @file
 * @brief Placeholder for the common integration interface.
 */
#pragma once
#include <cstddef>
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

            /** @brief Whether step can evolve an arbitrary first-order state layout. */
            virtual bool supports_general_state() const { return false; }

            /*
             * function call back to allow an integrator to reuse state
             *
             * an integrator fills its own buffer
             */
            using ComputeDerivative = std::function<void(std::span<const double>, std::span<double>)>;

            /** @brief Two parts of the full derivative for a gravity and gas timestep. */
            struct SplitDerivatives
            {
                ComputeDerivative gravity_kick; ///< Gravity acceleration. All other rates are zero.
                ComputeDerivative drift_and_hydro; ///< Position, hydrodynamic acceleration, and thermal rates.
                /// Optional check for physical trial states and endpoint estimates.
                std::function<bool(std::span<const double>)> state_is_valid {};
                /// Optional stability limit from the most recent drift_and_hydro evaluation.
                std::function<double()> timestep_limit {};
            };

            /**
             * @brief Advances a state with separately callable gravity and hydrodynamic operators.
             * @details The default implementation sums both derivative buffers for each stage
             * and uses step() when the integrator supports a general first-order state.
             * @param[in,out] state Packed state advanced by the integrator.
             * @param evaluate Gravity kick and drift-plus-hydrodynamics callbacks. Each fills its entire buffer.
             * @param dt Proposed timestep.
             * @return Accepted timestep and next proposal.
             * @throws std::invalid_argument If the integrator cannot advance this state.
             */
            virtual StepResult step_split(std::span<double> state, const SplitDerivatives& evaluate, double dt) const;


            /*
             * virtual step function
             */
            virtual StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const = 0;

        protected:
            /**
             * @brief Builds a full derivative callback from the two split evaluators.
             * @param evaluate Split evaluators that must outlive the returned callback.
             * @param state_size Number of components in each derivative buffer.
             * @return Callback that evaluates both terms and writes their sum.
             */
            static ComputeDerivative combine_split_derivatives(const SplitDerivatives& evaluate, std::size_t state_size);


    };
}
