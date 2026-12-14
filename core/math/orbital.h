#pragma once

/**
 * @file
 * @brief Public point-mass gravity and orbital calculations.
 */

#include "../orbit/types.h"

class ParticleBatch;

namespace math
{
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

    /** @brief Estimates eccentricity and period for the selected pair. */
    orbit::OrbitalElements compute_orbital_elements(const ParticleBatch& batch, double G,
                                                    orbit::OrbitPair pair);
}
