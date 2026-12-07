#pragma once

/**
 * @file
 * @brief Projectile calculations under constant Earth gravity.
 */

#include <vector>

namespace Physix::Projectile {
    /**
     * @brief Converts degrees to radians.
     * @param theta Angle in degrees.
     * @return The equivalent angle in radians.
     */
    double degreesToRadians(double theta);

    /**
     * @brief Solves a quadratic equation for real roots.
     * @param a Coefficient of the squared term.
     * @param b Coefficient of the linear term.
     * @param c Constant term.
     * @return The real roots, with a repeated root listed once. If two roots exist,
     *         the +sqrt root comes first. The result is empty if a is zero or no real roots exist.
     */
    std::vector<double> solveQuadratic(double a, double b, double c);

    /**
     * @brief Finds the later time at which a projectile reaches a target height.
     * @param verticalComponent Initial vertical velocity in meters per second.
     * @param yInitial Launch height in meters.
     * @param yFinal Target height in meters.
     * @return The largest nonnegative solution in seconds, or -1 if there is none.
     */
    double timeOfFlight(double verticalComponent, double yInitial, double yFinal);

    /**
     * @brief Converts a magnitude and angle to Cartesian components.
     * @param magnitude Length of the vector.
     * @param theta Angle in degrees measured from the positive horizontal axis.
     * @return The horizontal and vertical components, in that order.
     */
    std::vector<double> vectorComponents(double magnitude, double theta);

    /**
     * @brief Computes horizontal displacement at constant horizontal velocity.
     * @param horizontalComponent Horizontal velocity in meters per second.
     * @param timeOfFlight Elapsed time in seconds.
     * @return Signed horizontal displacement in meters.
     */
    double horizontalDisplacement(double horizontalComponent, double timeOfFlight);

    /**
     * @brief Computes the velocity after the supplied flight time.
     * @param initialVx Initial horizontal velocity in meters per second.
     * @param initialVy Initial vertical velocity in meters per second.
     * @param timeOfFlight Elapsed time in seconds.
     * @return The horizontal and vertical velocity components in meters per second.
     */
    std::vector<double> landingVelocity(double initialVx, double initialVy, double timeOfFlight);

    /**
     * @brief Computes the height at the trajectory's vertical turning point.
     * @param initialVy Initial vertical velocity in meters per second.
     * @param launchGeight Launch height in meters.
     * @return Turning-point height in meters, relative to the same datum as launch height.
     */
    double maximumHeight(double initialVy, double launchGeight);

    /**
     * @brief Computes speed from horizontal and vertical velocity.
     * @param vx Horizontal velocity.
     * @param vy Vertical velocity.
     * @return Euclidean magnitude in the same units as vx and vy.
     */
    double velocityMagnitude(double vx, double vy);
}
