/*
 * Initialize a system with varying precision though the class template Real
 * 
 */
#pragma once
#include <algorithm>
#include <span>
#include <stdexcept>
#include <vector>
#include "problem.h"
#include "integrators/euler.h"
#include "physics/nbody.h"
#include "physics/contact.h"
#include <cstddef>

template <class Real>
class System
{
    public:
        using real_type = Real; // precision type to be used in the simulation

        System(std::size_t N, Real G, Real C)
            :
                N_(N),
                G_(G),
                C_(C),
                t_(static_cast<Real>(0)),
                state_(6*N),
                derivatives_(6*N),
                mass_(N),
                radius_(N)
    {}

        explicit System(const Problem<Real>& problem)
            : System(problem.bodies.size(), problem.G, Real{})
        {
            t_ = problem.t0;
            for (std::size_t i = 0; i < N_; ++i)
            {
                const auto& body = problem.bodies[i];
                std::copy_n(body.position.data().begin(), 3, state_.begin() + 3*i);
                std::copy_n(body.velocity.data().begin(), 3, state_.begin() + 3*(N_ + i));
                mass_[i] = body.mass;
            }
        }

        void set_state(const std::vector<Real>& pos,
                const std::vector<Real>& vel,
                const std::vector<Real>& m,
                const std::vector<Real>& r)
        {
            if (pos.size() != 3*N_ || vel.size() != 3*N_ || m.size() != N_ || r.size() != N_)
                throw std::invalid_argument("Invalid system state sizes.");

            std::copy(pos.begin(), pos.end(), state_.begin());
            std::copy(vel.begin(), vel.end(), state_.begin() + 3*N_);
            mass_ = m;
            radius_ = r;
        }

        void step(Real dt)
        {
            sim::ode_n_body_first_order<Real>(state_, N_, G_, mass_, derivatives_);
            step_euler<Real>(state_, derivatives_, dt);
            t_ += dt;
        }

        /** Assign physical contact radii without changing numerical state. */
        void set_radii(std::span<const Real> radii) {
            if (radii.size() != N_) throw std::invalid_argument("Invalid radius count.");
            for (auto radius : radii)
                if (!std::isfinite(radius) || radius < 0)
                    throw std::invalid_argument("Radius must be finite and nonnegative.");
            radius_.assign(radii.begin(), radii.end());
        }

        /** Conservative close-encounter limit for softened gravity. */
        Real suggested_dt(Real maximum, Real softening) const {
            Real interval = maximum;
            for (std::size_t i=0; i<N_; ++i) for (std::size_t j=i+1; j<N_; ++j) {
                Real distance2 = softening*softening, speed2 = 0;
                for (int axis=0; axis<3; ++axis) {
                    const Real d = state_[3*i+axis]-state_[3*j+axis];
                    const Real v = state_[3*(N_+i)+axis]-state_[3*(N_+j)+axis];
                    distance2 += d*d;
                    speed2 += v*v;
                }
                const Real length = std::sqrt(distance2);
                if (speed2 > 0 && length > 0)
                    interval = std::min(interval, Real(0.1)*length/std::sqrt(speed2));
                const Real strength = G_*(mass_[i]+mass_[j]);
                if (strength > 0 && length > 0)
                    interval = std::min(interval, Real(0.1)*std::sqrt(length*distance2/strength));
            }
            return interval;
        }

        /** Kick-drift-kick leapfrog with softened gravity and swept contacts. */
        void step_leapfrog(Real dt, Real softening) {
            auto pos = std::span<Real>(state_).first(3*N_);
            auto vel = std::span<Real>(state_).subspan(3*N_);
            const std::vector<Real> previous(pos.begin(), pos.end());
            sim::resolve_contacts<Real>(previous, pos, vel, mass_, radius_);
            sim::ode_n_body_first_order<Real>(state_, N_, G_, mass_, derivatives_, softening);
            for (std::size_t k=0; k<3*N_; ++k) {
                vel[k] += dt*Real(0.5)*derivatives_[3*N_+k];
                pos[k] += dt*vel[k];
            }
            sim::resolve_contacts<Real>(previous, pos, vel, mass_, radius_);
            sim::ode_n_body_first_order<Real>(state_, N_, G_, mass_, derivatives_, softening);
            for (std::size_t k=0; k<3*N_; ++k)
                vel[k] += dt*Real(0.5)*derivatives_[3*N_+k];
            const std::vector<Real> current(pos.begin(), pos.end());
            sim::resolve_contacts<Real>(current, pos, vel, mass_, radius_);
            t_ += dt;
        }

        void set_gravity(Real gravity) {
            if (!std::isfinite(gravity) || gravity < 0) throw std::invalid_argument("Invalid gravity");
            G_ = gravity;
        }

        Real time() const
        {
            return t_;
        }

        std::size_t size() const 
        {
            return N_;
        }

        std::span<const Real> positions() const
        {
            return std::span<const Real>(state_).first(3*N_);
        }

        std::span<const Real> velocities() const
        {
            return std::span<const Real>(state_).subspan(3*N_);
        }

    private:
        std::size_t N_;
        Real G_; // gravity constant
        Real C_; // light speed constant
        Real t_; // system time

        std::vector<Real> state_;
        std::vector<Real> derivatives_;
        std::vector<Real> mass_;
        std::vector<Real> radius_;

};
