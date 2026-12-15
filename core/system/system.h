/**
 * @file
 * @brief N-body system state and time stepping.
 */
#pragma once
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>
#include "gravity_solver.h"
#include "plot/position_plot.h"
#include "solar_system_bodies.h"
#include "math/energy.h"
#include "math/mechanics.h"
#include "math/orbital.h"
#include "orbit/types.h"
#include <particle.h>
#include "integrators/integrator.h"

/*
 * 
 */
template<typename Real>
static inline Real new_time(Real t, double dt)
{
    return t + static_cast<Real>(dt);
}


enum class Preset
{
    SolarSystem,
    SunEarth,
    EarthMoon
};

/**
 * @brief Owns the particle batch and advances it under mutual gravity.
 * @tparam Real Scalar type for time and the system constants. Particle coordinates use double.
 */
template <class Real>
class System
{
    public:
        using real_type = Real;

        /**
         * @brief Creates an empty system with its simulation clock set to zero.
         * @param G Gravitational constant used by the step.
         * @param C Speed of light to store with the system.
         */
        System(Real G, Real C);

        /**
         * @brief Advances the particle state and clock by one integration step.
         * @param dt Duration of the step.
         * @param integrator Chosen integration algorithm.
         * @throws std::invalid_argument If a nonzero-mass source overlaps another body.
         */
        math::StepResult step(Real dt, const math::Integrator& integrator);

        /**
         * @brief Sets the gravitational constant used by later steps.
         * @param gravity Finite, nonnegative gravitational constant.
         * @throws std::invalid_argument If gravity is negative or nonfinite.
         */
        void set_gravity(Real gravity);

        /**
         * @brief Selects the gravity solver used by subsequent steps.
         * @param solver Solver to use. A new system defaults to direct gravity.
         */
        void set_gravity_solver(GravitySolver solver);

        /** @brief Returns the solver selected for subsequent steps. */
        GravitySolver gravity_solver() const;

        /**
         * @brief Sets the Barnes–Hut threshold for accepting distant cells.
         * @param opening_angle Finite, nonnegative cell width to distance ratio.
         * The default is 0.5. Zero evaluates individual sources.
         * @throws std::invalid_argument If the threshold is negative or nonfinite.
         */
        void set_barnes_hut_opening_angle(double opening_angle);

        /**
         * @brief Reads the current simulation time.
         * @return The start time plus the elapsed steps.
         */
        Real time() const;

        /**
         * @brief Returns the current number of particles in the system.
         */
        std::size_t size() const;

        /**
         * @brief Adds a particle to the owned ParticleBatch.
         * @param p Initial conditions for the particle.
         * @return The ID assigned by the batch.
         */
        ParticleId add(const ParticleInitialConditions& p);

        /**
         * @brief Borrows the current x coordinates in particle order.
         * @details Reacquire all coordinate and velocity views after add().
         */
        std::span<const double> x() const;
        /** @brief Borrows the current y coordinates in particle order. */
        std::span<const double> y() const;
        /** @brief Borrows the current z coordinates in particle order. */
        std::span<const double> z() const;
        /** @brief Borrows the current x velocities in particle order. */
        std::span<const double> vx() const;
        /** @brief Borrows the current y velocities in particle order. */
        std::span<const double> vy() const;
        /** @brief Borrows the current z velocities in particle order. */
        std::span<const double> vz() const;

        /*
         * returns current position arrays in system
         */
        Physix::Plot::PositionSnapshot snapshotPositions() const;

        /**
         * @brief Takes a snapshot of the current particle positions and plots it.
         * @param options Plot appearance and optional styles in particle order.
         */
        void plot(const Physix::Plot::Options& options = {}) const;

        /*
         * @brief Returns total energy of a system
         */
        double total_energy() const;

        /** @brief Returns the angular momentum about the center of mass. */
        std::array<double, 3> angular_momentum() const;

        /** @brief Estimates the selected pair's eccentricity and orbital period. */
        orbit::OrbitalElements orbital_elements(orbit::OrbitPair pair) const;

        /**
         * @brief Builds a system with a batch of the supplied particles.
         * @param particles Initial conditions for each particle.
         * @param G Gravitational constant in the system's units.
         * @param C Speed of light in the system's units.
         * @return A system containing the supplied particles.
         */
        static System build(std::span<const ParticleInitialConditions> particles, Real G, Real C);

        /**
         * @brief Builds a system with the particles from a named preset.
         * @param preset Initial conditions to load.
         * @return A system containing the particles for the preset.
         * @throws std::invalid_argument If the preset is unknown.
         */
        static System build_preset(const Preset preset);

    private:
        Real G_; // gravity constant
        Real C_; // light speed constant
        Real t_; // system time
        GravitySolver gravity_solver_ = GravitySolver::Direct;
        double barnes_hut_opening_angle_ = 0.5;

        ParticleBatch particles;

        /*
         * 
         */
        math::StepResult step_batch(Real dt, const math::Integrator&);



};

template <class Real>
inline System<Real>::System(Real G, Real C)
    : G_(G), C_(C), t_{}, particles("System")
{}

    template <class Real>
inline math::StepResult System<Real>::step(Real dt, const math::Integrator& integrator)
{
    return step_batch(dt, integrator);
}

    template <class Real>
inline void System<Real>::set_gravity(Real gravity)
{
    if (!std::isfinite(gravity) || gravity < 0)
        throw std::invalid_argument("Invalid gravity");
    G_ = gravity;
}

template <class Real>
inline void System<Real>::set_gravity_solver(GravitySolver solver)
{
    gravity_solver_ = solver;
}

template <class Real>
inline GravitySolver System<Real>::gravity_solver() const
{
    return gravity_solver_;
}

template <class Real>
inline void System<Real>::set_barnes_hut_opening_angle(double opening_angle)
{
    if (!std::isfinite(opening_angle) || opening_angle < 0.0)
        throw std::invalid_argument("Barnes–Hut opening angle must be finite and nonnegative.");

    barnes_hut_opening_angle_ = opening_angle;
}

template <class Real>
inline Real System<Real>::time() const
{
    return t_;
}

template <class Real>
inline std::size_t System<Real>::size() const
{
    return particles.batchSize();
}

    template <class Real>
inline ParticleId System<Real>::add(const ParticleInitialConditions& p)
{
    return particles.add(p);
}

template <class Real>
inline std::span<const double> System<Real>::x() const
{
    return particles.x();
}

template <class Real>
inline std::span<const double> System<Real>::y() const
{
    return particles.y();
}

template <class Real>
inline std::span<const double> System<Real>::z() const
{
    return particles.z();
}

template <class Real>
inline std::span<const double> System<Real>::vx() const
{
    return particles.vx();
}

template <class Real>
inline std::span<const double> System<Real>::vy() const
{
    return particles.vy();
}

template <class Real>
inline std::span<const double> System<Real>::vz() const
{
    return particles.vz();
}

template <class Real>
inline Physix::Plot::PositionSnapshot System<Real>::snapshotPositions() const
{
    Physix::Plot::PositionSnapshot snapshot;
    auto& [saved_x, saved_y, saved_z] = snapshot;
    const auto snap_x = x();
    saved_x.assign(snap_x.begin(), snap_x.end());
    const auto snap_y = y();
    saved_y.assign(snap_y.begin(), snap_y.end());
    const auto snap_z = z();
    saved_z.assign(snap_z.begin(), snap_z.end());

    return snapshot;

}

inline void Physix::Plot::PositionSnapshot::plot(const Physix::Plot::Options& options) const
{
    Physix::Plot::positions(x, y, z, options);
}

template <class Real>
inline void System<Real>::plot(const Physix::Plot::Options& options) const
{
    snapshotPositions().plot(options);
}

template <class Real>
double System<Real>::total_energy() const
{
    return math::compute_total_energy(particles, G_);
}

template <class Real>
std::array<double, 3> System<Real>::angular_momentum() const
{
    return math::compute_angular_momentum(particles);
}

template <class Real>
orbit::OrbitalElements System<Real>::orbital_elements(orbit::OrbitPair pair) const
{
    return math::compute_orbital_elements(particles, G_, pair);
}


    template <class Real>
inline System<Real> System<Real>::build(std::span<const ParticleInitialConditions> particles, Real G, Real C )
{
    System<Real> system(G, C);

    for (const auto& p : particles)
    {
        system.add(p);
    }

    return system;
}

    template <class Real>
inline System<Real> System<Real>::build_preset(const Preset preset)
{
    namespace initial = Physix::InitialConditions;

    const Real G = static_cast<Real>(initial::G);
    const Real C = static_cast<Real>(initial::C);

    switch (preset)
    {
        case Preset::SunEarth:
            {
                const std::array particles{initial::Sun, initial::Earth};
                return build(particles, G, C);
            }
        case Preset::EarthMoon:
            {
                const std::array particles{initial::Earth, initial::Moon};
                return build(particles, G, C);
            }
        case Preset::SolarSystem:
            {
                const std::array particles
                {
                    initial::Sun, initial::Mercury, initial::Venus, initial::Earth,
                    initial::Mars, initial::Jupiter, initial::Saturn, initial::Uranus,
                    initial::Neptune
                };
                return build(particles, G, C);
            }
    }

    throw std::invalid_argument("Unknown initial-condition preset.");
}


/*
 * 
 */
    template <class Real>
inline math::StepResult System<Real>::step_batch(Real dt, const math::Integrator& integrator)
{
    // vector to hold system state
    const auto count = size();
    std::vector<double> state(6 * count);

    // set particles in each dim one at a time
    for (std::size_t i = 0; i < count; ++i)
    {
        state[3 * i] = particles.x()[i];
        state[3 * count + 3 * i] = particles.vx()[i];

        state[3 * i + 1] = particles.y()[i];
        state[3 * count + 3 * i + 1] = particles.vy()[i];

        state[3 * i + 2] = particles.z()[i];
        state[3 * count + 3 * i + 2] = particles.vz()[i];

    }

    // Evaluate gravity using the trial positions supplied at each integrator stage.
    const auto evaluate = [this](std::span<const double> current_state, std::span<double> derivatives)
    {
        math::evaluate_gravity_derivatives(gravity_solver_, current_state, particles.masses(),
                                          G_, derivatives, barnes_hut_opening_angle_);
    };

    // integrate each particle
    const auto result = integrator.step(state, evaluate, dt);

    // fill position and velocity vectors of evaluated particles
    const std::span<double> updated(state);

    // compute delta time
    const Real next_time = new_time(t_, result.dt_used);
    bool invalid_t = (next_time == t_) || !(std::isfinite(next_time));
    if (invalid_t)
    {
        throw std::invalid_argument("new_time invalid");
    }

    particles.setState(updated.first(3 * count), updated.subspan(3 * count));

    t_ = next_time;

    return result;

}
