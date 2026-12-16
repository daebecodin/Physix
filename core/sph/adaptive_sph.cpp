/**
 * @file
 * @brief Density reconstruction and conservative pair terms for adaptive SPH.
 */

#include "sph/adaptive_sph.h"
#include "math/numerical.h"
#include "sph/sph_detail.h"
#include "barns-hut/bhtree.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>
#include <utility>

namespace sph
{
    namespace
    {
        /** @brief Dimensionless kernel sums for the density and grad-h correction. */
        struct SmoothingSum
        {
            long double weight {};
            long double slope {};
        };

        /** @brief Evaluates mass-weighted spline shape and q times its slope at a trial h. */
        SmoothingSum smoothing_sum(std::span<const SphParticle> particles, const math::Octree& tree,
                                   const std::array<double, 3>& center, double h,
                                   std::vector<std::size_t>& neighbors)
        {
            SmoothingSum sum;
            // Include the central particle in density. Its shape slope is zero.
            tree.query_radius(center, 2.0 * h, neighbors);
            for (const std::size_t j : neighbors)
            {
                const auto [dx, dy, dz] = detail::difference(center, particles[j].position);
                const double q = std::hypot(dx, dy, dz) / h;
                if (q >= 2.0)
                {
                    continue;
                }

                const long double mass = particles[j].mass;
                sum.weight += mass * detail::kernel_shape(q);
                sum.slope += mass * q * q * detail::kernel_gradient_factor(q);
            }
            if (!std::isfinite(sum.weight) || !std::isfinite(sum.slope) || sum.weight <= 0.0L)
            {
                throw std::overflow_error("Adaptive SPH kernel sums are outside the representable range.");
            }

            return sum;
        }

        /** @brief Kernel scale and normalization with the reconstructed density and grad-h factor. */
        struct AdaptiveDensity
        {
            double h;
            double density;
            double normalization;
            double omega;
        };

        /** @brief Converts the dimensionless sums to density and the mass-weighted grad-h factor. */
        AdaptiveDensity density_at_smoothing_length(double h, const SmoothingSum& sum, bool limited)
        {
            const double normalization = detail::kernel_normalization(h);
            // For rho = sum.weight/(pi*h^3) and h proportional to rho^(-1/3), the constant
            // part of the kernel's h derivative cancels: Omega = -sum.slope/(3*sum.weight).
            const double omega = limited ? 1.0 : static_cast<double>(-(sum.slope / sum.weight) / 3.0L);
            const double density = static_cast<double>(sum.weight * normalization);
            if (!math::positive_finite(density, omega))
            {
                throw std::overflow_error("Adaptive SPH density or grad-h factor is outside the representable range.");
            }

            return {h, density, normalization, omega};
        }

        /**
         * @brief Solves the density–smoothing-length relation for one gas particle.
         * @param particles Trial gas state in tree order.
         * @param tree Octree for the trial positions, reused throughout the iteration.
         * @param particle Gas particle whose smoothing length is reconstructed.
         * @param options Smoothing bounds and convergence settings.
         * @param initial_h Starting estimate before applying the smoothing bounds.
         * @param neighbors Scratch space for the radius queries.
         * @return Smoothing length, density, kernel normalization, and grad-h factor.
         */
        AdaptiveDensity solve_smoothing_length(std::span<const SphParticle> particles, const math::Octree& tree,
                                               const SphParticle& particle, const AdaptiveHOptions& options,
                                               double initial_h, std::vector<std::size_t>& neighbors)
        {
            const auto& [min_h, max_h, eta, tolerance, max_iterations] = options;
            const long double target = std::numbers::pi_v<long double> * eta * eta * eta * particle.mass;
            if (!math::positive_finite(target))
            {
                throw std::overflow_error("Adaptive SPH density target is outside the representable range.");
            }

            // OpenSPH iterates density and h together. Multiplying the constraint by pi*h^3
            // makes the kernel sum monotone in h, so the root can be bracketed safely.
            double h = std::clamp(initial_h, min_h, max_h);
            std::optional<double> lower;
            std::optional<double> upper;
            for (std::size_t iteration = 0; iteration < max_iterations; ++iteration)
            {
                const auto sum = smoothing_sum(particles, tree, particle.position, h, neighbors);
                const bool need_larger_h = sum.weight < target;
                const bool limited = (h == min_h && !need_larger_h) || (h == max_h && need_larger_h) || min_h == max_h;
                if (limited || std::abs(sum.weight / target - 1.0L) <= tolerance)
                {
                    return density_at_smoothing_length(h, sum, limited || h == min_h || h == max_h);
                }

                if (need_larger_h)
                {
                    lower = h;
                }
                else
                {
                    upper = h;
                }

                // Expand toward the missing bound, then bisect on a logarithmic scale.
                if (lower && upper)
                {
                    h = std::sqrt(*lower) * std::sqrt(*upper);
                }
                else if (lower)
                {
                    h = std::min(2.0 * h, max_h);
                }
                else
                {
                    h = std::max(0.5 * h, min_h);
                }
            }

            throw std::runtime_error("Adaptive SPH smoothing length did not converge.");
        }

        /** @brief Computes the kernel gradient with respect to i at one particle's h. */
        std::array<double, 3> adaptive_gradient(const std::array<double, 3>& separation,
                                                double distance, const AdaptiveDensity& state)
        {
            const double h = state.h;
            const double q = distance / h;
            if (q >= 2.0)
            {
                return {};
            }

            const auto& [dx, dy, dz] = separation;
            const double scale = detail::kernel_gradient_factor(q) * state.normalization / h;
            return {dx / h * scale, dy / h * scale, dz / h * scale};
        }

        /** @brief Adds grad-h pressure and standard viscosity rates for both members of each pair. */
        void accumulate_adaptive_rates(std::span<const SphParticle> particles, std::span<ParticleEvaluation> samples,
                                       std::span<const AdaptiveDensity> density, const math::Octree& tree,
                                       const Options& options, std::vector<std::size_t>& neighbors)
        {
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                const auto& a = particles[i];
                const auto& left_density = density[i];
                auto& left = samples[i];
                tree.query_radius(a.position, 2.0 * left_density.h, neighbors);
                for (const auto j : neighbors)
                {
                    const auto& b = particles[j];
                    const auto& right_density = density[j];
                    const auto r = detail::difference(a.position, b.position);
                    const auto& [dx, dy, dz] = r;
                    const double distance = std::hypot(dx, dy, dz);

                    // Use the union of both kernel supports. Skip a lower index only when
                    // that particle could already find this pair in its own radius query.
                    if (distance == 0.0 || (j < i && distance < 2.0 * right_density.h))
                    {
                        continue;
                    }

                    auto& right = samples[j];
                    const auto grad_left = adaptive_gradient(r, distance, left_density);
                    const auto grad_right = adaptive_gradient(r, distance, right_density);
                    const auto velocity = detail::difference(a.velocity, b.velocity);
                    const auto [vx, vy, vz] = velocity;
                    const double mean_h = 0.5 * left_density.h + 0.5 * right_density.h;
                    const double velocity_along_r = vx * (dx / mean_h) + vy * (dy / mean_h) + vz * (dz / mean_h);
                    const double viscosity = detail::standard_viscosity(left, right, options, distance / mean_h, velocity_along_r);

                    // Use each particle's grad-h pressure coefficient and the mean gradient for viscosity.
                    const double left_coefficient = (left.pressure / left.density / left.density) / left_density.omega;
                    const double right_coefficient = (right.pressure / right.density / right.density) / right_density.omega;
                    double work_left = 0.0;
                    double work_right = 0.0;
                    for (std::size_t axis = 0; axis < r.size(); ++axis)
                    {
                        const double mean_grad = 0.5 * grad_left[axis] + 0.5 * grad_right[axis];
                        const double acceleration = -(left_coefficient * grad_left[axis] +
                                                      right_coefficient * grad_right[axis] + viscosity * mean_grad);
                        left.acceleration[axis] += b.mass * acceleration;
                        right.acceleration[axis] -= a.mass * acceleration;
                        work_left += velocity[axis] * grad_left[axis];
                        work_right += velocity[axis] * grad_right[axis];
                    }

                    // Divide viscous heating between both particles. The final pressure-work pass
                    // uses each particle's own grad-h corrected velocity divergence.
                    const double heating = 0.5 * viscosity * (0.5 * work_left + 0.5 * work_right);
                    left.energy_rate += b.mass * heating;
                    right.energy_rate += a.mass * heating;
                    left.velocity_divergence -= (b.mass / left.density / left_density.omega) * work_left;
                    right.velocity_divergence -= (a.mass / right.density / right_density.omega) * work_right;
                }
            }
        }
    }

    AdaptiveHSolver::AdaptiveHSolver(AdaptiveHOptions smoothing, Options hydro)
        : smoothing_(smoothing), hydro_(std::move(hydro))
    {
        const auto& [min_h, max_h, eta, tolerance, iterations] = smoothing_;
        if (!std::isfinite(min_h) || !std::isfinite(max_h) || min_h <= 0.0 || max_h < min_h ||
            !math::positive_finite(eta, tolerance) || tolerance >= 1.0 ||
            iterations == 0 || !math::positive_finite(hydro_.smoothing_length))
        {
            throw std::invalid_argument("Invalid adaptive SPH smoothing bounds or convergence settings.");
        }

        detail::kernel_normalization(min_h);
        detail::kernel_normalization(max_h);
        detail::validate_hydrodynamics(hydro_);
    }

    Evaluation AdaptiveHSolver::evaluate(std::span<const SphParticle> particles) const
    {
        const auto tree = detail::build_neighbor_tree(particles);
        for (const auto& particle : particles)
        {
            detail::validate_gas_particle(particle);
        }

        // 1. Converge density and h for each trial particle using a single index for its positions.
        Evaluation result;
        result.particles.resize(particles.size());
        std::vector<AdaptiveDensity> density;
        density.reserve(particles.size());
        std::vector<std::size_t> neighbors;
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            const auto state = solve_smoothing_length(particles, tree, particles[i], smoothing_,
                                                       hydro_.smoothing_length, neighbors);
            density.push_back(state);
            result.particles[i].density = state.density;
            result.particles[i].smoothing_length = state.h;
        }

        // 2. Derive pressure and sound speed from the converged density and trial internal energy.
        detail::compute_thermodynamics(particles, result.particles, hydro_.adiabatic_indices);

        // 3. Visit each supported pair and apply pressure forces, viscosity, and matching heating.
        accumulate_adaptive_rates(particles, result.particles, density, tree, hydro_, neighbors);

        // 4. Finish pressure work and cap the timestep using each particle's own h.
        result.suggested_dt = detail::finish_energy_and_timestep(result.particles, hydro_);
        return result;
    }
}
