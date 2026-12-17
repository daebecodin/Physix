/**
 * @file
 * @brief Particle system state and integration of gravity and gas dynamics.
 */
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <memory>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>
#include "gravity_solver.h"
#include "math/numerical.h"
#include "debris.h"
#include "plot/position_plot.h"
#include "constants/solar_system_constants.h"
#include "demo/presets/preset.h"
#include <type_traits>
#include "math/energy.h"
#include "math/gravity_detail.h"
#include "math/mechanics.h"
#include "math/orbital.h"
#include "orbit/types.h"
#include "sph/sampling.h"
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


/** @brief Mechanical and thermal initial conditions for one gas particle. */
struct GasInitialConditions
{
    ParticleInitialConditions particle;
    double internal_energy {}; ///< Specific internal energy, in energy per unit mass.
    std::size_t material {}; ///< Material ID interpreted by the SPH solver.
};

/** @brief Accepted position and radius of a non-gas body. */
struct BodySample
{
    std::array<double, 3> position {};
    double radius {};
};

/**
 * @brief Owns the particle batch and advances it under gravity and optional hydrodynamics.
 * @tparam Real Scalar type for time and the system constants. Particle coordinates use double.
 */
template <class Real>
class System
{
    public:
        using real_type = Real;
        class Builder;

        /** @brief Creates an empty system using AU, days, and solar masses. */
        System();

        /**
         * @brief Creates an empty system with its simulation clock set to zero.
         * @param G Gravitational constant used by the step.
         * @param C Speed of light to store with the system.
         */
        System(Real G, Real C);

        /**
         * @brief Advances the system by one step using its configured SPH solver when needed.
         * @param dt Duration of the step.
         * @param integrator Chosen integration algorithm.
         * @throws std::invalid_argument If a nonzero-mass source overlaps another body.
         * @throws std::logic_error If the system has gas and no SPH solver was configured.
         */
        math::StepResult step(Real dt, const math::Integrator& integrator);

        /**
         * @brief Advances mechanical and thermal state under gravity and SPH.
         * @details Embedded RK limits its trials using the SPH stability estimate.
         * For fixed-step methods, the caller chooses a timestep appropriate for that limit.
         * @param dt Finite, positive timestep for gas, in simulation units.
         * @param integrator General first-order integrator or one that supports split gas timesteps.
         * @param solver SPH formulation evaluated for the gas particles at each stage.
         * @return The integrator's accepted and next proposed timestep.
         * @throws std::invalid_argument If the gas timestep, integrator, or trial state is invalid.
         * @throws std::domain_error If the accepted gas state is nonfinite or has negative energy.
         */
        math::StepResult step(Real dt, const math::Integrator& integrator, const sph::Solver& solver);

        /**
         * @brief Sets the gravitational constant used by later steps.
         * @param gravity Finite, nonnegative gravitational constant.
         * @throws std::invalid_argument If gravity is negative or nonfinite.
         */
        void set_gravity(Real gravity);

        /** @brief Returns the gravitational constant in the system's units. */
        Real gravity() const { return G_; }

        /** @brief Sets the stored speed of light to a finite, nonnegative value. */
        void set_speed_of_light(Real speed);

        /** @brief Returns the stored speed of light in the system's units. */
        Real speed_of_light() const { return C_; }

        /**
         * @brief Selects the gravity solver used by subsequent steps.
         * @param solver Solver to use. A new system defaults to direct gravity.
         */
        void set_gravity_solver(GravitySolver solver);

        /** @brief Returns the solver selected for subsequent steps. */
        GravitySolver gravity_solver() const;

        /** @brief Sets a finite, nonnegative Plummer softening length for gravity. */
        void set_gravity_softening(double length)
        {
            math::checkedSofteningSquared(length);
            gravity_softening_ = length;
        }
        double gravity_softening() const { return gravity_softening_; }

        /**
         * @brief Sets the Barnes–Hut threshold for accepting distant cells.
         * @param opening_angle Finite, nonnegative cell width to distance ratio.
         * The default is 0.5. Zero evaluates individual sources.
         * @throws std::invalid_argument If the threshold is negative or nonfinite.
         */
        void set_barnes_hut_opening_angle(double opening_angle);
        double barnes_hut_opening_angle() const { return barnes_hut_opening_angle_; }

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

        /** @brief Adds a massive particle that bounces against debris and can be absorbed by solids. */
        ParticleId add_debris(const ParticleInitialConditions& particle);

        bool is_debris(ParticleId id) const
        {
            return !debris_slots_.empty() && std::ranges::binary_search(debris_slots_, particles.slotFor(id));
        }

        /** @brief Removes a particle by ID. Returns false for an unknown ID. */
        bool erase(ParticleId id);

        /** @brief Borrows the accepted particle state for a live view. */
        const ParticleBatch& particle_batch() const { return particles; }

        /** @brief Applies an update to the mechanical state of a particle with a stable ID. */
        void set_particle_state(ParticleId id, const std::array<double, 3>& position,
                                const std::array<double, 3>& velocity, double mass, double radius);

        /** @brief Returns the accepted position of a particle by ID. */
        std::array<double, 3> position(ParticleId id) const { return particles.position(id); }

        /** @brief Returns the accepted velocity of a particle by ID. */
        std::array<double, 3> velocity(ParticleId id) const { return particles.velocity(id); }

        /**
         * @brief Adds a particle and stores its accepted thermal state in gas insertion order.
         * @param gas Initial mechanical and thermal conditions.
         * @return The ID assigned by the particle batch.
         * @throws std::invalid_argument If the mass is not finite and positive or the
         * specific internal energy is not finite and nonnegative.
         */
        ParticleId add_gas(const GasInitialConditions& gas);

        /** @brief Returns whether the particle has an SPH thermal state. */
        bool is_gas(ParticleId id) const
        {
            return !gas_.empty() &&
                   std::ranges::binary_search(gas_, particles.slotFor(id), {}, &GasState::particle_slot);
        }

        /** @brief Copies non-gas bodies in particle-slot order. */
        std::vector<BodySample> sample_bodies() const;

        /**
         * @brief Samples the accepted gas state using the configured SPH solver.
         * @throws std::logic_error If the system has gas and no SPH solver was configured.
         */
        sph::GasSnapshot sample_gas() const;

        /**
         * @brief Samples the accepted gas state at the current system time.
         * @param solver SPH formulation used to evaluate the gas properties.
         * @return An owning snapshot in gas insertion order, with density and pressure
         * evaluated at the positions and energies stored in the snapshot.
         */
        sph::GasSnapshot sample_gas(const sph::Solver& solver) const;

        /**
         * @brief Copies the accepted state into a flat integration buffer.
         * @return XYZ positions and then XYZ velocities in particle-slot order,
         * followed by specific internal energies in gas insertion order.
         */
        std::vector<double> pack_state() const;

        /**
         * @brief Borrows the current x coordinates in particle order.
         * @details Reacquire all coordinate and velocity views after adding or removing particles.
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

        /** @brief Returns kinetic, gravitational potential, and gas internal energy. */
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
        double gravity_softening_ = 0.0;

        ParticleBatch particles;

        /** @brief Thermal state and its link to the mechanical particle data. */
        struct GasState
        {
            std::size_t particle_slot; ///< Slot in ParticleBatch, independent of gas order.
            std::size_t material;
            double internal_energy;
        };

        std::vector<GasState> gas_;
        std::shared_ptr<const sph::Solver> sph_solver_;
        std::vector<std::size_t> debris_slots_;

        std::vector<Physix::Debris::ContactParticle> resolve_debris(std::span<double> state) const;

        /**
         * @brief Gathers SPH particles from an accepted or trial packed state.
         * @param state Packed positions, velocities, and gas energies.
         * @param gas_particles Output buffer with one entry per gas record.
         */
        void gather_sph_particles(std::span<const double> state, std::span<sph::SphParticle> gas_particles) const;

        /**
         * @brief Adds hydrodynamic acceleration and sets the gas energy rates for a trial state.
         * @param solver SPH formulation for the current step.
         * @param current_state Integrator trial positions, velocities, and gas energies.
         * @param derivatives Buffer with space for accelerations and gas energy rates.
         * @param trial_gas Reusable buffer with one entry per gas record.
         * @return Stability timestep suggested for the trial state.
         */
        double evaluate_sph_derivatives(const sph::Solver& solver, std::span<const double> current_state,
                                        std::span<double> derivatives, std::span<sph::SphParticle> trial_gas) const;

        /**
         * @brief Tests whether the packed gas state can be evaluated or committed.
         * @param state Mechanical state and specific internal energies.
         * @param mechanical_size Offset where the gas energy block begins.
         * @return Whether all values are finite and the gas energies are nonnegative.
         */
        static bool valid_gas_state(std::span<const double> state, std::size_t mechanical_size);

        /**
         * @brief Connects the integrator to the force evaluators for the packed state.
         * @param[in,out] state Packed trial state that the integrator advances.
         * @param dt Proposed timestep.
         * @param integrator Algorithm that chooses when to call each evaluator.
         * @param solver SPH formulation for gas, or null for gravity alone.
         * @return Accepted timestep and next proposal from the integrator.
         */
        math::StepResult integrate_packed_state(std::span<double> state, Real dt,
                                                const math::Integrator& integrator, const sph::Solver* solver) const;

        /**
         * @brief Packs, advances, and commits one step with the selected physics.
         * @param dt Timestep to propose to the integrator.
         * @param integrator Algorithm that evaluates and combines the trial stages.
         * @param solver SPH formulation for a gas-containing system, or null for gravity alone.
         * @return The integrator's accepted and next proposed timestep.
         */
        math::StepResult step_batch(Real dt, const math::Integrator& integrator, const sph::Solver* solver);



};

/** @brief Configures initial bodies, gas, and solvers for a System. */
template <class Real>
class System<Real>::Builder
{
    public:
        Builder() = default;

        Builder(Real G, Real C)
        {
            gravity(G);
            speed_of_light(C);
        }

        Builder& gravity(Real value)
        {
            draft_.set_gravity(value);
            return *this;
        }

        Builder& speed_of_light(Real value)
        {
            draft_.set_speed_of_light(value);
            return *this;
        }

        Builder& add(const ParticleInitialConditions& particle)
        {
            draft_.add(particle);
            return *this;
        }

        Builder& add_gas(const GasInitialConditions& gas)
        {
            draft_.add_gas(gas);
            return *this;
        }

        Builder& add_debris(const ParticleInitialConditions& particle)
        {
            draft_.add_debris(particle);
            return *this;
        }

        Builder& gravity_solver(GravitySolver solver)
        {
            draft_.set_gravity_solver(solver);
            return *this;
        }

        Builder& gravity_softening(double length)
        {
            draft_.set_gravity_softening(length);
            return *this;
        }

        /** @brief Shares ownership of the solver used for gas steps and sampling. */
        Builder& sph_solver(std::shared_ptr<const sph::Solver> solver)
        {
            draft_.sph_solver_ = std::move(solver);
            return *this;
        }

        /** @brief Returns a configured system with independent particle state. */
        System build() const
        {
            if (!draft_.gas_.empty() && !draft_.sph_solver_)
            {
                throw std::logic_error("A system with gas requires an SPH solver");
            }
            return draft_;
        }

    private:
        System draft_;
};

template <class Real>
inline System<Real>::System()
    : System(static_cast<Real>(Physix::InitialConditions::G),
             static_cast<Real>(Physix::InitialConditions::C))
{}

template <class Real>
inline System<Real>::System(Real G, Real C)
    : G_(G), C_(C), t_{}, particles("System")
{}

    template <class Real>
inline math::StepResult System<Real>::step(Real dt, const math::Integrator& integrator)
{
    if (gas_.empty())
    {
        return step_batch(dt, integrator, nullptr);
    }
    if (!sph_solver_)
    {
        throw std::logic_error("Gas particles require an SPH solver.");
    }
    return step(dt, integrator, *sph_solver_);
}

template <class Real>
inline math::StepResult System<Real>::step(Real dt, const math::Integrator& integrator, const sph::Solver& solver)
{
    if (!gas_.empty() && !math::positive_finite(dt))
    {
        throw std::invalid_argument("An SPH timestep must be finite and positive.");
    }

    return step_batch(dt, integrator, &solver);
}

    template <class Real>
inline void System<Real>::set_gravity(Real gravity)
{
    if (!math::nonnegative_finite(gravity))
    {
        throw std::invalid_argument("Invalid gravity");
    }
    G_ = gravity;
}

template <class Real>
inline void System<Real>::set_speed_of_light(Real speed)
{
    if (!math::nonnegative_finite(speed))
    {
        throw std::invalid_argument("Speed of light must be finite and nonnegative.");
    }
    C_ = speed;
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
    if (!math::nonnegative_finite(opening_angle))
    {
        throw std::invalid_argument("Barnes–Hut opening angle must be finite and nonnegative.");
    }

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
inline ParticleId System<Real>::add_debris(const ParticleInitialConditions& particle)
{
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(particle.mass) || particle.mass <= 0.0 || !finite(particle.radius) || particle.radius <= 0.0 ||
        !std::ranges::all_of(particle.position, finite) || !std::ranges::all_of(particle.velocity, finite))
    {
        throw std::invalid_argument("Debris requires finite coordinates and positive mass and radius.");
    }

    debris_slots_.push_back(size());
    try
    {
        return add(particle);
    }
    catch (...)
    {
        debris_slots_.pop_back();
        throw;
    }
}


template <class Real>
inline bool System<Real>::erase(ParticleId id)
{
    const auto slot = particles.erase(id);
    if (!slot)
    {
        return false;
    }

    std::erase_if(gas_, [&](const GasState& gas) { return gas.particle_slot == *slot; });
    for (auto& gas : gas_)
    {
        if (gas.particle_slot > *slot)
        {
            --gas.particle_slot;
        }
    }
    std::erase(debris_slots_, *slot);
    for (auto& debris_slot : debris_slots_)
    {
        if (debris_slot > *slot)
        {
            --debris_slot;
        }
    }
    return true;
}

template <class Real>
inline ParticleId System<Real>::add_gas(const GasInitialConditions& gas)
{
    const auto& [particle, internal_energy, material] = gas;
    if (!math::positive_finite(particle.mass) ||
        !math::nonnegative_finite(internal_energy))
    {
        throw std::invalid_argument("Gas requires finite positive mass and finite nonnegative internal energy.");
    }

    // ParticleBatch appends the body at its current size. The gas vector has its own order.
    gas_.push_back({size(), material, internal_energy});
    try
    {
        return add(particle);
    }
    catch (...)
    {
        gas_.pop_back();
        throw;
    }
}

template <class Real>
inline void System<Real>::set_particle_state(ParticleId id, const std::array<double, 3>& position,
                                             const std::array<double, 3>& velocity, double mass, double radius)
{
    const auto finite = [](double value) { return std::isfinite(value); };
    if (!finite(mass) || mass < 0.0 || !finite(radius) || radius < 0.0 ||
        !std::ranges::all_of(position, finite) || !std::ranges::all_of(velocity, finite))
    {
        throw std::invalid_argument("Particle state needs finite coordinates and nonnegative mass and radius.");
    }
    if (mass == 0.0 && is_gas(id))
    {
        throw std::invalid_argument("Gas requires positive mass.");
    }
    if ((mass == 0.0 || radius == 0.0) && is_debris(id))
    {
        throw std::invalid_argument("Debris requires positive mass and radius.");
    }
    particles.setState(id, position, velocity, mass, radius);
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

template <class Real>
inline void System<Real>::plot(const Physix::Plot::Options& options) const
{
    snapshotPositions().plot(options);
}

template <class Real>
double System<Real>::total_energy() const
{
    double energy = math::compute_total_energy(particles, G_, gravity_softening_);
    const auto masses = particles.masses();
    // Stored gas energy is per unit mass. Multiply by the mass of its mechanical body.
    for (const auto& gas : gas_)
    {
        energy += masses[gas.particle_slot] * gas.internal_energy;
    }
    return energy;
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
inline System<Real> System<Real>::build_preset(Preset preset)
{
    namespace demo = Physix::Demo;
    namespace initial = Physix::InitialConditions;
    if constexpr (std::is_same_v<Real, double>)
    {
        return demo::build_preset(preset);
    }
    else
    {
        return build(demo::solar_bodies(preset), static_cast<Real>(initial::G), static_cast<Real>(initial::C));
    }
}

template <class Real>
inline std::vector<double> System<Real>::pack_state() const
{
    const auto count = size();
    const auto xyz_size = 3 * count;
    const auto energy_offset = 2 * xyz_size;
    std::vector<double> state(energy_offset + gas_.size());
    const auto [x, y, z] = std::array {particles.x(), particles.y(), particles.z()};
    const auto [vx, vy, vz] = std::array {particles.vx(), particles.vy(), particles.vz()};

    // Each body has one XYZ triple in the position block and one in the velocity block.
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto position = 3 * i;
        const auto velocity = xyz_size + position;
        state[position] = x[i];
        state[position + 1] = y[i];
        state[position + 2] = z[i];
        state[velocity] = vx[i];
        state[velocity + 1] = vy[i];
        state[velocity + 2] = vz[i];
    }

    // Energy index i refers to gas record i. Its body can be at a different particle slot.
    for (std::size_t i = 0; i < gas_.size(); ++i)
    {
        state[energy_offset + i] = gas_[i].internal_energy;
    }

    return state;
}

template <class Real>
inline std::vector<BodySample> System<Real>::sample_bodies() const
{
    const auto xs = particles.x();
    const auto ys = particles.y();
    const auto zs = particles.z();
    const auto radii = particles.radii();
    std::vector<BodySample> bodies;
    bodies.reserve(size() - gas_.size());

    // Gas entries are appended in increasing particle-slot order.
    auto gas = gas_.begin();
    for (std::size_t slot = 0; slot < size(); ++slot)
    {
        if (gas != gas_.end() && gas->particle_slot == slot)
        {
            ++gas;
            continue;
        }
        bodies.push_back({{xs[slot], ys[slot], zs[slot]}, radii[slot]});
    }
    return bodies;
}

template <class Real>
inline sph::GasSnapshot System<Real>::sample_gas() const
{
    if (gas_.empty())
    {
        return {.time = static_cast<double>(t_), .particles = {}};
    }
    if (!sph_solver_)
    {
        throw std::logic_error("Sampling gas requires an SPH solver.");
    }
    return sample_gas(*sph_solver_);
}

template <class Real>
inline sph::GasSnapshot System<Real>::sample_gas(const sph::Solver& solver) const
{
    if (gas_.empty())
    {
        return {.time = static_cast<double>(t_), .particles = {}};
    }

    // Use the committed vector so the diagnostic describes the current clock time.
    const auto state = pack_state();
    std::vector<sph::SphParticle> gas_particles(gas_.size());
    gather_sph_particles(state, gas_particles);
    return sph::sample_gas(solver, gas_particles, static_cast<double>(t_));
}

template <class Real>
inline void System<Real>::gather_sph_particles(std::span<const double> state,
                                               std::span<sph::SphParticle> gas_particles) const
{
    const auto xyz_size = 3 * size();
    const auto energy_offset = 2 * xyz_size;
    const auto masses = particles.masses();

    // The body slot selects XYZ. The index in gas order selects the energy entry.
    for (std::size_t i = 0; i < gas_.size(); ++i)
    {
        const auto& gas = gas_[i];
        const auto position = 3 * gas.particle_slot;
        const auto velocity = xyz_size + position;
        gas_particles[i] = {
            .position = {state[position], state[position + 1], state[position + 2]},
            .velocity = {state[velocity], state[velocity + 1], state[velocity + 2]},
            .mass = masses[gas.particle_slot],
            .internal_energy = state[energy_offset + i],
            .material = gas.material
        };
    }
}

template <class Real>
inline double System<Real>::evaluate_sph_derivatives(const sph::Solver& solver,
                                                     std::span<const double> current_state,
                                                     std::span<double> derivatives,
                                                     std::span<sph::SphParticle> trial_gas) const
{
    // Gather the gas for this trial state, using the same layout as the sampler.
    gather_sph_particles(current_state, trial_gas);

    // Reconstruct density and pressure, then evaluate the hydro rates at those trial values.
    const auto hydro = solver.evaluate(trial_gas);
    if (hydro.particles.size() != gas_.size())
    {
        throw std::logic_error("SPH solver must return one result per gas particle.");
    }

    // Add pressure and viscosity to dv/dt, then write du/dt into the gas energy block.
    const auto xyz_size = 3 * size();
    const auto energy_offset = 2 * xyz_size;
    for (std::size_t i = 0; i < gas_.size(); ++i)
    {
        const auto acceleration = xyz_size + 3 * gas_[i].particle_slot;
        const auto& [ax, ay, az] = hydro.particles[i].acceleration;
        derivatives[acceleration] += ax;
        derivatives[acceleration + 1] += ay;
        derivatives[acceleration + 2] += az;
        derivatives[energy_offset + i] = hydro.particles[i].energy_rate;
    }
    return hydro.suggested_dt;
}

template <class Real>
inline bool System<Real>::valid_gas_state(std::span<const double> state, std::size_t mechanical_size)
{
    return std::ranges::all_of(state, [](double value) { return std::isfinite(value); }) &&
           std::ranges::none_of(state.subspan(mechanical_size), [](double energy) { return energy < 0.0; });
}

template <class Real>
inline math::StepResult System<Real>::integrate_packed_state(std::span<double> state, Real dt,
                                                             const math::Integrator& integrator,
                                                             const sph::Solver* solver) const
{
    const auto xyz_size = 3 * size();
    const auto mechanical_size = 2 * xyz_size;

    // The existing gravity evaluator fills dx/dt and gravitational dv/dt for the mechanical state.
    const auto evaluate_gravity = [this, mechanical_size](
        std::span<const double> current_state, std::span<double> derivatives)
    {
        math::evaluate_gravity_derivatives(gravity_solver_, current_state.first(mechanical_size),
                                          particles.masses(), G_, derivatives.first(mechanical_size),
                                          barnes_hut_opening_angle_, gravity_softening_);
    };
    if (gas_.empty())
    {
        return integrator.step(state, evaluate_gravity, dt);
    }

    std::vector<sph::SphParticle> trial_gas(gas_.size());
    double hydro_limit = std::numeric_limits<double>::infinity();
    const math::Integrator::SplitDerivatives evaluate
    {
        .gravity_kick = [&](std::span<const double> trial, std::span<double> derivatives)
        {
            evaluate_gravity(trial, derivatives);
            // The gravity kick changes velocity only. Clear the position and energy rates.
            std::ranges::fill(derivatives.first(xyz_size), 0.0);
            std::ranges::fill(derivatives.subspan(mechanical_size), 0.0);
        },
        .drift_and_hydro = [&](std::span<const double> trial, std::span<double> derivatives)
        {
            // Drift every body with its trial velocity. Only gas receives acceleration and heating here.
            std::ranges::copy(trial.subspan(xyz_size, xyz_size), derivatives.begin());
            std::ranges::fill(derivatives.subspan(xyz_size), 0.0);
            // Keep the limit from this evaluation so adaptive RK can check it without running SPH again.
            hydro_limit = evaluate_sph_derivatives(*solver, trial, derivatives, trial_gas);
        },
        .state_is_valid = [mechanical_size](std::span<const double> trial)
        {
            return valid_gas_state(trial, mechanical_size);
        },
        .timestep_limit = [&hydro_limit] { return hydro_limit; }
    };

    // Split methods call each operator on its own. General methods sum them at each trial stage.
    return integrator.step_split(state, evaluate, dt);
}

template <class Real>
inline std::vector<Physix::Debris::ContactParticle> System<Real>::resolve_debris(std::span<double> state) const
{
    namespace debris = Physix::Debris;
    const auto count = size();
    const auto xyz_size = 3 * count;
    const auto x = particles.x(), y = particles.y(), z = particles.z();
    const auto masses = particles.masses(), radii = particles.radii();
    std::vector<debris::ContactParticle> contacts;
    contacts.reserve(count);
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto pos = 3 * i;
        const auto vel = xyz_size + pos;
        contacts.push_back({{x[i], y[i], z[i]}, {state[pos], state[pos + 1], state[pos + 2]},
                            {state[vel], state[vel + 1], state[vel + 2]}, masses[i], radii[i]});
    }
    for (const auto slot : debris_slots_)
    {
        contacts[slot].kind = debris::Kind::Debris;
    }
    for (const auto& gas : gas_)
    {
        contacts[gas.particle_slot].kind = debris::Kind::Gas;
    }
    debris::resolve_contacts(contacts);

    const auto finite = [](double value) { return std::isfinite(value); };
    for (std::size_t i = 0; i < count; ++i)
    {
        const auto& contact = contacts[i];
        if (!finite(contact.mass) || !finite(contact.radius) || !std::ranges::all_of(contact.position, finite) ||
            !std::ranges::all_of(contact.velocity, finite))
        {
            throw std::domain_error("Resolved debris state must be finite.");
        }
        std::ranges::copy(contact.position, state.subspan(3 * i).begin());
        std::ranges::copy(contact.velocity, state.subspan(xyz_size + 3 * i).begin());
    }
    return contacts;
}

template <class Real>
inline math::StepResult System<Real>::step_batch(Real dt, const math::Integrator& integrator, const sph::Solver* solver)
{
    namespace debris = Physix::Debris;
    const auto xyz_size = 3 * size();
    const auto mechanical_size = 2 * xyz_size;
    auto state = pack_state();
    const auto result = integrate_packed_state(state, dt, integrator, solver);
    const std::span<const double> updated(state);
    const auto updated_energy = updated.subspan(mechanical_size);
    const Real next_time = new_time(t_, result.dt_used);
    if (next_time == t_ || !std::isfinite(next_time) ||
        ((!gas_.empty() || !debris_slots_.empty()) && next_time < t_))
    {
        throw std::invalid_argument("new_time invalid");
    }

    if (!gas_.empty() && !valid_gas_state(updated, mechanical_size))
    {
        throw std::domain_error("Accepted SPH state must be finite with nonnegative internal energy.");
    }
    if (gas_.empty() && !std::ranges::all_of(updated, [](double value) { return std::isfinite(value); }))
    {
        throw std::domain_error("Accepted particle state must be finite.");
    }

    std::vector<debris::ContactParticle> contacts;
    std::vector<ParticleId> ids;
    if (!debris_slots_.empty())
    {
        contacts = resolve_debris(state);
        ids = particles.ids();
    }

    // Validate the integrated and resolved state before committing to the batch.
    particles.setState(updated.first(xyz_size), updated.subspan(xyz_size, xyz_size));
    for (std::size_t i = 0; i < gas_.size(); ++i)
    {
        gas_[i].internal_energy = updated_energy[i];
    }

    const auto masses = particles.masses(), radii = particles.radii();
    for (std::size_t i = 0; i < contacts.size(); ++i)
    {
        const auto& contact = contacts[i];
        if (contact.kind == debris::Kind::Solid && (contact.mass != masses[i] || contact.radius != radii[i]))
        {
            particles.setState(ids[i], contact.position, contact.velocity, contact.mass, contact.radius);
        }
    }
    for (std::size_t i = 0; i < contacts.size(); ++i)
    {
        if (contacts[i].kind == debris::Kind::Debris && contacts[i].mass == 0.0)
        {
            erase(ids[i]);
        }
    }

    t_ = next_time;

    return result;

}
