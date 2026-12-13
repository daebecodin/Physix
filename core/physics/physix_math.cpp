/**
 * @file
 * @brief Implementations of the gravity, orbital, and projectile calculations.
 */

#include "physix_math.h"
#include "constants.h"
#include "particle.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <numbers>
#include <stdexcept>
#include <particle/particle.h>
#include <span>

namespace Gravity = Physix::GravitationalForces;

namespace
{
    /**
     * @brief Computes the squared Euclidean magnitude of a vector.
     * @tparam Real Component type.
     * @param x First component.
     * @param y Second component.
     * @param z Third component, zero for a two-dimensional vector.
     * @return The sum of the squared components.
     */
    template <class Real>
    Real squaredMagnitude(Real x, Real y, Real z = Real{});

    /**
     * @brief Computes the scalar gravity factor by dividing strength by squared distance.
     * @tparam Real Scalar type used in the calculation.
     * @param strength Gravitational constant times source mass.
     * @param distanceSquared Positive squared separation, including any softening term.
     * @return The acceleration magnitude used to scale the displacement direction.
     */
    template <class Real>
    Real inverseSquareAcceleration(Real strength, Real distanceSquared);

    /**
     * @brief Validates and squares the gravity softening length.
     * @details The caller adds this squared length to each squared separation in the gravity loop.
     * @tparam Real Scalar type used for the length.
     * @param softening Finite, nonnegative length.
     * @return The squared softening length.
     * @throws std::invalid_argument If softening is negative or nonfinite.
     */
    template <class Real>
    Real checkedSofteningSquared(Real softening);

    /**
     * @brief Multiplies the displacement by a scalar and divides by the supplied distance.
     * @tparam Real Scalar type used in the calculation.
     * @param magnitude Scalar multiplier, such as the inverse-square gravity factor.
     * @param x Displacement along x.
     * @param y Displacement along y.
     * @param z Displacement along z.
     * @param distance Positive length used as the divisor, including softening when applicable.
     * @return The three scaled components in xyz order.
     */
    template <class Real>
    std::array<Real, 3> scaledDirection(Real magnitude, Real x, Real y, Real z, Real distance);

    /**
     * @brief Computes the acceleration of a target due to one point mass.
     * @details Forms the displacement from target to source and multiplies it by
     * strength divided by the softened separation cubed.
     * @tparam Real Scalar type used in the calculation.
     * @param target Position of the body being accelerated.
     * @param source Position of the attracting body.
     * @param strength Gravitational constant times source mass.
     * @param softeningSquared Squared length added to the squared separation.
     * @return The xyz acceleration contributed by this source alone.
     * @throws std::invalid_argument If the squared separation after adding softening is zero.
     */
    template <class Real>
    std::array<Real, 3> pointMassAcceleration(const std::array<Real, 3>& target,
                                             const std::array<Real, 3>& source,
                                             Real strength, Real softeningSquared);

    /**
     * @brief Controls how the gravity loop handles zero-mass sources.
     * @details A zero-mass body can receive acceleration in either mode.
     */
    enum class MasslessSources
    {
        Include, ///< Evaluate the pair and check its separation even if the source has zero mass.
        Skip     ///< Skip the pair before checking its separation if the source has zero mass.
    };

    /**
     * @brief Sums pairwise accelerations using the caller's storage accessors.
     * @details For each target, skips self-interaction, applies the source-mass rule,
     * and sums the remaining contributions before storing the result.
     * @tparam Real Scalar type used for positions, masses, and acceleration.
     * @tparam PositionAt Callable that reads a position by slot.
     * @tparam MassAt Callable that reads a mass by slot.
     * @tparam Store Callable that writes an acceleration by slot.
     * @param count Number of bodies to process.
     * @param G Gravitational constant.
     * @param softeningSquared Term added to each squared separation.
     * @param masslessSources Whether to skip zero-mass sources.
     * @param positionAt Reads the xyz position at a given slot.
     * @param massAt Reads the mass at a given slot.
     * @param store Receives the final xyz acceleration for each slot.
     * @throws std::invalid_argument If an evaluated pair has zero softened separation.
     */
    template <class Real, class PositionAt, class MassAt, class Store>
    void computeAccelerations(std::size_t count, Real G, Real softeningSquared,
                              MasslessSources masslessSources,
                              PositionAt positionAt, MassAt massAt, Store store);

    template <class Real>
    Real squaredMagnitude(Real x, Real y, Real z)
    {
        return x * x + y * y + z * z;
    }

    template <class Real>
    Real inverseSquareAcceleration(Real strength, Real distanceSquared)
    {
        return strength / distanceSquared;
    }

    template <class Real>
    Real checkedSofteningSquared(Real softening)
    {
        if (!std::isfinite(softening) || softening < Real{})
            throw std::invalid_argument("Invalid gravity softening.");
        return softening * softening;
    }

    template <class Real>
    std::array<Real, 3> scaledDirection(Real magnitude, Real x, Real y, Real z, Real distance)
    {
        return {magnitude * x / distance, magnitude * y / distance, magnitude * z / distance};
    }

    template <class Real>
    std::array<Real, 3> pointMassAcceleration(const std::array<Real, 3>& target,
                                             const std::array<Real, 3>& source,
                                             Real strength, Real softeningSquared)
    {
        const Real dx = source[0] - target[0];
        const Real dy = source[1] - target[1];
        const Real dz = source[2] - target[2];
        const Real distanceSquared = squaredMagnitude(dx, dy, dz) + softeningSquared;
        if (distanceSquared == Real{})
            throw std::invalid_argument("Bodies must have non-zero separations");

        const Real magnitude = inverseSquareAcceleration(strength, distanceSquared);
        return scaledDirection(magnitude, dx, dy, dz, std::sqrt(distanceSquared));
    }

    template <class Real, class PositionAt, class MassAt, class Store>
    void computeAccelerations(std::size_t count, Real G, Real softeningSquared,
                              MasslessSources masslessSources,
                              PositionAt positionAt, MassAt massAt, Store store)
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto target = positionAt(i);
            std::array<Real, 3> acceleration{};
            for (std::size_t j = 0; j < count; ++j)
            {
                if (i == j)
                    continue;

                const Real sourceMass = massAt(j);
                if (masslessSources == MasslessSources::Skip && sourceMass == Real{})
                    continue;

                const auto contribution =
                    pointMassAcceleration(target, positionAt(j), G * sourceMass, softeningSquared);
                for (std::size_t axis = 0; axis < acceleration.size(); ++axis)
                    acceleration[axis] += contribution[axis];
            }
            store(i, acceleration);
        }
    }
}

namespace Physix::Orbital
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
        return inverseSquareAcceleration(Gravity::UNIVERSAL_GRAVITY * attractorMass,
                                         distance * distance);
    }

    double circularOrbitSpeed(double attractorMass, double distance)
    {
        return std::sqrt(Gravity::UNIVERSAL_GRAVITY * attractorMass / distance);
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
        return pointMassAcceleration(attracted.position.data(), attractor.position.data(),
                                     Gravity::UNIVERSAL_GRAVITY * attractor.mass, 0.0);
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
        computeAccelerations(bodies.size(), Gravity::UNIVERSAL_GRAVITY, 0.0,
            MasslessSources::Include,
            [&](std::size_t i) { return bodies[i].position.data(); },
            [&](std::size_t i) { return bodies[i].mass; },
            [&](std::size_t i, const std::array<double, 3>& value) { accelerations[i] = value; });
        return accelerations;
    }
}

namespace Physix::Projectile
{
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
            return {-b / (2 * a)};

        return {};
    }

    double timeOfFlight(double verticalComponent, double yInitial, double yFinal)
    {
        double time = -1.0;
        const auto roots = solveQuadratic(-Gravity::EARTH_GRAVITY / 2, verticalComponent,
                                          -(yFinal - yInitial));
        for (double root : roots)
        {
            if (root >= 0 && root > time)
                time = root;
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
        return {initialVx, initialVy - Gravity::EARTH_GRAVITY * timeOfFlight};
    }

    double velocityMagnitude(double vx, double vy)
    {
        return std::sqrt(squaredMagnitude(vx, vy));
    }

    double maximumHeight(double initialVy, double launchHeight)
    {
        return launchHeight + initialVy * initialVy / (2 * Gravity::EARTH_GRAVITY);
    }
}

namespace sim
{
    void computeAccel(const ParticleBatch& batch, double G, std::vector<double>& acceleration,
                      double softening)
    {
        const double softeningSquared = checkedSofteningSquared(softening);

        const auto masses = batch.masses();

        const auto x = batch.x();
        const auto y = batch.y();
        const auto z = batch.z();

        const auto count = batch.batchSize();
        acceleration.resize(3 * count);
        computeAccelerations(count, G, softeningSquared, MasslessSources::Skip,
            [&](std::size_t i) { return std::array<double, 3>{x[i], y[i], z[i]}; },
            [&](std::size_t i) { return masses[i]; },
            [&](std::size_t i, const std::array<double, 3>& value)
            {
                std::copy(value.begin(), value.end(), acceleration.begin() + 3 * i);
            });
    }

    template <class Real>
    void ode_n_body_first_order(std::span<const Real> state, std::size_t count, Real G,
                               std::span<const Real> masses, std::span<Real> dxdt, Real softening)
    {
        if (masses.size() != count || state.size() / 6 != count || state.size() % 6 != 0 ||
            dxdt.size() != state.size())
            throw std::invalid_argument("Invalid N-body buffer sizes.");

        const Real softeningSquared = checkedSofteningSquared(softening);
        const auto velocity = state.subspan(3 * count);
        auto acceleration = dxdt.subspan(3 * count);
        std::copy(velocity.begin(), velocity.end(), dxdt.begin());

        computeAccelerations(count, G, softeningSquared, MasslessSources::Skip,
            [&](std::size_t i)
            {
                return std::array<Real, 3>{state[3 * i], state[3 * i + 1], state[3 * i + 2]};
            },
            [&](std::size_t i) { return masses[i]; },
            [&](std::size_t i, const std::array<Real, 3>& value)
            {
                std::copy(value.begin(), value.end(), acceleration.begin() + 3 * i);
            });
    }

    /*
     * @brief Total energy is the sum of kinetic and signed potential energy
     *
     * @param batch System particles
     * @param G Gravitational constant
     */
    double compute_total_energy(const ParticleBatch& batch, double G)
    {
        double kinetic_energy {};
        double potential_energy {};
        const auto masses = batch.masses();

        auto x = batch.x();
        auto y = batch.y();
        auto z = batch.z();

        auto vx = batch.vx();
        auto vy = batch.vy();
        auto vz = batch.vz();
        
        for (std::size_t i = 0; i < masses.size(); ++i)
        {
            kinetic_energy += 0.5 * masses[i] * squaredMagnitude(vx[i], vy[i], vz[i]);

            for (std::size_t j = i + 1; j < masses.size(); ++j)
            {
                auto x_diff = x[j] - x[i];
                auto y_diff = y[j] - y[i];
                auto z_diff = z[j] - z[i];

                auto r = Physix::Orbital::distanceMagnitude(x_diff, y_diff, z_diff);


                potential_energy -= G * masses[i] * masses[j] / r;         
            }
        }

        double energy {kinetic_energy + potential_energy};

        return energy;
    }

    template void ode_n_body_first_order<float>(
        std::span<const float>, std::size_t, float, std::span<const float>, std::span<float>, float);

    template void ode_n_body_first_order<double>(
        std::span<const double>, std::size_t, double, std::span<const double>, std::span<double>, double);
}
