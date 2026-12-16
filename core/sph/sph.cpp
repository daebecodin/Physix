#include "sph/sph_detail.h"
#include "math/numerical.h"
#include "barns-hut/bhtree.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <tuple>
#include <utility>

namespace sph
{
    namespace detail
    {
        /** @brief Computes the common factor 1/(pi h^3) for the 3D cubic spline. */
        double kernel_normalization(double h)
        {
            if (!math::positive_finite(h))
            {
                throw std::invalid_argument("SPH smoothing length must be finite and positive.");
            }

            const double inverse_h = 1.0 / h;
            const double normalization = inverse_h / std::numbers::pi * inverse_h * inverse_h;
            if (!math::positive_finite(normalization))
            {
                throw std::overflow_error("SPH kernel normalization is outside the representable range.");
            }

            return normalization;
        }

        /** @brief Evaluates the cubic spline shape at q = distance / h. */
        double kernel_shape(double q)
        {
            if (q < 1.0)
            {
                return 1.0 + q * q * (-1.5 + 0.75 * q);
            }
            if (q < 2.0)
            {
                const double tail = 2.0 - q;
                return 0.25 * tail * tail * tail;
            }
            return 0.0;
        }

        /** @brief Returns the derivative of the kernel shape divided by q for q < 2. */
        double kernel_gradient_factor(double q)
        {
            // Cancel q analytically in the inner branch so coincident particles have zero gradient.
            if (q < 1.0)
            {
                return -3.0 + 2.25 * q;
            }

            const double tail = 2.0 - q;
            return -0.75 * tail * tail / q;
        }

        /** @brief Returns the three components of a - b. */
        std::array<double, 3> difference(const std::array<double, 3>& a,
                                        const std::array<double, 3>& b)
        {
            const auto& [ax, ay, az] = a;
            const auto& [bx, by, bz] = b;
            return {ax - bx, ay - by, az - bz};
        }

        /** @brief Computes the pressure and adiabatic sound speed of an ideal gas. */
        static std::tuple<double, double> ideal_gas(double density, double energy, double gamma)
        {
            const double pressure = (gamma - 1.0) * energy * density;
            return {pressure, std::sqrt(gamma * (pressure / density))};
        }

        /** @brief Tests whether all three components of a vector are finite. */
        static bool finite_vector(const std::array<double, 3>& vector)
        {
            return std::ranges::all_of(vector, [](double component) { return std::isfinite(component); });
        }

        /** @brief Validates gas metadata and trial values used by both SPH formulations. */
        void validate_gas_particle(const SphParticle& particle)
        {
            if (!finite_vector(particle.velocity) || !math::positive_finite(particle.mass) || !math::nonnegative_finite(particle.internal_energy))
            {
                throw std::invalid_argument("SPH requires finite velocities, positive mass, and nonnegative energy.");
            }
        }

        /** @brief Validates viscosity and timestep factors shared by both SPH formulations. */
        void validate_hydrodynamics(const Options& options)
        {
            if (!math::nonnegative_finite(options.viscosity_alpha, options.viscosity_beta) ||
                !math::positive_finite(options.courant_number) || options.courant_number > 1.0 ||
                !math::positive_finite(options.divergence_factor))
            {
                throw std::invalid_argument("Invalid SPH viscosity or timestep coefficients.");
            }
        }

        /**
         * @brief Builds the neighbor index for one SPH evaluation.
         * @param particles Trial gas particles in solver order.
         * @return Octree whose indices are the slots of particles.
         */
        math::Octree build_neighbor_tree(std::span<const SphParticle> particles)
        {
            std::vector<double> positions;
            positions.reserve(3 * particles.size());
            for (const auto& particle : particles)
            {
                positions.insert(positions.end(), particle.position.begin(), particle.position.end());
            }

            return math::Octree(positions);
        }

        /**
         * @brief Reconstructs density by summing the self term and all neighbor contributions.
         * @param particles Trial gas particles.
         * @param samples Output samples with the same size as particles.
         * @param tree Spatial index for the same trial gas positions.
         * @param h Common smoothing length.
         * @param normalization Cubic spline value at zero separation.
         */
        static void sum_density(std::span<const SphParticle> particles, std::span<ParticleEvaluation> samples,
                         const math::Octree& tree, double h, double normalization)
        {
            // The tree validated positions. Check the remaining inputs and add each self term W(0, h).
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                const auto& particle = particles[i];
                validate_gas_particle(particle);
                samples[i].density = particle.mass * normalization;
                samples[i].smoothing_length = h;
            }

            // Add each neighbor pair's contribution to both density sums before computing pressure.
            std::vector<std::size_t> neighbors;
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                tree.query_radius(particles[i].position, 2.0 * h, neighbors);
                for (const std::size_t j : neighbors)
                {
                    // The self term is already in the sum. Visit each distinct pair once.
                    if (j <= i)
                    {
                        continue;
                    }

                    const auto [dx, dy, dz] = difference(particles[i].position, particles[j].position);
                    const double q = std::hypot(dx, dy, dz) / h;
                    const double weight = normalization * kernel_shape(q);
                    samples[i].density += particles[j].mass * weight;
                    samples[j].density += particles[i].mass * weight;
                }
            }
        }

        /**
         * @brief Computes pressure and then sound speed from the reconstructed density.
         * @param particles Trial gas particles with energies and material IDs.
         * @param samples Samples with completed density sums.
         * @param adiabatic_indices Ideal-gas gamma by material ID.
         */
        void compute_thermodynamics(std::span<const SphParticle> particles, std::span<ParticleEvaluation> samples,
                                    const std::unordered_map<std::size_t, double>& adiabatic_indices)
        {
            // Compute pressure from density and internal energy, then compute sound speed from pressure.
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                auto& sample = samples[i];
                const auto material = adiabatic_indices.find(particles[i].material);
                if (material == adiabatic_indices.end() || !std::isfinite(material->second) || material->second <= 1.0)
                {
                    throw std::invalid_argument("SPH gas material must have a finite adiabatic index greater than one.");
                }
                if (!math::positive_finite(sample.density))
                {
                    throw std::overflow_error("SPH density is outside the representable range.");
                }

                const auto [pressure, sound_speed] = ideal_gas(sample.density, particles[i].internal_energy,
                                                              material->second);
                if (!std::isfinite(pressure) || !std::isfinite(sound_speed))
                {
                    throw std::overflow_error("SPH ideal-gas state is outside the representable range.");
                }

                sample.pressure = pressure;
                sample.sound_speed = sound_speed;
            }
        }

        /** @brief OpenSPH standard Monaghan viscosity for a pair with separation scaled by mean h. */
        double standard_viscosity(const ParticleEvaluation& left, const ParticleEvaluation& right,
                                  const Options& options, double q, double velocity_along_separation)
        {
            const double alpha = options.viscosity_alpha;
            const double beta = options.viscosity_beta;
            if (!(velocity_along_separation < 0.0) || (alpha == 0.0 && beta == 0.0))
            {
                return 0.0;
            }

            // Scaling separation by h cancels h squared in the Monaghan denominator.
            const double mu = velocity_along_separation / (q * q + 0.01);
            const double mean_density = 0.5 * left.density + 0.5 * right.density;
            const double mean_sound_speed = 0.5 * left.sound_speed + 0.5 * right.sound_speed;
            return (-alpha * mean_sound_speed * mu + beta * mu * mu) / mean_density;
        }

        /**
         * @brief Adds forces, viscous heating and velocity divergence for each gas pair.
         * @param particles Trial gas positions, velocities and masses.
         * @param samples Thermodynamic state and the derivatives to accumulate.
         * @param tree Index already built for the density pass.
         * @param options Fixed smoothing length and viscosity settings.
         * @param normalization Cubic spline value at zero separation.
         */
        static void accumulate_pair_rates(std::span<const SphParticle> particles, std::span<ParticleEvaluation> samples,
                                   const math::Octree& tree, const Options& options, double normalization)
        {
            const double h = options.smoothing_length;

            // Use the completed thermodynamic state to evaluate pair accelerations and viscous heating.
            std::vector<std::size_t> neighbors;
            for (std::size_t i = 0; i < particles.size(); ++i)
            {
                const auto& a = particles[i];
                auto& left = samples[i];
                tree.query_radius(a.position, 2.0 * h, neighbors);
                for (const std::size_t j : neighbors)
                {
                    // Each force and work contribution updates both particles.
                    if (j <= i)
                    {
                        continue;
                    }

                    const auto& b = particles[j];
                    auto& right = samples[j];
                    const auto [dx, dy, dz] = difference(a.position, b.position);
                    const double q = std::hypot(dx, dy, dz) / h;
                    if (q >= 2.0 || q == 0.0)
                    {
                        continue;
                    }

                    // Scale separation by h first, then form the gradient with respect to particle i.
                    const std::array<double, 3> separation {dx / h, dy / h, dz / h};
                    const double gradient_scale = kernel_gradient_factor(q) * normalization / h;
                    const auto [sx, sy, sz] = separation;
                    const std::array<double, 3> gradient {sx * gradient_scale, sy * gradient_scale,
                                                          sz * gradient_scale};
                    const auto& [gx, gy, gz] = gradient;
                    const auto [vx, vy, vz] = difference(a.velocity, b.velocity);
                    const double velocity_along_separation = vx * sx + vy * sy + vz * sz;
                    const double velocity_dot_gradient = vx * gx + vy * gy + vz * gz;

                    const double viscosity = standard_viscosity(left, right, options, q, velocity_along_separation);

                    // Sum the two pressure coefficients and viscosity, then apply equal and opposite forces.
                    const double coefficient = left.pressure / left.density / left.density +
                                               right.pressure / right.density / right.density + viscosity;
                    for (std::size_t axis = 0; axis < gradient.size(); ++axis)
                    {
                        const double acceleration = -coefficient * gradient[axis];
                        left.acceleration[axis] += b.mass * acceleration;
                        right.acceleration[axis] -= a.mass * acceleration;
                    }

                    // Divide viscous work between both particles and accumulate divergence for pressure work.
                    const double heating = 0.5 * viscosity * velocity_dot_gradient;
                    left.energy_rate += b.mass * heating;
                    right.energy_rate += a.mass * heating;
                    left.velocity_divergence -= (b.mass / left.density) * velocity_dot_gradient;
                    right.velocity_divergence -= (a.mass / right.density) * velocity_dot_gradient;
                }
            }
        }

        /**
         * @brief Applies pressure work and selects the minimum hydrodynamic timestep.
         * @param samples Samples with the completed velocity divergence and pair derivatives.
         * @param options Smoothing length and timestep factors.
         * @return Minimum sound-speed and divergence limits, or infinity if neither applies.
         */
        double finish_energy_and_timestep(std::span<ParticleEvaluation> samples, const Options& options)
        {
            const double courant = options.courant_number;
            const double divergence_factor = options.divergence_factor;
            double suggested_dt = std::numeric_limits<double>::infinity();

            // Apply pressure work using the completed divergence and reduce the timestep limits.
            constexpr double divergence_epsilon = 1e-12; // OpenSPH's double-precision threshold.
            for (auto& sample : samples)
            {
                sample.energy_rate -= (sample.pressure / sample.density) * sample.velocity_divergence;
                if (!finite_vector(sample.acceleration) || !std::isfinite(sample.energy_rate) ||
                    !std::isfinite(sample.velocity_divergence))
                {
                    throw std::overflow_error("SPH derivatives are outside the representable range.");
                }

                if (sample.sound_speed > 0.0)
                {
                    suggested_dt = std::min(suggested_dt, courant * sample.smoothing_length / sample.sound_speed);
                }
                const double divergence = std::abs(sample.velocity_divergence);
                if (divergence > divergence_epsilon)
                {
                    suggested_dt = std::min(suggested_dt, divergence_factor / divergence);
                }
            }

            return suggested_dt;
        }

    }

    double kernel(double distance, double smoothing_length)
    {
        if (!math::nonnegative_finite(distance))
        {
            throw std::invalid_argument("SPH separation must be finite and nonnegative.");
        }

        return detail::kernel_normalization(smoothing_length) * detail::kernel_shape(distance / smoothing_length);
    }

    FixedHSolver::FixedHSolver(Options options)
        : options_(std::move(options)),
          normalization_(detail::kernel_normalization(options_.smoothing_length))
    {
        detail::validate_hydrodynamics(options_);
    }

    Evaluation FixedHSolver::evaluate(std::span<const SphParticle> particles) const
    {
        Evaluation result;
        auto& samples = result.particles;
        samples.resize(particles.size());

        // Build from this stage's XYZ values so the index matches the trial state.
        const auto tree = detail::build_neighbor_tree(particles);

        // 1. Sum the masses weighted by the kernel to reconstruct density.
        detail::sum_density(particles, samples, tree, options_.smoothing_length, normalization_);

        // 2. Use the completed density to compute pressure and sound speed.
        detail::compute_thermodynamics(particles, samples, options_.adiabatic_indices);

        // 3. Use those gas properties to compute forces, heating and divergence.
        detail::accumulate_pair_rates(particles, samples, tree, options_, normalization_);

        // 4. Use the completed divergence for pressure work and the timestep limit.
        result.suggested_dt = detail::finish_energy_and_timestep(samples, options_);
        return result;
    }

    Evaluation evaluate(std::span<const SphParticle> particles, const Options& options)
    {
        return FixedHSolver(options).evaluate(particles);
    }

}
