/**
 * @file
 * @brief N-body system state and time stepping.
 */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>
#include "plot/position_plot.h"
#include "solar_system_bodies.h"
#include "math/energy.h"
#include "math/mechanics.h"
#include "math/orbital.h"
#include "orbit/types.h"
#include <particle.h>
#include "integrators/integrator.h"
#include "math/ode.h"



enum class Preset
{
    SolarSystem,
    SunEarth,
    EarthMoon
};

/**
 * @brief Owns the packed position and velocity state used by the N-body step.
 * @tparam Real Scalar type used for the packed state and time.
 */
template <class Real>
class System
{
    public:
        using real_type = Real; // precision type to be used in the simulation

        /**
         * @brief Creates a fixed-size packed system with zero-initialized state.
         * @param N Number of bodies in the packed state.
         * @param G Gravitational constant used by the step.
         * @param C Speed of light to store with the system.
         */
        System(std::size_t N, Real G, Real C);

        /**
         * @brief Replaces the packed state values for all bodies.
         * @param pos Positions as one xyz triple per body.
         * @param vel Velocities as one xyz triple per body.
         * @param m One mass per body.
         * @param r One radius per body.
         * @throws std::invalid_argument If a buffer has the wrong length.
         */
        void set_state(const std::vector<Real>& pos,
                const std::vector<Real>& vel,
                const std::vector<Real>& m,
                const std::vector<Real>& r);
        /**
         * @brief Advances the packed state and clock by one forward Euler step.
         * @param dt Duration of the step.
         * @param integrator Chosen integration algorithm.
         * @throws std::invalid_argument If a nonzero-mass source overlaps another body.
         */
        void step(Real dt, const math::Integrator&);

        /**
         * @brief Sets the gravitational constant used by later steps.
         * @param gravity Finite, nonnegative gravitational constant.
         * @throws std::invalid_argument If gravity is negative or nonfinite.
         */
        void set_gravity(Real gravity);

        /**
         * @brief Reads the current simulation time.
         * @return The start time plus the elapsed steps.
         */
        Real time() const;

        /**
         * @brief Reads the count of bodies used by the packed solver.
         * @return The body count established at construction.
         */
        std::size_t size() const;

        /**
         * @brief Borrows the current packed positions.
         * @return A read-only view of one xyz position triple per body.
         */
        std::span<const Real> positions() const;

        /**
         * @brief Borrows the current packed velocities.
         * @return A read-only view of one xyz velocity triple per body.
         */
        std::span<const Real> velocities() const;

        /**
         * @brief Adds a particle to the owned ParticleBatch.
         * @param p Initial conditions for the particle.
         * @return The ID assigned by the batch.
         * @note The packed state used by step() is populated separately via set_state() or Problem.
         */
        ParticleId add(const ParticleInitialConditions& p);

        /*
         * read only position views
         */
        std::span<const double> x() const;
        std::span<const double> y() const;
        std::span<const double> z() const;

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
        std::size_t N_;
        Real G_; // gravity constant
        Real C_; // light speed constant
        Real t_; // system time

        std::vector<Real> state_;
        std::vector<Real> derivatives_;
        std::vector<Real> mass_;
        std::vector<Real> radius_;

        /*
         * particle storage unite for a system
         */
        ParticleBatch particles;

        /*
         * 
         */
        void step_batch(Real dt, const math::Integrator&);



};

    template <class Real>
inline System<Real>::System(std::size_t N, Real G, Real C)
    : N_(N),
    G_(G),
    C_(C),
    t_(static_cast<Real>(0)),
    state_(6 * N),
    derivatives_(6 * N),
    mass_(N),
    radius_(N),
    particles("System")
{}

    template <class Real>
inline void System<Real>::set_state(const std::vector<Real>& pos,
        const std::vector<Real>& vel,
        const std::vector<Real>& m,
        const std::vector<Real>& r)
{
    if (pos.size() != 3 * N_ || vel.size() != 3 * N_ || m.size() != N_ || r.size() != N_)
        throw std::invalid_argument("Invalid system state sizes.");

    std::copy(pos.begin(), pos.end(), state_.begin());
    std::copy(vel.begin(), vel.end(), state_.begin() + 3 * N_);
    mass_ = m;
    radius_ = r;
}

    template <class Real>
inline void System<Real>::step(Real dt, const math::Integrator& integrator)
{
    step_batch(dt, integrator);
    t_ += dt;
}

    template <class Real>
inline void System<Real>::set_gravity(Real gravity)
{
    if (!std::isfinite(gravity) || gravity < 0)
        throw std::invalid_argument("Invalid gravity");
    G_ = gravity;
}

template <class Real>
inline Real System<Real>::time() const
{
    return t_;
}

template <class Real>
inline std::size_t System<Real>::size() const
{
    return N_;
}

template <class Real>
inline std::span<const Real> System<Real>::positions() const
{
    return std::span<const Real>(state_).first(3 * N_);
}

template <class Real>
inline std::span<const Real> System<Real>::velocities() const
{
    return std::span<const Real>(state_).subspan(3 * N_);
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
inline Physix::Plot::PositionSnapshot System<Real>::snapshotPositions() const
{
    Physix::Plot::PositionSnapshot snapshot;
    const auto snap_x = x();
    snapshot.x.assign(snap_x.begin(), snap_x.end());
    const auto snap_y = y();
    snapshot.y.assign(snap_y.begin(), snap_y.end());
    const auto snap_z = z();
    snapshot.z.assign(snap_z.begin(), snap_z.end());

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
    System<Real> system(0, G, C);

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
inline void System<Real>::step_batch(Real dt, const math::Integrator& integrator)
{
    // vector to hold system state
    const auto count = particles.batchSize();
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

    /*
     * When an integrator calls evaluate, it supplied the position and velocity vectors
     * One call fills derivatives for all bodies
     *
     * this Pointer to current system to use G_ and particle.masses()
     * count Copy of body count in a system
     *
     * @param current_state The position and velocity data at an instant
     * @param derivatives Output buffer of for evaluated derivatives
     */
    const auto evaluate = [this, count](std::span<const double> current_state, std::span<double> derivatives)
    {
        /*
         * The ODE solver find the mutual gravitational acceleration 
         */
        math::ode_n_body_first_order<double>(current_state, count, G_, particles.masses(), derivatives);
    };

    // integrate each particle
    integrator.step(state, evaluate, dt);

    // fill position and velocity vectors of evaluated particles
    const std::span<double> updated(state);
    particles.setState(updated.first(3 * count), updated.subspan(3 * count));
}
