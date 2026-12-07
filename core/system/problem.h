/**
 * @file
 * @brief Initial conditions and run settings for an N-body problem.
 */
#pragma once

#include <span>
#include <vector>

#include "bodies/vector3.h"

/**
 * @brief Position, velocity, and mass used to initialize one body.
 * @tparam Real Scalar type used for the body's state.
 */
template <class Real>
struct BodyInitialState
{
    Vector<Real> position;
    Vector<Real> velocity;
    Real mass;
};

/**
 * @brief Owns the bodies and parameters for an N-body run.
 * @tparam Real Scalar type used for the bodies and run settings.
 */
template <class Real>
struct Problem
{
    std::vector<BodyInitialState<Real>> bodies;
    Real G;  ///< Gravitational constant in the run's unit system.
    Real t0; ///< Initial time.
    Real tf; ///< Final time.
    Real dt; ///< Requested time step.
};

/**
 * @brief Copies the initial body states into a new problem.
 * @tparam Real Scalar type used for the bodies and run settings.
 * @param bodies Initial body states, borrowed for the duration of the call.
 * @param G Gravitational constant.
 * @param t0 Initial time.
 * @param tf Final time.
 * @param dt Requested time step.
 * @return A problem that owns an independent copy of the bodies.
 */
template <class Real>
Problem<Real> make_n_body_problem(
        std::span<const BodyInitialState<Real>> bodies,
        Real G, Real t0, Real tf, Real dt)
{
    return {
        std::vector<BodyInitialState<Real>>(bodies.begin(), bodies.end()),
        G,
        t0,
        tf,
        dt
    };
}
