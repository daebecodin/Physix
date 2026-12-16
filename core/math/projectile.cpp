#include "projectile.h"
#include "constants/gravity_constants.h"
#include "numerical.h"

#include <cmath>
#include <iostream>
#include <numbers>

namespace math
{
    namespace gravity_constants = Physix::GravitationalForces;

    double degreesToRadians(double theta)
    {
        return theta * (std::numbers::pi / 180);
    }

    std::vector<double> solveQuadratic(double a, double b, double c)
    {
        if (a == 0)
        {
            std::cout << "a cannot be 0\n";
            return {};
        }

        const double discriminant = b * b - 4 * a * c;
        if (discriminant > 0)
        {
            const double root = std::sqrt(discriminant);
            return {(-b + root) / (2 * a), (-b - root) / (2 * a)};
        }
        if (discriminant == 0)
        {
            return {-b / (2 * a)};
        }

        return {};
    }

    double timeOfFlight(double verticalComponent, double yInitial, double yFinal)
    {
        double time = -1.0;
        const auto roots = solveQuadratic(-gravity_constants::EARTH_GRAVITY / 2, verticalComponent,
                                          -(yFinal - yInitial));
        for (double root : roots)
        {
            if (root >= 0 && root > time)
            {
                time = root;
            }
        }
        return time;
    }

    std::vector<double> vectorComponents(double magnitude, double theta)
    {
        const double angle = degreesToRadians(theta);
        return {magnitude * std::cos(angle), magnitude * std::sin(angle)};
    }

    double horizontalDisplacement(double horizontalComponent, double timeOfFlight)
    {
        return horizontalComponent * timeOfFlight;
    }

    std::vector<double> landingVelocity(double initialVx, double initialVy, double timeOfFlight)
    {
        return {initialVx, initialVy - gravity_constants::EARTH_GRAVITY * timeOfFlight};
    }

    double velocityMagnitude(double vx, double vy)
    {
        return std::sqrt(squaredMagnitude(vx, vy));
    }

    double maximumHeight(double initialVy, double launchHeight)
    {
        return launchHeight + initialVy * initialVy / (2 * gravity_constants::EARTH_GRAVITY);
    }
}
