#include "orbital.h"
#include "constants.h"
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
            Physix::GravitationalForces::UNIVERSAL_GRAVITY * attractorMass, distance * distance);
    }

    double circularOrbitSpeed(double attractorMass, double distance)
    {
        return std::sqrt(Physix::GravitationalForces::UNIVERSAL_GRAVITY * attractorMass / distance);
    }

    Vec3 vectorComponents(double accelerationMagnitude, double dx, double dy, double dz)
    {
        const double distance = distanceMagnitude(dx, dy, dz);
        if (distance == 0)
            throw std::invalid_argument("Bodies must have non-zero separations");
        return scaledDirection(accelerationMagnitude, dx, dy, dz, distance);
    }

    Vec3 gravitationlAcceleration(const Body& attractor, const Body& attracted)
    {
        return pointMassAcceleration(
            attracted.position.data(), attractor.position.data(),
            Physix::GravitationalForces::UNIVERSAL_GRAVITY * attractor.mass, 0.0);
    }

    double distanceFromSun(const std::vector<Body>& bodies, std::size_t bodyIndex)
    {
        const auto& position = bodies[bodyIndex].position;
        const auto& sun = bodies[0].position;
        return distanceMagnitude(position.getX() - sun.getX(),
                                 position.getY() - sun.getY(),
                                 position.getZ() - sun.getZ());
    }

    std::vector<Vec3> systemAccelerations(const std::vector<Body>& bodies)
    {
        std::vector<Vec3> accelerations(bodies.size());
        computeAccelerations(bodies.size(), Physix::GravitationalForces::UNIVERSAL_GRAVITY, 0.0,
            MasslessSources::Include,
            [&](std::size_t i) { return bodies[i].position.data(); },
            [&](std::size_t i) { return bodies[i].mass; },
            [&](std::size_t i, const std::array<double, 3>& value) { accelerations[i] = value; });
        return accelerations;
    }

    orbit::OrbitalElements compute_orbital_elements(const ParticleBatch& batch, double G,
                                                    orbit::OrbitPair pair)
    {
        const auto masses = batch.masses();
        const auto i = pair.primary;
        const auto j = pair.secondary;
        if (i == j || i >= masses.size() || j >= masses.size())
            throw std::invalid_argument("Select two distinct body slots for the orbit.");

        const double mu = G * (masses[i] + masses[j]);
        const std::array position{batch.x()[j] - batch.x()[i], batch.y()[j] - batch.y()[i],
                                  batch.z()[j] - batch.z()[i]};
        const std::array velocity{batch.vx()[j] - batch.vx()[i], batch.vy()[j] - batch.vy()[i],
                                  batch.vz()[j] - batch.vz()[i]};
        const double radius = std::hypot(position[0], position[1], position[2]);
        if (radius == 0.0 || !std::isfinite(radius) || mu <= 0.0 || !std::isfinite(mu))
            throw std::invalid_argument("Orbital elements require finite separation and positive gravity.");

        // The eccentricity vector uses the instantaneous relative state.
        auto eccentricity_vector = cross_product(
            velocity, cross_product(position, velocity));
        for (std::size_t axis = 0; axis < eccentricity_vector.size(); ++axis)
            eccentricity_vector[axis] = eccentricity_vector[axis] / mu - position[axis] / radius;

        orbit::OrbitalElements elements{
            std::hypot(eccentricity_vector[0], eccentricity_vector[1], eccentricity_vector[2]),
            std::nullopt};
        const double energy = 0.5 * squaredMagnitude(velocity[0], velocity[1], velocity[2]) - mu / radius;
        if (!std::isfinite(elements.eccentricity) || !std::isfinite(energy))
            throw std::invalid_argument("Orbital elements require a finite state.");
        if (energy < 0.0 && elements.eccentricity < 1.0)
        {
            const double semi_major_axis = -0.5 * mu / energy;
            const double period = 2.0 * std::numbers::pi * semi_major_axis *
                                  std::sqrt(semi_major_axis / mu);
            if (std::isfinite(period) && period > 0.0)
                elements.period = period;
        }

        return elements;
    }
}
