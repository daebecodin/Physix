#pragma once

#include "../bodies/vector3.h"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <numbers>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace sim::sph {

using Vec = Vector<double>;

/** @brief One moving fluid volume element, or a gravity-only point mass.
 * A resolved planet consists of many fluid particles, not one particle.
 * Use one consistent unit system throughout (SI or nondimensional units).
 */
struct Particle {
    Vec position{0, 0, 0}; ///< Position [length].
    Vec velocity{0, 0, 0}; ///< Velocity [length/time].
    double mass = 1; ///< Positive, constant mass.
    double internal_energy = 0; ///< Specific thermal energy [velocity squared].
    unsigned material = 0; ///< Material identifier passed to the equation of state.
    bool fluid = true; ///< False excludes this particle from all SPH terms.
};

/** @brief Thermodynamic state returned by an equation of state. */
struct Thermodynamics {
    double pressure; ///< Nonnegative pressure [mass/(length*time squared)].
    double sound_speed; ///< Nonnegative adiabatic sound speed [length/time].
};

/** @brief Map (density, specific internal energy, material ID) to pressure and sound speed.
 * Callbacks must be deterministic and must not mutate simulation state.
 */
using EquationOfState = std::function<Thermodynamics(double, double, unsigned)>;

/** @brief Construct an ideal-gas closure P=(gamma-1)*rho*u.
 * @param gamma Adiabatic index, finite and greater than one.
 * @return Equation of state accepting density, specific energy and material ID.
 */
inline EquationOfState ideal_gas(double gamma = 5.0 / 3.0) {
    if (!std::isfinite(gamma) || gamma <= 1) throw std::invalid_argument("gamma must exceed one");
    return [gamma](double density, double energy, unsigned) {
        return Thermodynamics{(gamma - 1) * density * energy,
                              std::sqrt(gamma * (gamma - 1) * energy)};
    };
}

/** @brief Fixed-resolution, three-dimensional SPH configuration. */
struct Options {
    double smoothing_length = 1; ///< Fixed common h; kernel support radius is 2h.
    double gravitational_constant = 6.67430e-11; ///< G; use zero to disable gravity.
    double gravity_softening = 0.1; ///< Positive Plummer softening length, independent of h.
    double viscosity_alpha = 1; ///< Linear artificial shock viscosity, nonnegative.
    double viscosity_beta = 2; ///< Quadratic artificial shock viscosity, nonnegative.
    double courant_factor = 0.2; ///< Timestep safety factor in (0,1].
};

/** @brief Instantaneous derivatives and reconstructed fluid quantities. */
struct Evaluation {
    std::vector<Vec> acceleration;
    std::vector<double> energy_rate;
    std::vector<double> density; ///< Zero for gravity-only particles.
    std::vector<Thermodynamics> thermodynamics;
    double suggested_dt = std::numeric_limits<double>::infinity();
};

namespace detail {
inline Vec difference(const Vec& a, const Vec& b) {
    return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
}
inline double dot(const Vec& a, const Vec& b) {
    return a[0]*b[0] + a[1]*b[1] + a[2]*b[2];
}
inline bool nonnegative(double x) { return std::isfinite(x) && x >= 0; }
inline void validate(std::span<const Particle> particles) {
    for (const auto& p : particles) {
        if (!std::isfinite(p.mass) || p.mass <= 0 || !nonnegative(p.internal_energy))
            throw std::invalid_argument("SPH requires positive mass and nonnegative finite energy");
        for (int k = 0; k < 3; ++k)
            if (!std::isfinite(p.position[k]) || !std::isfinite(p.velocity[k]))
                throw std::invalid_argument("SPH position and velocity must be finite");
    }
}
}

/** @brief Reference CPU solver for compressible fluids with mutual gravity.
 * Uses a 3D cubic spline, fixed common h, symmetric pressure forces, Monaghan
 * viscosity and compatible pressure/viscous heating. All pairs are evaluated:
 * O(N^2) work and O(N) storage. No boundaries, cooling, sinks or solid strength.
 */
class Solver {
    Options options_;
    EquationOfState eos_;

public:
    /** @brief Create a solver independent of rendering and scenario setup.
     * @param options Resolution, gravity, viscosity and timestep settings.
     * @param eos Material closure; defaults to an ideal gas, not rock or ice.
     */
    explicit Solver(Options options = {}, EquationOfState eos = ideal_gas())
        : options_(options), eos_(std::move(eos)) {
        if (!std::isfinite(options.smoothing_length) || options.smoothing_length <= 0 ||
            !std::isfinite(options.gravity_softening) || options.gravity_softening <= 0 ||
            !detail::nonnegative(options.gravitational_constant) ||
            !detail::nonnegative(options.viscosity_alpha) ||
            !detail::nonnegative(options.viscosity_beta) ||
            !std::isfinite(options.courant_factor) || options.courant_factor <= 0 ||
            options.courant_factor > 1 || !eos_)
            throw std::invalid_argument("Invalid SPH options or equation of state");
    }

    /** @brief Evaluate the normalized 3D cubic-spline kernel W(r,h).
     * @param radius Nonnegative finite separation in length units.
     * @return Kernel weight [inverse volume], zero at and beyond 2h.
     */
    double kernel(double radius) const {
        if (!detail::nonnegative(radius)) throw std::invalid_argument("Invalid kernel radius");
        const double h = options_.smoothing_length, q = radius / h;
        const double shape = q < 1 ? 1 - 1.5*q*q + 0.75*q*q*q :
                             q < 2 ? 0.25*std::pow(2-q, 3) : 0;
        return shape / (std::numbers::pi * h*h*h);
    }

    /** @brief Evaluate the radial derivative dW/dr, including zero at r=0.
     * @param radius Nonnegative finite separation in length units.
     * @return Radial kernel derivative [inverse length to the fourth power].
     */
    double kernel_derivative(double radius) const {
        if (!detail::nonnegative(radius)) throw std::invalid_argument("Invalid kernel radius");
        const double h = options_.smoothing_length, q = radius / h;
        const double slope = q < 1 ? -3*q + 2.25*q*q : q < 2 ? -0.75*(2-q)*(2-q) : 0;
        return slope / (std::numbers::pi * h*h*h*h);
    }

    /** @brief Reconstruct density and evaluate forces, heating and timestep limits.
     * @param particles Fluid elements and optional moving gravity-only masses.
     * @return Derivatives, fluid diagnostics and a conservative timestep estimate.
     * @throws std::invalid_argument For invalid state or thermodynamic output.
     */
    Evaluation evaluate(std::span<const Particle> particles) const {
        detail::validate(particles);
        const auto n = particles.size();
        Evaluation out;
        out.acceleration.assign(n, Vec{0, 0, 0});
        out.energy_rate.assign(n, 0);
        out.density.assign(n, 0);
        out.thermodynamics.assign(n, {0, 0});
        std::vector<double> signal(n, 0);
        const double h = options_.smoothing_length;
        for (std::size_t i = 0; i < n; ++i) {
            if (!particles[i].fluid) continue;
            for (const auto& p : particles) {
                if (!p.fluid) continue;
                const auto r = detail::difference(particles[i].position, p.position);
                out.density[i] += p.mass * kernel(std::sqrt(detail::dot(r, r)));
            }
            if (!std::isfinite(out.density[i]) || out.density[i] <= 0)
                throw std::invalid_argument("Invalid SPH density; check units and resolution");
            out.thermodynamics[i] = eos_(out.density[i], particles[i].internal_energy, particles[i].material);
            const auto t = out.thermodynamics[i];
            if (!detail::nonnegative(t.pressure) || !detail::nonnegative(t.sound_speed))
                throw std::invalid_argument("Equation of state returned invalid pressure or sound speed");
            signal[i] = (1 + options_.viscosity_alpha) * t.sound_speed;
        }
        for (std::size_t i = 0; i < n; ++i) {
            for (std::size_t j = i + 1; j < n; ++j) {
                const auto& a = particles[i]; const auto& b = particles[j];
                const Vec r = detail::difference(a.position, b.position);
                const Vec v = detail::difference(a.velocity, b.velocity);
                const double r2 = detail::dot(r, r), radius = std::sqrt(r2);
                const double softened = r2 + options_.gravity_softening*options_.gravity_softening;
                double coefficient = -options_.gravitational_constant / (softened*std::sqrt(softened));
                if (a.fluid && b.fluid && radius < 2*h && radius > 0) {
                    const double rv = detail::dot(r, v);
                    const double mu = rv < 0 ? h*rv/(r2 + 0.01*h*h) : 0;
                    const double c = 0.5*(out.thermodynamics[i].sound_speed + out.thermodynamics[j].sound_speed);
                    const double viscosity = (-options_.viscosity_alpha*c*mu + options_.viscosity_beta*mu*mu)
                                             / (0.5*(out.density[i] + out.density[j]));
                    const double ai = out.thermodynamics[i].pressure / (out.density[i]*out.density[i]);
                    const double aj = out.thermodynamics[j].pressure / (out.density[j]*out.density[j]);
                    const double gradient = kernel_derivative(radius)/radius;
                    coefficient -= (ai + aj + viscosity)*gradient;
                    // These work terms balance the pair's kinetic energy derivative.
                    out.energy_rate[i] += b.mass*(ai + 0.5*viscosity)*rv*gradient;
                    out.energy_rate[j] += a.mass*(aj + 0.5*viscosity)*rv*gradient;
                    const double speed = (1 + options_.viscosity_alpha)*2*c - 2*options_.viscosity_beta*mu;
                    signal[i] = std::max(signal[i], speed);
                    signal[j] = std::max(signal[j], speed);
                }
                for (int k = 0; k < 3; ++k) {
                    out.acceleration[i][k] += b.mass*coefficient*r[k];
                    out.acceleration[j][k] -= a.mass*coefficient*r[k];
                }
                // Resolve gravity encounters even for particles outside the SPH support.
                const double speed = std::sqrt(detail::dot(v, v));
                if (options_.gravitational_constant > 0 && speed > 0)
                    out.suggested_dt = std::min(out.suggested_dt, options_.courant_factor*std::sqrt(softened)/speed);
            }
        }
        for (std::size_t i = 0; i < n; ++i) {
            const double acceleration = std::sqrt(detail::dot(out.acceleration[i], out.acceleration[i]));
            if (!std::isfinite(acceleration) || !std::isfinite(out.energy_rate[i]))
                throw std::invalid_argument("Nonfinite SPH derivatives; check units and state");
            if (signal[i] > 0) out.suggested_dt = std::min(out.suggested_dt, options_.courant_factor*h/signal[i]);
            if (acceleration > 0) out.suggested_dt = std::min(out.suggested_dt,
                options_.courant_factor*std::sqrt(std::min(h, options_.gravity_softening)/acceleration));
            if (out.energy_rate[i] < 0) out.suggested_dt = std::min(out.suggested_dt,
                options_.courant_factor*particles[i].internal_energy / -out.energy_rate[i]);
        }
        return out;
    }

    /** @brief Advance with explicit midpoint RK2, including velocity-dependent heating.
     * @param particles State updated only after the entire candidate step validates.
     * @param dt Positive finite timestep, no larger than the estimated stability limit.
     * @throws std::invalid_argument If dt/state is invalid; reduce dt and retry.
     * This is second order, not symplectic or exactly energy conserving in time.
     */
    void step(std::span<Particle> particles, double dt) const {
        if (!std::isfinite(dt) || dt <= 0) throw std::invalid_argument("dt must be finite and positive");
        const auto first = evaluate(particles);
        if (dt > first.suggested_dt) throw std::invalid_argument("dt exceeds SPH stability estimate");
        std::vector<Particle> middle(particles.begin(), particles.end());
        auto advance = [&](std::vector<Particle>& target, std::span<const Particle> state,
                           const Evaluation& rates, double interval) {
            for (std::size_t i = 0; i < particles.size(); ++i) {
                for (int k = 0; k < 3; ++k) {
                    target[i].position[k] = particles[i].position[k] + interval*state[i].velocity[k];
                    target[i].velocity[k] = particles[i].velocity[k] + interval*rates.acceleration[i][k];
                }
                target[i].internal_energy = particles[i].internal_energy + interval*rates.energy_rate[i];
            }
        };
        advance(middle, particles, first, dt/2);
        const auto midpoint = evaluate(middle);
        if (dt > midpoint.suggested_dt) throw std::invalid_argument("dt exceeds midpoint stability estimate");
        std::vector<Particle> next(particles.begin(), particles.end());
        advance(next, middle, midpoint, dt);
        evaluate(next); // Validate before committing; never silently clamp thermal energy.
        std::copy(next.begin(), next.end(), particles.begin());
    }
};
} // namespace sim::sph
