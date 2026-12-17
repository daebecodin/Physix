/**
 * @file
 * @brief Explicit embedded Runge–Kutta tableaus and adaptive integration.
 */
#pragma once
#include "integrators/integrator.h"
#include "math/numerical.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <span>
#include <string_view>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <vector>



namespace math
{
    /**
     * @brief Coefficients for two Runge–Kutta formulas that share the same stages.
     * @tparam Stages Number of derivative evaluations per trial.
     */
    template <std::size_t Stages>
        struct Tableau
        {
            const std::string_view name; ///< Display name of the embedded pair.
            std::array<std::array<double, Stages>, Stages> a {}; ///< Weights of earlier slopes for each stage.
            std::array<double, Stages> c {}; ///< Relative stage times. Autonomous callbacks use only the stage state.
            std::array<double, Stages> b_low {}; ///< Weights of the lower-order estimate.
            std::array<double, Stages> b_high {}; ///< Weights of the higher-order estimate committed on acceptance.
            int order_low; ///< Order of the lower estimate, used by the timestep controller.
            int order_high; ///< Order of the higher estimate.
        };

    /// Fehlberg's six-stage RK4(5) pair.
    inline constexpr Tableau<6> tab_RKF45
    {
        .name = "RUNGE -KUTTA -FEHLBERG 4(5)",
            .a = {{
                {},
                {1.0 / 4.0},
                {3.0 / 32.0, 9.0 / 32.0},
                {1932.0 / 2197.0, -7200.0 / 2197.0, 7296.0 / 2197.0},
                {439.0 / 216.0, -8.0, 3680.0 / 513.0, -845.0 / 4104.0},
                {-8.0 / 27.0, 2.0, -3544.0 / 2565.0, 1859.0 / 4104.0, -11.0 / 40.0},
            }},
            .c = {0.0, 1.0 / 4.0, 3.0 / 8.0, 12.0 / 13.0, 1.0, 1.0 / 2.0},
            .b_low = {25.0 / 216.0, 0.0, 1408.0 / 2565.0, 2197.0 / 4104.0, -1.0 / 5.0, 0.0},
            .b_high = {16.0 / 135.0, 0.0, 6656.0 / 12825.0, 28561.0 / 56430.0, -9.0 / 50.0, 2.0 / 55.0},
            .order_low = 4,
            .order_high = 5,
    };

    /// Dormand–Prince's seven-stage RK5(4) pair.
    inline constexpr Tableau<7> tab_DOPRI54
    {
        .name = "Dormand–Prince 5(4)",
            .a = {{
                {},
                {1.0 / 5.0},
                {3.0 / 40.0, 9.0 / 40.0},
                {44.0 / 45.0, -56.0 / 15.0, 32.0 / 9.0},
                {19372.0 / 6561.0, -25360.0 / 2187.0, 64448.0 / 6561.0, -212.0 / 729.0},
                {9017.0 / 3168.0, -355.0 / 33.0, 46732.0 / 5247.0, 49.0 / 176.0, -5103.0 / 18656.0},
                {35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0},
            }},
            .c = {0.0, 1.0 / 5.0, 3.0 / 10.0, 4.0 / 5.0, 8.0 / 9.0, 1.0, 1.0},
            .b_low = {5179.0 / 57600.0, 0.0, 7571.0 / 16695.0, 393.0 / 640.0, -92097.0 / 339200.0,
                187.0 / 2100.0, 1.0 / 40.0},
            .b_high = {35.0 / 384.0, 0.0, 500.0 / 1113.0, 125.0 / 192.0, -2187.0 / 6784.0, 11.0 / 84.0, 0.0},
            .order_low = 4,
            .order_high = 5,
    };



    /// Fehlberg's 13-stage RK7(8) pair.
    inline constexpr Tableau<13> tab_RKF78
    {
        .name = "Fehlberg 7(8)",
            .a = {{
                {},
                {2.0 / 27.0},
                {1.0 / 36.0, 1.0 / 12.0},
                {1.0 / 24.0, 0.0, 1.0 / 8.0},
                {5.0 / 12.0, 0.0, -25.0 / 16.0, 25.0 / 16.0},
                {1.0 / 20.0, 0.0, 0.0, 1.0 / 4.0, 1.0 / 5.0},
                {-25.0 / 108.0, 0.0, 0.0, 125.0 / 108.0, -65.0 / 27.0, 125.0 / 54.0},
                {31.0 / 300.0, 0.0, 0.0, 0.0, 61.0 / 225.0, -2.0 / 9.0, 13.0 / 900.0},
                {2.0, 0.0, 0.0, -53.0 / 6.0, 704.0 / 45.0, -107.0 / 9.0, 67.0 / 90.0, 3.0},
                {-91.0 / 108.0, 0.0, 0.0, 23.0 / 108.0, -976.0 / 135.0, 311.0 / 54.0,
                    -19.0 / 60.0, 17.0 / 6.0, -1.0 / 12.0},
                {2383.0 / 4100.0, 0.0, 0.0, -341.0 / 164.0, 4496.0 / 1025.0, -301.0 / 82.0,
                    2133.0 / 4100.0, 45.0 / 82.0, 45.0 / 164.0, 18.0 / 41.0},
                {3.0 / 205.0, 0.0, 0.0, 0.0, 0.0, -6.0 / 41.0, -3.0 / 205.0, -3.0 / 41.0,
                    3.0 / 41.0, 6.0 / 41.0},
                {-1777.0 / 4100.0, 0.0, 0.0, -341.0 / 164.0, 4496.0 / 1025.0, -289.0 / 82.0,
                    2193.0 / 4100.0, 51.0 / 82.0, 33.0 / 164.0, 12.0 / 41.0, 0.0, 1.0},
            }},
            .c = {0.0, 2.0 / 27.0, 1.0 / 9.0, 1.0 / 6.0, 5.0 / 12.0, 1.0 / 2.0, 5.0 / 6.0,
                1.0 / 6.0, 2.0 / 3.0, 1.0 / 3.0, 1.0, 0.0, 1.0},
            .b_low = {41.0 / 840.0, 0.0, 0.0, 0.0, 0.0, 34.0 / 105.0, 9.0 / 35.0,
                9.0 / 35.0, 9.0 / 280.0, 9.0 / 280.0, 41.0 / 840.0, 0.0, 0.0},
            .b_high = {0.0, 0.0, 0.0, 0.0, 0.0, 34.0 / 105.0, 9.0 / 35.0,
                9.0 / 35.0, 9.0 / 280.0, 9.0 / 280.0, 0.0, 41.0 / 840.0, 41.0 / 840.0},
            .order_low = 7,
            .order_high = 8,
    };

    /// Verner's eight-stage RK6(5) pair used by DVERK.
    inline constexpr Tableau<8> tab_DVERK65
    {
        .name = "Verner DVERK 6(5)",
            .a = {{
                {},
                {1.0 / 6.0},
                {4.0 / 75.0, 16.0 / 75.0},
                {5.0 / 6.0, -8.0 / 3.0, 5.0 / 2.0},
                {-165.0 / 64.0, 55.0 / 6.0, -425.0 / 64.0, 85.0 / 96.0},
                {12.0 / 5.0, -8.0, 4015.0 / 612.0, -11.0 / 36.0, 88.0 / 255.0},
                {-8263.0 / 15000.0, 124.0 / 75.0, -643.0 / 680.0, -81.0 / 250.0, 2484.0 / 10625.0},
                {3501.0 / 1720.0, -300.0 / 43.0, 297275.0 / 52632.0, -319.0 / 2322.0,
                    24068.0 / 84065.0, 0.0, 3850.0 / 26703.0},
            }},
            .c = {0.0, 1.0 / 6.0, 4.0 / 15.0, 2.0 / 3.0, 5.0 / 6.0, 1.0, 1.0 / 15.0, 1.0},
            .b_low = {13.0 / 160.0, 0.0, 2375.0 / 5984.0, 5.0 / 16.0, 12.0 / 85.0, 3.0 / 44.0, 0.0, 0.0},
            .b_high = {3.0 / 40.0, 0.0, 875.0 / 2244.0, 23.0 / 72.0, 264.0 / 1955.0, 0.0,
                125.0 / 11592.0, 43.0 / 616.0},
            .order_low = 5,
            .order_high = 6,
    };

    namespace detail
    {
        template <std::size_t Stages>
        consteval bool valid_builtin_tableau(const Tableau<Stages>& tableau)
        {
            const auto near = [](double value, double expected) {
                constexpr double tolerance = 1e-12;
                const double error = value - expected;
                return error >= -tolerance && error <= tolerance;
            };

            for (std::size_t stage = 0; stage < Stages; ++stage)
            {
                const auto& row = tableau.a[stage];
                // Explicit methods use only derivatives from earlier stages.
                if (std::any_of(row.begin() + stage, row.end(), [](double weight) { return weight != 0.0; }) ||
                    !near(std::accumulate(row.begin(), row.end(), 0.0), tableau.c[stage]))
                {
                    return false;
                }
            }

            return tableau.order_low > 0 && tableau.order_high > tableau.order_low &&
                   near(std::accumulate(tableau.b_low.begin(), tableau.b_low.end(), 0.0), 1.0) &&
                   near(std::accumulate(tableau.b_high.begin(), tableau.b_high.end(), 0.0), 1.0);
        }
    }

    static_assert(detail::valid_builtin_tableau(tab_RKF45), "Invalid RKF45 tableau");
    static_assert(detail::valid_builtin_tableau(tab_DOPRI54), "Invalid DOPRI54 tableau");
    static_assert(detail::valid_builtin_tableau(tab_RKF78), "Invalid RKF78 tableau");
    static_assert(detail::valid_builtin_tableau(tab_DVERK65), "Invalid DVERK65 tableau");

    /** @brief Componentwise tolerances for accepting an embedded Runge–Kutta trial. */
    struct EmbeddedRKTolerances
    {
        double atol; ///< Finite positive absolute error allowance in state units.
        double rtol; ///< Finite nonnegative relative error allowance.
    };

    /**
     * @brief Advances an autonomous system with an explicit embedded Runge–Kutta pair.
     * @details The two estimates share the same stage derivatives. If the scaled
     *          difference is too large, the integrator retries from the starting
     *          state with a smaller timestep.
     * @tparam Stages Number of stages in the selected tableau.
     */
    template <std::size_t Stages>
    class EmbeddedRKIntegrator : public Integrator
    {
    public:
        /**
         * @brief Constructs an adaptive integrator for the selected embedded pair.
         * @param tableau Coefficients copied into the integrator. The text referenced
         *        by its name must remain valid for the integrator's lifetime.
         * @param tolerances Absolute and relative error allowances.
         * @throws std::invalid_argument If either tolerance is nonfinite,
         *         the absolute tolerance is nonpositive, or the relative tolerance is negative.
         */
        EmbeddedRKIntegrator(const Tableau<Stages>& tableau, EmbeddedRKTolerances tolerances)
            : tableau_(tableau), tolerances_(tolerances)
        {
            const auto& [atol, rtol] = tolerances_;
            if (!math::positive_finite(atol) ||
                !math::nonnegative_finite(rtol))
            {
                throw std::invalid_argument("Embedded RK needs finite atol > 0 and rtol >= 0.");
            }
        }

        /** @return Display name from the selected tableau. */
        std::string_view name() const override
        {
            return tableau_.name;
        }

        /** @brief Embedded RK computes both estimates over all state components. */
        bool supports_general_state() const override { return true; }

        /**
         * @brief Advances the state by one accepted forward step.
         * @details Rejected trials leave the input state intact. The accepted
         *          higher-order estimate is copied into the state.
         * @param[in,out] state Starting state buffer, overwritten on acceptance.
         * @param[in] evaluate Callback that fills the entire derivative buffer for a supplied stage state.
         * @param[in] dt Finite positive initial proposal and maximum duration of this step.
         * @return The accepted duration in `dt_used` and the next proposal in `dt_next`.
         * @throws std::invalid_argument If the initial proposal is nonfinite or nonpositive.
         * @throws std::runtime_error If a trial or error estimate is nonfinite,
         *         the proposal cannot shrink further, or the retry limit is reached.
         */
        StepResult step(std::span<double> state, const ComputeDerivative& evaluate, double dt) const override
        {
            return advance(state, evaluate, dt, {});
        }

        /**
         * @brief Adapts the timestep using both the embedded error and optional physics limits.
         * @param state Starting state, overwritten only after a successful trial.
         * @param evaluate Split derivatives and optional state and timestep constraints.
         * @param dt Initial timestep proposal.
         * @return Accepted timestep and capped next proposal.
         */
        StepResult step_split(std::span<double> state, const SplitDerivatives& evaluate, double dt) const override
        {
            return advance(state, combine_split_derivatives(evaluate, state.size()), dt, evaluate);
        }

    private:
        using Slopes = std::array<std::vector<double>, Stages>;

        Tableau<Stages> tableau_;
        EmbeddedRKTolerances tolerances_;

        /**
         * @brief Retries the embedded pair from the original state until one trial passes.
         * @param state State updated only when a trial is accepted.
         * @param evaluate Derivative callback for each trial stage.
         * @param dt Initial timestep proposal.
         * @param constraints Optional physical-state and stability checks for a split step.
         * @return Accepted timestep and next timestep proposal.
         */
        StepResult advance(std::span<double> state, const ComputeDerivative& evaluate,
                           double dt, const SplitDerivatives& constraints) const
        {
            if (!math::positive_finite(dt))
            {
                throw std::invalid_argument("Embedded RK needs a finite positive timestep.");
            }
            if (constraints.state_is_valid && !constraints.state_is_valid(state))
            {
                throw std::invalid_argument("Embedded RK requires a physically valid starting state.");
            }

            std::array<std::vector<double>, Stages> slopes;
            for (auto& slope : slopes)
            {
                slope.resize(state.size());
            }

            std::vector<double> trial(state.size());
            std::vector<double> high(state.size());
            std::vector<double> low(state.size());

            constexpr int max_attempts = 64;
            double h = dt;
            for (int attempt = 0; attempt < max_attempts; ++attempt)
            {
                const double limit = compute_stages(state, evaluate, h, slopes, trial, constraints);
                if (limit < h)
                {
                    // Restart from the accepted state if any stage violates a physical constraint.
                    h = smaller_timestep(h, std::min(limit, 0.9 * h));
                    continue;
                }

                form_candidates(state, h, slopes, high, low);
                if (constraints.state_is_valid && !constraints.state_is_valid(high))
                {
                    h = smaller_timestep(h, 0.5 * h);
                    continue;
                }

                check_finite(high);
                check_finite(low);

                const double error = scaled_error(state, high, low);
                const double next = next_timestep(h, error);

                if (error <= 1.0)
                {
                    std::copy(high.begin(), high.end(), state.begin());
                    return {h, std::min(next, limit)};
                }

                h = smaller_timestep(h, next);
            }

            throw std::runtime_error("Embedded RK exceeded its retry limit.");
        }

        /** @brief Checks that a retry can make progress with a shorter positive timestep. */
        static double smaller_timestep(double current, double next)
        {
            if (next <= 0.0 || next >= current)
            {
                throw std::runtime_error("Embedded RK cannot shrink the timestep.");
            }
            return next;
        }

        /**
         * @brief Adds one weighted slope to a trial or candidate.
         * @param[in] derivative Stage derivative with one entry per state component.
         * @param[in,out] trial Accumulator with the same size as the derivative.
         * @param[in] h Duration of the current trial.
         * @param[in] weight Tableau coefficient for this slope.
         */
        void add_scaled_derivative(std::span<const double> derivative,
                                   std::span<double> trial, double h, double weight) const
        {
            if (weight == 0.0)
            {
                return;
            }

            const double scale = h * weight;
            if (std::isfinite(scale) && scale != 0.0)
            {
                for (std::size_t i = 0; i < derivative.size(); ++i)
                {
                    trial[i] += scale * derivative[i];
                }
            }
            else
            {
                for (std::size_t i = 0; i < derivative.size(); ++i)
                {
                    trial[i] += h * (weight * derivative[i]);
                }
            }
        }

        /**
         * @brief Checks the components of a trial buffer.
         * @param values Components to check.
         * @throws std::runtime_error If any component is nonfinite.
         */
        static void check_finite(std::span<const double> values)
        {
            const bool all_finite = std::all_of(values.begin(), values.end(),
                                               [](double value) { return std::isfinite(value); });
            if (!all_finite)
            {
                throw std::runtime_error("Embedded RK produced a nonfinite trial.");
            }
        }

        /**
         * @brief Evaluates all stage derivatives for one trial.
         * @param[in] state Original state copied into the scratch buffer before each stage.
         * @param[in] evaluate Callback evaluated once per stage.
         * @param[in] h Duration of the current trial.
         * @param[out] slopes One full-state derivative buffer per stage.
         * @param[out] trial Scratch buffer for the current stage state.
         * @param[in] constraints Optional physical-state and stability checks.
         * @return Smallest stage limit. A value below h means the trial must be retried.
         */
        double compute_stages(std::span<const double> state, const ComputeDerivative& evaluate,
                              double h, Slopes& slopes, std::span<double> trial,
                              const SplitDerivatives& constraints) const
        {
            double limit = std::numeric_limits<double>::infinity();
            for (std::size_t i = 0; i < Stages; ++i)
            {
                std::copy(state.begin(), state.end(), trial.begin());
                for (std::size_t j = 0; j < i; ++j)
                {
                    add_scaled_derivative(slopes[j], trial, h, tableau_.a[i][j]);
                }

                // Reject invalid trial energies before a solver tries to compute the gas pressure.
                if (constraints.state_is_valid && !constraints.state_is_valid(trial))
                {
                    return 0.5 * h;
                }

                check_finite(trial);
                evaluate(trial, slopes[i]);
                check_finite(slopes[i]);

                if (constraints.timestep_limit)
                {
                    const double stage_limit = constraints.timestep_limit();
                    if (!(stage_limit > 0.0))
                    {
                        throw std::runtime_error("Embedded RK received an invalid physics timestep limit.");
                    }
                    limit = std::min(limit, stage_limit);
                    if (limit < h)
                    {
                        return limit;
                    }
                }
            }
            return limit;
        }

        /**
         * @brief Forms both endpoint estimates from the same stage derivatives.
         * @param[in] state Original state used as the starting point for both sums.
         * @param[in] h Duration of the current trial.
         * @param[in] slopes Derivatives already evaluated for each stage.
         * @param[out] high Higher-order estimate.
         * @param[out] low Lower-order estimate.
         */
        void form_candidates(std::span<const double> state, double h, const Slopes& slopes,
                             std::span<double> high, std::span<double> low) const
        {
            std::copy(state.begin(), state.end(), high.begin());
            std::copy(state.begin(), state.end(), low.begin());

            for (std::size_t i = 0; i < Stages; ++i)
            {
                add_scaled_derivative(slopes[i], high, h, tableau_.b_high[i]);
                add_scaled_derivative(slopes[i], low, h, tableau_.b_low[i]);
            }
        }

        /**
         * @brief Computes the maximum componentwise scaled difference between candidates.
         * @details The scale of each component is the absolute tolerance plus the
         *          relative tolerance times the larger magnitude of its starting
         *          and higher-order values. A score at most one passes the test.
         * @param state Original trial state.
         * @param high Higher-order estimate.
         * @param low Lower-order estimate.
         * @return Maximum of the scaled component errors.
         * @throws std::runtime_error If a component scale or scaled error is nonfinite.
         */
        double scaled_error(std::span<const double> state, std::span<const double> high,
                            std::span<const double> low) const
        {
            const auto& [atol, rtol] = tolerances_;
            double error = 0.0;
            for (std::size_t i = 0; i < state.size(); ++i)
            {
                const double magnitude = std::max(std::abs(state[i]), std::abs(high[i]));
                const double scale = atol + rtol * magnitude;
                const double component_error = std::abs(high[i] - low[i]) / scale;
                if (!std::isfinite(scale) || !std::isfinite(component_error))
                {
                    throw std::runtime_error("Embedded RK produced a nonfinite error estimate.");
                }

                error = std::max(error, component_error);
            }
            return error;
        }

        /**
         * @brief Adjusts the trial duration for a retry or the next accepted step.
         * @details Uses the lower-order formula's order, a safety factor, and
         *          bounded growth and shrink factors. A zero error uses the
         *          maximum growth factor.
         * @param h Duration used for the current trial.
         * @param error Maximum scaled error of the current trial.
         * @return Recommended trial duration.
         */
        double next_timestep(double h, double error) const
        {
            constexpr double safety = 0.9;
            constexpr double min_factor = 0.2;
            constexpr double max_factor = 5.0;
            const double exponent = 1.0 / (tableau_.order_low + 1.0);
            const double factor = error == 0.0
                ? max_factor
                : std::clamp(safety * std::pow(error, -exponent), min_factor, max_factor);

            return std::min(h * factor, std::numeric_limits<double>::max());
        }
    };
}
