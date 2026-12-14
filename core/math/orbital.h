#pragma once

/**
 * @file
 * @brief Public point-mass gravity and orbital calculations.
 */

#include "../../include/physix/bodies/body.h"
#include "../orbit/types.h"
#include "vector3.h"
#include <vector>
#include <cstddef>

class ParticleBatch;

namespace math
{
    /**
     * @brief Computes the gravitational acceleration of one body due to another.
     * @param attrcter Body exerting gravity.
     * @param attractod Body whose acceleration is computed.
     * @return The acceleration vector of the affected body in meters per second squared.
     * @throws std::invalid_argument If the bodies have zero separation.
     */
    Vec3 gravitationlAcceleration(const Body& attrcter, const Body& attractod);

    /**
     * @brief Applies an acceleration magnitude along a displacement direction.
     * @param accelerationMagnitude Magnitude to apply.
     * @param dx Displacement along x.
     * @param dy Displacement along y.
     * @param dz Displacement along z.
     * @return The acceleration components in xyz order.
     * @throws std::invalid_argument If the displacement has zero length.
     */
    Vec3 vectorComponents(double accelerationMagnitude, double dx, double dy, double dz);

    /**
     * @brief Computes the length of a three-dimensional displacement.
     * @param dx Displacement along x.
     * @param dy Displacement along y.
     * @param dz Displacement along z.
     * @return Euclidean distance in the same units as the components.
     */
    double distanceMagnitude(double dx, double dy, double dz);

    /**
     * @brief Computes the inverse-square acceleration from a point mass.
     * @param atractorMass Mass of the attracting body in kilograms.
     * @param distance Positive separation in meters.
     * @return Acceleration magnitude in meters per second squared.
     */
    double accelerationMagnitude(double atractorMass, double distance);

    /**
     * @brief Computes circular orbital speed around a central mass.
     * @param attracterMass Central mass in kilograms.
     * @param distance Positive orbital radius in meters.
     * @return Orbital speed in meters per second.
     */
    double circularOrbitSpeed(double attracterMass, double distance);

    /**
     * @brief Computes a signed coordinate difference.
     * @param d2 Final coordinate.
     * @param d1 Initial coordinate.
     * @return Final coordinate minus initial coordinate.
     */
    double delta(double d2, double d1);

    /**
     * @brief Computes the net gravitational acceleration for each body.
     * @param bodies Bodies whose masses and positions define the system in SI units.
     * @return One acceleration vector per body, in input order.
     * @throws std::invalid_argument If two distinct bodies have zero separation.
     */
    std::vector<Vec3> systemAccelerations(const std::vector<Body>& bodies);

    /**
     * @brief Measures a body's distance from the Sun.
     * @param bodies Collection with the Sun at index zero.
     * @param bodyIndex Index of the body to measure.
     * @return Distance in the same units as the positions.
     * @pre bodies is nonempty and bodyIndex refers to an entry in bodies.
     */
    double distanceFromSun(const std::vector<Body>& bodies, std::size_t bodyIndex);

    /** @brief Estimates eccentricity and period for the selected pair. */
    orbit::OrbitalElements compute_orbital_elements(const ParticleBatch& batch, double G,
                                                    orbit::OrbitPair pair);
}
