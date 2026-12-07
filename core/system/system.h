/*
 * Initialize a system with varying precision though the class template Real
 * 
 */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <span>
#include <stdexcept>
#include <vector>
#include "problem.h"
#include "integrators/euler.h"
#include "physics/nbody.h"
#include <particle.h>

template <class Real>
class System
{
    public:
        using real_type = Real; // precision type to be used in the simulation

        System(std::size_t N, Real G, Real C);
        explicit System(const Problem<Real>& problem);

        void set_state(const std::vector<Real>& pos,
                       const std::vector<Real>& vel,
                       const std::vector<Real>& m,
                       const std::vector<Real>& r);
        void step(Real dt);
        void set_gravity(Real gravity);

        Real time() const;
        std::size_t size() const;
        std::span<const Real> positions() const;
        std::span<const Real> velocities() const;

        ParticleId add(const ParticleInitialConditions& p);

    private:
        std::size_t N_;
        Real G_; // gravity constant
        Real C_; // light speed constant
        Real t_; // system time

        std::vector<Real> state_;
        std::vector<Real> derivatives_;
        std::vector<Real> mass_;
        std::vector<Real> radius_;

        ParticleBatch particles;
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
inline System<Real>::System(const Problem<Real>& problem)
    : System(problem.bodies.size(), problem.G, Real{})
{
    t_ = problem.t0;
    for (std::size_t i = 0; i < N_; ++i)
    {
        const auto& body = problem.bodies[i];
        std::copy_n(body.position.data().begin(), 3, state_.begin() + 3 * i);
        std::copy_n(body.velocity.data().begin(), 3, state_.begin() + 3 * (N_ + i));
        mass_[i] = body.mass;
    }
}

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
inline void System<Real>::step(Real dt)
{
    sim::ode_n_body_first_order<Real>(state_, N_, G_, mass_, derivatives_);
    step_euler<Real>(state_, derivatives_, dt);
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
