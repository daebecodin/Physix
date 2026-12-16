#include "orbital.h"
#include "constants/gravity_constants.h"
#include "gravity_detail.h"
#include "numerical.h"
#include "particle.h"

#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <stdexcept>

namespace math
{
    namespace gravity_constants = Physix::GravitationalForces;

    double delta(double d2, double d1)
    {
        return d2 - d1;
    }

    double distanceMagnitude(double dx, double dy, double dz)
    {
        return std::sqrt(squaredMagnitude(dx, dy, dz));
    }

    double accelerationMagnitude(double attractorMass, double distance)
    {
        return inverseSquareAcceleration(
            gravity_constants::UNIVERSAL_GRAVITY * attractorMass, distance * distance);
    }

    double circularOrbitSpeed(double attractorMass, double distance)
    {
        return std::sqrt(gravity_constants::UNIVERSAL_GRAVITY * attractorMass / distance);
    }

    orbit::OrbitalElements compute_orbital_elements(const ParticleBatch& batch, double G,
                                                    orbit::OrbitPair pair)
    {
        const auto masses = batch.masses();
        const auto [i, j] = pair; // orbit pairs

        if (i == j || i >= masses.size() || j >= masses.size())
        {
            throw std::invalid_argument("Select two distinct body slots for the orbit.");
        }

        const double mu = G * (masses[i] + masses[j]);
        const std::array position{  batch.x()[j] - batch.x()[i], 
                                    batch.y()[j] - batch.y()[i],
                                    batch.z()[j] - batch.z()[i]};
        const std::array velocity{  batch.vx()[j] - batch.vx()[i],
                                    batch.vy()[j] - batch.vy()[i],
                                    batch.vz()[j] - batch.vz()[i]};

        const auto& [x, y , z] = position;
        const double radius = std::hypot(x, y, z);

        if (radius == 0.0 || !std::isfinite(radius) || mu <= 0.0 || !std::isfinite(mu))
        {
            throw std::invalid_argument("Orbital elements require finite separation and positive gravity.");
        }

        // The eccentricity vector uses the instantaneous relative state.
        auto eccentricity_vector = cross_product(velocity, cross_product(position, velocity));
        for (std::size_t axis = 0; axis < eccentricity_vector.size(); ++axis)
        {
            eccentricity_vector[axis] = eccentricity_vector[axis] / mu - position[axis] / radius;
        }

        const auto& [ex, ey, ez] = eccentricity_vector;
        orbit::OrbitalElements elements
        { 
            std::hypot(ex, ey, ez), std::nullopt

        };

        const auto& [vx, vy, vz] = velocity;
        const double energy = 0.5 * squaredMagnitude(vx, vy, vz) - mu / radius;

        if (!std::isfinite(elements.eccentricity) || !std::isfinite(energy))
        {
            throw std::invalid_argument("Orbital elements require a finite state.");
        }

        if (energy < 0.0 && elements.eccentricity < 1.0)
        {
            const double semi_major_axis = -0.5 * mu / energy;
            const double period = 2.0 * std::numbers::pi * semi_major_axis *
                                  std::sqrt(semi_major_axis / mu);

            if (math::positive_finite(period))
            {
                elements.period = period;
            }
        }

        return elements;
    }
}
