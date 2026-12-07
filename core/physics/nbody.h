#pragma once
/**
 * @file
 * @brief Derivative function for a packed N-body state.
 */
#include <span>

namespace sim 
{

    /**
     * @brief Evaluates the first-order N-body derivatives.
     * @tparam Real Scalar type used for the state and derivatives.
     * @param state All xyz position triples followed by all xyz velocity triples.
     * @param N Number of bodies in the state.
     * @param G Gravitational constant in the caller's unit system.
     * @param masses One mass per body. Zero-mass bodies exert no force.
     * @param[out] dxdt Buffer for the velocity triples followed by acceleration triples.
     * @param softening Nonnegative length added in quadrature to body separations.
     * @throws std::invalid_argument If buffer lengths or softening are invalid,
     *         or if an unsoftened nonzero-mass source overlaps another body.
     */
    template <class Real>
        void ode_n_body_first_order(
                std::span<const Real> state,
                std::size_t N,
                Real G,
                std::span<const Real> masses,
                std::span<Real> dxdt,
                Real softening = Real{}
                );

};
