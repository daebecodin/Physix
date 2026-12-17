/**
 * @file
 * @brief System construction, particle insertion, and position view checks.
 */

#include <algorithm>
#include <array>
#include <iostream>
#include <cassert>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include "barns-hut/bhtree.h"
#include "integrators/euler.h"
#include "demo/presets/body_presets.h"
#include "demo/presets/solar_system/solar_system.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4-embedded.h"
#include "integrators/rk4.h"
#include "integrators/sph-leapfrog.h"
#include "math/gravity_detail.h"
#include "math/numerical.h"
#include "particle.h"
#include "simulation.h"
#include "sph/adaptive_sph.h"
#include "sph/sph.h"
#include "system.h"

using namespace std;
namespace initial = Physix::InitialConditions;

static_assert(math::squaredMagnitude(3, 4) == 25);
static_assert(math::cross_product({1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}) ==
              std::array{0.0, 0.0, 1.0});
static_assert(math::inverseSquareAcceleration(12.0, 4.0) == 3.0);
static_assert(math::scaledDirection(3.0, 0.0, 2.0, 0.0, 2.0) == std::array{0.0, 3.0, 0.0});

static System<double> make_two_body_orbit()
{
    const std::array bodies{initial::Sun, initial::Earth};
    return System<double>::build(bodies, initial::G, initial::C);
}


/** @brief Checks that System dispatches gravity and applies the opening angle. */
static void test_gravity_solver_selection()
{
    System<double> direct(1.0, 0.0);
    for (int x = -4; x <= 4; ++x)
    {
        direct.add({"Source", 1.0, 0.0, {static_cast<double>(x), 0.0, 0.0}, {}});
    }

    constexpr double tracer_x = 80.0;
    direct.add({"Tracer", 0.0, 0.0, {tracer_x, 0.0, 0.0}, {}});
    assert(direct.gravity_solver() == GravitySolver::Direct);

    auto tree = direct;
    tree.set_gravity_solver(GravitySolver::BarnesHut);
    assert(tree.gravity_solver() == GravitySolver::BarnesHut);

    auto exact_tree = tree;
    exact_tree.set_barnes_hut_opening_angle(0.0);

    const math::EulerIntegrator euler;
    direct.step(1.0, euler);
    tree.step(1.0, euler);
    exact_tree.step(1.0, euler);

    // The default angle accepts the whole root cell for this distant tracer.
    constexpr double root_acceleration = -9.0 / (tracer_x * tracer_x);
    assert(std::abs(tree.vx().back() - root_acceleration) < 1e-14);
    assert(std::abs(tree.vx().back() - direct.vx().back()) > 1e-8);
    assert(std::abs(exact_tree.vx().back() - direct.vx().back()) < 1e-14);
}

/** @brief Compares exact octree queries with a direct scan of the indexed positions. */
static void test_octree_radius_query()
{
    std::vector<double> positions;
    for (int x = -2; x <= 2; ++x)
    {
        for (int y = -2; y <= 2; ++y)
        {
            for (int z = -2; z <= 2; ++z)
            {
                positions.insert(positions.end(), {double(x), double(y), double(z)});
            }
        }
    }
    positions.insert(positions.end(), {0.0, 0.0, 0.0}); // Preserve both original indices for coincident points.
    const math::Octree tree(positions);

    struct Query
    {
        std::array<double, 3> center;
        double radius;
    };
    const std::array queries{
        Query{{0.0, 0.0, 0.0}, 1.0},    // Points exactly at the radius are outside the query.
        Query{{-1.5, -0.5, 0.25}, 1.7}, // Intersects several octants and negative coordinates.
        Query{{4.0, 2.0, 2.0}, 2.1},    // Center outside the tree with a nonempty intersection.
        Query{{4.0, 2.0, 2.0}, 2.0},    // Tangency alone produces no matches.
        Query{{0.0, 0.0, 0.0}, 0.0},
        Query{{0.0, 0.0, 0.0}, 8.0}
    };
    for (const auto& [center, radius] : queries)
    {
        const auto& [cx, cy, cz] = center;
        std::vector<std::size_t> expected;
        for (std::size_t offset = 0; offset < positions.size(); offset += 3)
        {
            if (std::hypot(positions[offset] - cx, positions[offset + 1] - cy, positions[offset + 2] - cz) < radius)
            {
                expected.push_back(offset / 3);
            }
        }
        auto actual = tree.query_radius(center, radius);
        std::ranges::sort(actual);
        assert(actual == expected);
    }

    // The tree owns its snapshot, so later writes to the caller's buffer have no effect.
    std::ranges::fill(positions, 100.0);
    assert(tree.query_radius({0.0, 0.0, 0.0}, 1.0).size() == 2);
    const math::Octree empty(std::span<const double>{});
    assert(empty.query_radius({0.0, 0.0, 0.0}, 1.0).empty());

    bool rejected = false;
    try
    {
        tree.query_radius({0.0, 0.0, 0.0}, std::numeric_limits<double>::quiet_NaN());
    }
    catch (const std::invalid_argument&)
    {
        rejected = true;
    }
    assert(rejected);
}

/** @brief Checks SPH neighbor contributions across tree leaves and at the kernel cutoff. */
static void test_sph_octree_neighbors()
{
    std::vector<sph::SphParticle> particles;
    for (int i = -6; i <= 6; ++i)
    {
        const double x = i * 0.25;
        particles.push_back({.position = {x, 0.0, 0.0}, .velocity = {-x, 0.0, 0.0},
                             .mass = 1.0, .internal_energy = 0.5});
    }

    // These particles are isolated from the cluster and exactly 2h apart from each other.
    const auto isolated = particles.size();
    particles.push_back({.position = {10.0, 0.0, 0.0}, .mass = 1.0, .internal_energy = 0.5});
    particles.push_back({.position = {12.0, 0.0, 0.0}, .mass = 2.0, .internal_energy = 0.5});

    const auto evaluation = sph::FixedHSolver{}.evaluate(particles);
    assert(evaluation.particles.size() == particles.size());
    double net_force = 0.0;
    double total_work = 0.0;
    for (std::size_t i = 0; i < particles.size(); ++i)
    {
        const auto& particle = particles[i];
        const auto& result = evaluation.particles[i];
        double reference_density = 0.0;
        for (const auto& neighbor : particles)
        {
            reference_density += neighbor.mass * sph::kernel(std::abs(particle.position[0] - neighbor.position[0]), 1.0);
        }
        assert(std::abs(result.density - reference_density) < 1e-13);

        const double force = particle.mass * result.acceleration[0];
        net_force += force;
        total_work += force * particle.velocity[0] + particle.mass * result.energy_rate;
        if (i >= isolated)
        {
            assert(result.acceleration[0] == 0.0 && result.energy_rate == 0.0);
        }
    }

    // Symmetric pair forces and their matching work conserve momentum and energy instantaneously.
    assert(evaluation.particles[isolated / 2].energy_rate > 0.0);
    assert(std::abs(net_force) < 1e-12);
    assert(std::abs(total_work) < 1e-12);
}

/** @brief Checks the density constraint, unequal supports, and conservation of adaptive SPH. */
static void test_adaptive_smoothing()
{
    std::vector<sph::SphParticle> particles;
    // Build equally massive samples in two clusters with different local spacings.
    for (const double spacing : {0.16, 0.48})
    {
        const double center = particles.empty() ? 0.0 : 8.0;
        for (int x = -1; x <= 1; ++x)
        {
            for (int y = -1; y <= 1; ++y)
            {
                for (int z = -1; z <= 1; ++z)
                {
                    particles.push_back({.position = {center + x * spacing, y * spacing, z * spacing},
                                         .velocity = {-0.1 * x, -0.1 * y, -0.1 * z},
                                         .mass = 1.0, .internal_energy = 0.5});
                }
            }
        }
    }
    const auto outskirts = particles.size();
    particles.push_back({.position = {0.8, 0.0, 0.0}, .mass = 1.0, .internal_energy = 0.5});
    particles.push_back({.position = {30.0, 0.0, 0.0}, .mass = 1.0, .internal_energy = 0.5});

    const sph::AdaptiveHOptions options{.min_smoothing_length = 0.05, .max_smoothing_length = 1.4};
    const sph::AdaptiveHSolver solver(options);
    const auto result = solver.evaluate(particles);
    assert(result.particles[13].smoothing_length < result.particles[40].smoothing_length);
    assert(result.particles.back().smoothing_length == options.max_smoothing_length);
    assert(result.particles[outskirts].acceleration[0] > 0.0);

    bool has_one_sided_pair = false;
    std::array<double, 3> net_force{};
    double total_work = 0.0;
    for (std::size_t i = 0; i < particles.size(); ++i)
    {
        const auto& sample = result.particles[i];
        const auto& [x, y, z] = particles[i].position;
        const double h = sample.smoothing_length;
        double expected_density = 0.0;
        for (std::size_t j = 0; j < particles.size(); ++j)
        {
            const auto& [nx, ny, nz] = particles[j].position;
            const double distance = std::hypot(x - nx, y - ny, z - nz);
            expected_density += particles[j].mass * sph::kernel(distance, h);
            if (i == outskirts && distance < 2.0 * h && distance >= 2.0 * result.particles[j].smoothing_length)
            {
                has_one_sided_pair = true;
            }
        }
        assert(std::abs(sample.density / expected_density - 1.0) < 1e-13);
        if (h > options.min_smoothing_length && h < options.max_smoothing_length)
        {
            const double target_h = options.eta * std::cbrt(particles[i].mass / sample.density);
            assert(std::abs(h / target_h - 1.0) < options.relative_tolerance);
        }

        total_work += particles[i].mass * sample.energy_rate;
        for (std::size_t axis = 0; axis < net_force.size(); ++axis)
        {
            const double force = particles[i].mass * sample.acceleration[axis];
            net_force[axis] += force;
            total_work += particles[i].velocity[axis] * force;
        }
    }
    assert(has_one_sided_pair);
    assert(std::abs(total_work) < 1e-11);
    for (const double component : net_force)
    {
        assert(std::abs(component) < 1e-11);
    }

    // Reversing gas order must preserve results, including pairs supported by only one particle.
    std::ranges::reverse(particles);
    const auto reversed = solver.evaluate(particles);
    for (std::size_t i = 0; i < particles.size(); ++i)
    {
        const auto& a = result.particles[i];
        const auto& b = reversed.particles[particles.size() - 1 - i];
        assert(std::abs(a.energy_rate - b.energy_rate) < 1e-11);
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            assert(std::abs(a.acceleration[axis] - b.acceleration[axis]) < 1e-11);
        }
    }

    // Equal bounds reduce the adaptive equations and timestep to the fixed-h formulation.
    const sph::AdaptiveHSolver locked({.min_smoothing_length = 0.5, .max_smoothing_length = 0.5});
    const auto same_h = locked.evaluate(particles);
    const auto fixed = sph::FixedHSolver({.smoothing_length = 0.5}).evaluate(particles);
    assert(std::abs(same_h.suggested_dt - fixed.suggested_dt) < 1e-13);
    for (std::size_t i = 0; i < particles.size(); ++i)
    {
        const auto& a = same_h.particles[i];
        const auto& b = fixed.particles[i];
        assert(std::abs(a.density - b.density) < 1e-12);
        assert(std::abs(a.energy_rate - b.energy_rate) < 1e-11);
        for (std::size_t axis = 0; axis < 3; ++axis)
        {
            assert(std::abs(a.acceleration[axis] - b.acceleration[axis]) < 1e-11);
        }
    }

    const auto snapshot = sph::sample_gas(locked, particles, 0.0);
    assert(snapshot.particles.front().smoothing_length == 0.5);

    // Exercise the normal stepping and sampling entry points with variable h at each stage.
    System<double> system(0.001, 0.0);
    for (const auto& particle : particles)
    {
        system.add_gas({.particle = {"Gas", particle.mass, 0.0, particle.position, particle.velocity},
                        .internal_energy = particle.internal_energy, .material = particle.material});
    }
    const math::EmbeddedRKIntegrator rk(math::tab_DOPRI54, {1e-9, 1e-9});
    const auto step = system.step(1e-4, rk, solver);
    const auto accepted = system.sample_gas(solver);
    assert(step.dt_used > 0.0 && step.dt_used <= 1e-4 && accepted.time == step.dt_used);
    assert(accepted.particles.size() == particles.size());
    assert(accepted.particles.front().smoothing_length == options.max_smoothing_length);
}

/** @brief Checks that a mixed system appends one energy value per gas particle. */
static void test_gas_state_packing()
{
    System<double> system(1.0, 0.0);
    system.add({"Primary", 1.0, 0.0, {1.0, 2.0, 3.0}, {7.0, 8.0, 9.0}});
    system.add_gas({
        .particle = {"Gas", 0.1, 0.0, {4.0, 5.0, 6.0}, {10.0, 11.0, 12.0}},
        .internal_energy = 13.0,
        .material = 2
    });

    const std::vector<double> expected{
        1.0, 2.0, 3.0, 4.0, 5.0, 6.0,       // Two XYZ positions.
        7.0, 8.0, 9.0, 10.0, 11.0, 12.0,    // Two XYZ velocities.
        13.0                                 // One gas energy at index 12.
    };
    assert(system.pack_state() == expected);

    bool rejected = false;
    try
    {
        system.step(0.1, math::RK4Integrator{});
    }
    catch (const std::logic_error&)
    {
        rejected = true;
    }
    assert(rejected && system.time() == 0.0 && system.pack_state() == expected);
}

/** @brief Samples body radii and accepted positions with gas interleaved in the system. */
static void test_body_sampling()
{
    System<double> system(0.0, 0.0);
    assert(system.sample_bodies().empty());
    system.add_gas({.particle = {"Gas before", 1.0, 3.0, {-10.0, 0.0, 0.0}}});
    assert(system.sample_bodies().empty());
    system.add({"Primary", 1.0, 0.5, {1.0, 0.0, 0.0}, {2.0, 0.0, 0.0}});
    system.add_gas({.particle = {"Gas between", 1.0, 4.0, {0.0, 10.0, 0.0}}});
    system.add({"Companion", 0.1, 0.25, {4.0, 1.0, 0.0}});

    const auto initial = system.sample_bodies();
    assert(initial.size() == 2);
    assert(initial[0].position[0] == 1.0 && initial[0].radius == 0.5);
    assert(initial[1].position[0] == 4.0 && initial[1].radius == 0.25);

    system.step(0.125, math::SphLeapfrogIntegrator{}, sph::FixedHSolver{});
    const auto accepted = system.sample_bodies();
    assert(accepted.size() == 2);
    assert(accepted[0].position[0] == 1.25 && accepted[0].radius == 0.5);
    assert(accepted[1].position == initial[1].position && accepted[1].radius == 0.25);
    assert(initial[0].position[0] == 1.0);
}

/** @brief Deleting interleaved bodies and gas preserves surviving IDs and thermal state. */
static void test_system_erase()
{
    System<double> system(0.0, 0.0);
    const auto primary = system.add({"Primary", 1.0, 0.5});
    const auto removed_gas = system.add_gas({
        .particle = {"First gas", 0.1, 0.0, {4.0, 0.0, 0.0}}, .internal_energy = 1.0
    });
    const auto companion = system.add({"Companion", 0.2, 0.25, {8.0, 0.0, 0.0}, {1.0, 0.0, 0.0}});
    const auto gas = system.add_gas({
        .particle = {"Second gas", 0.2, 0.0, {12.0, 0.0, 0.0}, {2.0, 0.0, 0.0}}, .internal_energy = 3.0
    });

    const bool erased_primary = system.erase(primary);
    const bool erased_gas = system.erase(removed_gas);
    const bool erased_twice = system.erase(primary);
    assert(erased_primary && erased_gas && !erased_twice);
    assert(system.size() == 2);
    sph::FixedHSolver solver;
    system.step(0.125, math::SphLeapfrogIntegrator{}, solver);
    const auto bodies = system.sample_bodies();
    assert(bodies.size() == 1 && bodies.front().radius == 0.25);
    assert(system.position(companion)[0] == 8.125 && system.velocity(companion)[0] == 1.0);
    const auto snapshot = system.sample_gas(solver);
    assert(snapshot.particles.size() == 1 && snapshot.particles.front().particle.internal_energy == 3.0);
    assert(snapshot.particles.front().particle.position == system.position(gas));
    assert(system.position(gas)[0] == 12.25);
}

/** @brief Checks that softened acceleration and potential use the same length. */
static void test_system_gravity_softening()
{
    for (const auto solver : {GravitySolver::Direct, GravitySolver::BarnesHut})
    {
        auto system = System<double>::Builder()
            .gravity(1.0)
            .gravity_solver(solver)
            .gravity_softening(0.5)
            .add({"First", 1.0})
            .add({"Second", 1.0})
            .build();
        assert(system.total_energy() == -2.0);
        system.step(0.125, math::SphLeapfrogIntegrator{});
        assert(system.vx()[0] == 0.0 && system.vx()[1] == 0.0);
    }
}

/** @brief Checks configured gas sampling, stepping, and recording through the builder. */
static void test_system_builder()
{
    const System<double> default_system;
    assert(default_system.gravity() == initial::G);
    assert(default_system.speed_of_light() == initial::C);

    System<double>::Builder builder;
    const auto defaults = builder.build();
    assert(defaults.gravity() == default_system.gravity());
    assert(defaults.speed_of_light() == default_system.speed_of_light());
    builder.gravity(1.0).speed_of_light(0.0);
    builder.add({"Primary", 1.0, 0.5});
    assert(builder.build().sample_gas().particles.empty());
    builder.add_gas({.particle = {"Gas", 0.1, 0.0, {1.0, 0.0, 0.0}}, .internal_energy = 0.5});

    bool missing_solver = false;
    try
    {
        builder.build();
    }
    catch (const std::logic_error&)
    {
        missing_solver = true;
    }
    assert(missing_solver);

    const auto solver = std::make_shared<sph::FixedHSolver>(sph::Options {.smoothing_length = 0.25});
    auto configured = builder.sph_solver(solver).build();
    assert(configured.gravity() == 1.0 && configured.speed_of_light() == 0.0);
    auto reference = configured;
    const auto snapshot = configured.sample_gas();
    assert(configured.sample_bodies().size() == 1 && snapshot.particles.size() == 1);
    assert(snapshot.particles.front().smoothing_length == 0.25);

    const math::SphLeapfrogIntegrator integrator;
    constexpr double dt = 0.001;
    configured.step(dt, integrator);
    reference.step(dt, integrator, *solver);
    assert(configured.pack_state() == reference.pack_state());
    assert(configured.sample_gas().time == configured.time());

    const auto history = record_position({.name = "Configured gas", .system = configured,
                                          .integrator = integrator, .dt = dt, .steps = 1, .save_every = 1});
    assert(history.times.size() == 2 && history.times.back() == configured.time() + dt);
}

/** @brief Records RK stages and supplies simple rates that depend on the trial energy. */
class SphStageProbe : public sph::Solver
{
    public:
        std::string_view name() const override { return "SPH stage probe"; }

        /** @brief Records the stage's gas state and supplies a_x = u and du/dt = u. */
        sph::Evaluation evaluate(std::span<const sph::SphParticle> particles) const override
        {
            assert(particles.size() == 1);
            const auto& gas = particles.front();
            stages.push_back(gas);

            sph::Evaluation result;
            result.particles.push_back({.acceleration = {gas.internal_energy, 0.0, 0.0},
                                        .energy_rate = gas.internal_energy});
            return result;
        }

        mutable std::vector<sph::SphParticle> stages;
};

/** @brief Checks trial-state gathering, derivative mapping, and accepted gas writeback. */
static void test_sph_rk4_stages()
{
    System<double> system(1.0, 0.0);
    system.add({"Primary", 2.0});
    system.add_gas({.particle = {"Gas", 0.5, 0.0, {1.0, 0.0, 0.0}, {2.0, 0.0, 0.0}},
                    .internal_energy = 1.0, .material = 7});
    const auto initial_state = system.pack_state();

    const SphStageProbe solver;
    bool rejected = false;
    try
    {
        system.step(0.1, math::LeapfrogIntegrator{}, solver);
    }
    catch (const std::invalid_argument&)
    {
        rejected = true;
    }
    assert(rejected && system.pack_state() == initial_state && solver.stages.empty());

    const math::RK4Integrator rk4;
    system.step(0.1, rk4, solver);
    assert(solver.stages.size() == 4);
    constexpr std::array trial_energies{1.0, 1.05, 1.0525, 1.10525};
    for (std::size_t i = 0; i < trial_energies.size(); ++i)
    {
        assert(std::abs(solver.stages[i].internal_energy - trial_energies[i]) < 1e-14);
        assert(solver.stages[i].mass == 0.5 && solver.stages[i].material == 7);
    }

    // At the first stage gravity contributes -2 and hydro contributes +1 to the gas acceleration.
    assert(std::abs(solver.stages[1].position[0] - 1.1) < 1e-14);
    assert(std::abs(solver.stages[1].velocity[0] - 1.95) < 1e-14);
    assert(std::abs(system.pack_state().back() - 1.1051708333333333) < 1e-14);
    assert(system.time() == 0.1);
}

/** @brief Checks the gravity-only and gas-only limits of the split integrator. */
static void test_sph_leapfrog_limits()
{
    const math::SphLeapfrogIntegrator split;
    auto orbit = make_two_body_orbit();
    auto split_orbit = orbit;
    orbit.step(0.1, math::LeapfrogIntegrator{});
    split_orbit.step(0.1, split);
    assert(orbit.pack_state() == split_orbit.pack_state());
    assert(orbit.time() == split_orbit.time());

    System<double> gravity_only(1.0, 0.0);
    gravity_only.add({"Sun", 1.0});
    auto gravity_with_gas = gravity_only;
    const ParticleInitialConditions orbiter{"Orbiter", 0.01, 0.0, {1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}};
    gravity_only.add(orbiter);
    gravity_with_gas.add_gas({.particle = orbiter, .internal_energy = 0.5});

    // A lone gas particle has no hydro pair interactions, but uses the actual split callbacks.
    gravity_only.step(0.1, math::LeapfrogIntegrator{});
    gravity_with_gas.step(0.1, split, sph::FixedHSolver{});
    const auto gravity_state = gravity_only.pack_state();
    const auto split_state = gravity_with_gas.pack_state();
    for (std::size_t i = 0; i < gravity_state.size(); ++i)
    {
        assert(std::abs(gravity_state[i] - split_state[i]) < 1e-14);
    }
    assert(split_state.back() == 0.5);

    System<double> gas(0.0, 0.0);
    gas.add_gas({.particle = {"Gas", 1.0, 0.0, {1.0, 0.0, 0.0}, {2.0, 0.0, 0.0}},
                 .internal_energy = 1.0});
    const SphStageProbe solver;
    gas.step(0.1, split, solver);
    assert(solver.stages.size() == 2);

    // With zero gravity, the second evaluation is exactly the RK2 midpoint.
    const auto& midpoint = solver.stages[1];
    assert(std::abs(midpoint.position[0] - 1.1) < 1e-14);
    assert(std::abs(midpoint.velocity[0] - 2.05) < 1e-14);
    assert(std::abs(midpoint.internal_energy - 1.05) < 1e-14);
    assert(std::abs(gas.x()[0] - 1.205) < 1e-14);
    assert(std::abs(gas.vx()[0] - 2.105) < 1e-14);
    assert(std::abs(gas.pack_state().back() - 1.105) < 1e-14);
}

/** @brief Checks timestep refinement and recording with both gravity and real gas forces. */
static void test_sph_leapfrog_coupled()
{
    System<double> initial(0.05, 0.0);
    initial.add_gas({.particle = {"Left", 1.0, 0.0, {-0.25, 0.0, 0.0}, {0.2, 0.0, 0.0}},
                     .internal_energy = 0.5});
    initial.add_gas({.particle = {"Right", 1.0, 0.0, {0.25, 0.0, 0.0}, {-0.2, 0.0, 0.0}},
                     .internal_energy = 0.5});
    const sph::FixedHSolver solver;
    const math::SphLeapfrogIntegrator split;
    constexpr double end_time = 0.04;

    const auto advance = [&](const math::Integrator& integrator, std::size_t steps)
    {
        auto system = initial;
        const double dt = end_time / steps;
        for (std::size_t i = 0; i < steps; ++i)
        {
            system.step(dt, integrator, solver);
        }
        return system;
    };
    const auto reference = advance(math::RK4Integrator{}, 512).pack_state();
    const auto error = [&](const System<double>& system)
    {
        const auto state = system.pack_state();
        double largest_error = 0.0;
        for (std::size_t i = 0; i < state.size(); ++i)
        {
            largest_error = std::max(largest_error, std::abs(state[i] - reference[i]));
        }
        return largest_error;
    };

    const auto coarse = advance(split, 8);
    const auto fine = advance(split, 16);
    // Halving the shared step should reduce the error by about four in this smooth, compressing run.
    assert(error(fine) < 0.30 * error(coarse));

    const auto history = record_position({
        .name = "Split Gas Pair",
        .system = initial,
        .integrator = split,
        .dt = end_time / 8,
        .steps = 8,
        .save_every = 4,
        .sph_solver = &solver
    });
    assert(history.times.size() == 3);
    assert(history.snapshots.back().x == coarse.snapshotPositions().x);
    assert(history.energies.back() == coarse.total_energy());
}

/** @brief Records a compressing gas pair and samples its accepted thermodynamic state. */
static void test_sph_recording()
{
    System<double> system(0.0, 0.0);
    system.add_gas({.particle = {"Left", 1.0, 0.0, {-0.25, 0.0, 0.0}, {0.2, 0.0, 0.0}},
                    .internal_energy = 0.5});
    // Insert a collisionless particle between the two gas slots to check the sampling order.
    system.add({"Tracer", 0.0, 0.0, {3.0, 0.0, 0.0}});
    system.add_gas({.particle = {"Right", 1.0, 0.0, {0.25, 0.0, 0.0}, {-0.2, 0.0, 0.0}},
                    .internal_energy = 0.5});
    const auto initial_state = system.pack_state();

    const math::RK4Integrator rk4;
    const sph::FixedHSolver solver;
    assert(System<double>(0.0, 0.0).sample_gas(solver).particles.empty());
    const auto initial_gas = system.sample_gas(solver);
    assert(initial_gas.time == 0.0 && initial_gas.particles.size() == 2);
    assert(initial_gas.particles[0].particle.position[0] == system.x()[0]);
    assert(initial_gas.particles[1].particle.position[0] == system.x()[2]);
    const double expected_density = sph::kernel(0.0, 1.0) + sph::kernel(0.5, 1.0);
    assert(std::abs(initial_gas.particles[1].density - expected_density) < 1e-14);

    const auto history = record_position({
        .name = "Gas Pair",
        .system = system,
        .integrator = rk4,
        .dt = 0.001,
        .steps = 1,
        .save_every = 1,
        .sph_solver = &solver
    });
    assert(history.times.size() == 2 && history.times.back() == 0.001);
    assert(system.time() == 0.0 && system.pack_state() == initial_state);
    assert(std::abs(history.energies.front() - 1.04) < 1e-14);
    assert(std::abs(history.energies.back() - history.energies.front()) < 1e-11);

    system.step(0.001, rk4, solver);
    const auto final_state = system.pack_state();
    const auto final_gas = system.sample_gas(solver);
    assert(final_gas.time == 0.001 && final_gas.particles.size() == 2);
    assert(final_gas.particles[0].particle.position[0] == system.x()[0]);
    assert(final_gas.particles[1].particle.position[0] == system.x()[2]);
    assert(final_gas.particles[0].density > initial_gas.particles[0].density);
    assert(final_gas.particles[0].pressure == final_gas.particles[1].pressure);
    for (std::size_t i = 0; i < final_gas.particles.size(); ++i)
    {
        const auto energy_slot = 6 * system.size() + i;
        assert(final_gas.particles[i].particle.internal_energy == final_state[energy_slot]);
        assert(final_state[energy_slot] > initial_gas.particles[i].particle.internal_energy);
    }
    assert(system.time() == final_gas.time && system.pack_state() == final_state);
    assert(system.snapshotPositions().x == history.snapshots.back().x);
}

/** @brief Checks all embedded pairs against SPH's timestep limit and a fine RK4 solution. */
static void test_adaptive_sph_integrators()
{
    System<double> initial(0.03, 0.0);
    initial.add_gas({.particle = {"Left", 1.0, 0.0, {-0.25, 0.0, 0.0}, {0.2, 0.0, 0.0}},
                     .internal_energy = 0.5});
    initial.add_gas({.particle = {"Right", 1.0, 0.0, {0.25, 0.0, 0.0}, {-0.2, 0.0, 0.0}},
                     .internal_energy = 0.5});
    const sph::FixedHSolver solver;
    const auto sampled = initial.sample_gas(solver);
    const std::array gas{sampled.particles[0].particle, sampled.particles[1].particle};
    const double initial_limit = solver.evaluate(gas).suggested_dt;
    const math::RK4Integrator rk4;

    const math::EmbeddedRKIntegrator dopri(math::tab_DOPRI54, {1e-10, 1e-10});
    const math::EmbeddedRKIntegrator rkf45(math::tab_RKF45, {1e-10, 1e-10});
    const math::EmbeddedRKIntegrator rkf78(math::tab_RKF78, {1e-10, 1e-10});
    const math::EmbeddedRKIntegrator dverk(math::tab_DVERK65, {1e-10, 1e-10});
    const std::array<const math::Integrator*, 4> integrators{&dopri, &rkf45, &rkf78, &dverk};
    for (const auto* integrator : integrators)
    {
        auto system = initial;
        const auto result = system.step(4.0 * initial_limit, *integrator, solver);
        assert(result.dt_used > 0.0 && result.dt_used <= initial_limit);
        assert(result.dt_next > 0.0 && result.dt_next <= initial_limit);
        assert(system.time() == result.dt_used);

        // Compare both methods at the accepted time, with much smaller steps for the reference.
        auto reference = initial;
        for (std::size_t i = 0; i < 32; ++i)
        {
            reference.step(result.dt_used / 32.0, rk4, solver);
        }
        const auto actual = system.pack_state();
        const auto expected = reference.pack_state();
        for (std::size_t i = 0; i < actual.size(); ++i)
        {
            assert(std::abs(actual[i] - expected[i]) < 1e-8);
        }
    }

    const auto history = record_position({
        .name = "Adaptive Gas Pair",
        .system = initial,
        .integrator = dopri,
        .dt = 4.0 * initial_limit,
        .save_every = 1,
        .end_time = 0.025,
        .sph_solver = &solver
    });
    assert(history.times.size() > 2 && history.times.back() == 0.025);
    assert(initial.time() == 0.0);
}

/** @brief Supplies a constant cooling rate so an oversized trial would drive energy below zero. */
class SphCoolingProbe : public sph::Solver
{
    public:
        std::string_view name() const override { return "SPH cooling probe"; }

        /** @brief Records only stages presented to SPH and returns a constant energy loss. */
        sph::Evaluation evaluate(std::span<const sph::SphParticle> particles) const override
        {
            assert(particles.size() == 1 && particles.front().internal_energy >= 0.0);
            trial_energies.push_back(particles.front().internal_energy);
            sph::Evaluation result;
            result.particles.push_back({.energy_rate = -1.0});
            return result;
        }

        mutable std::vector<double> trial_energies;
};

/** @brief An invalid energy stage retries from the original values before committing. */
static void test_adaptive_sph_rejects_invalid_trial()
{
    System<double> system(0.0, 0.0);
    system.add_gas({.particle = {"Gas", 1.0, 0.0, {}, {1.0, 0.0, 0.0}}, .internal_energy = 1.0});

    const math::EmbeddedRKIntegrator dopri(math::tab_DOPRI54, {1e-10, 1e-10});
    const SphCoolingProbe solver;
    const auto result = system.step(1.5, dopri, solver);
    assert(result.dt_used == 0.75 && system.time() == result.dt_used);
    assert(std::abs(system.x()[0] - 0.75) < 1e-14);
    assert(std::abs(system.pack_state().back() - 0.25) < 1e-14);
    assert(std::count(solver.trial_energies.begin(), solver.trial_energies.end(), 1.0) == 2);
}

/**
 * @brief Checks particle insertion, position snapshots, and the Solar System preset.
 * @return Zero when the checks complete successfully.
 */
int main()
{
    ParticleInitialConditions p1 =
    {
        "p1",
        1.0,
        1.0,
        {1.0, 2.0, 3.0},
        {0, 0, 0}
    };

    ParticleInitialConditions p2 =
    {
        "p2",
        1.0,
        1.0,
        {4.0, 5.0, 6.0},
        {0, 0, 0}
    };

    cout << "\nSystem Tests\n";

    cout << "gravity solver selection test\n";
    test_gravity_solver_selection();
    cout << "PASSED\n";

    cout << "octree radius and SPH neighbor tests\n";
    test_octree_radius_query();
    test_sph_octree_neighbors();
    test_adaptive_smoothing();
    cout << "PASSED\n";

    cout << "gas state packing test\n";
    test_gas_state_packing();
    test_body_sampling();
    test_system_erase();
    test_system_gravity_softening();
    test_system_builder();
    cout << "PASSED\n";

    cout << "SPH timestep and recording tests\n";
    test_sph_rk4_stages();
    test_sph_leapfrog_limits();
    test_sph_leapfrog_coupled();
    test_sph_recording();
    test_adaptive_sph_integrators();
    test_adaptive_sph_rejects_invalid_trial();
    cout << "PASSED\n";

    cout << "create test\n";
    System<double> system(1.0, 0.0);
    assert(system.size() == 0);
    cout << "PASSED\n";

    cout << "\nadding test\n";
    auto sp1 = system.add(p1);
    auto sp2 = system.add(p2);
    assert(sp1.index != sp2.index);
    cout << "PASSED\n";

    cout << "\nsize test\n";
    assert(system.size() == 2);
    assert(system.x().size() == 2);
    assert(system.y().size() == 2);
    assert(system.z().size() == 2);
    cout << "PASSED\n";

    cout << "\nvalue test\n";
    const auto system_x = system.x();
    const auto system_y = system.y();
    const auto system_z = system.z();
    const auto& [p1_x, p1_y, p1_z] = p1.position;
    const auto& [p2_x, p2_y, p2_z] = p2.position;
    assert(system_x[0] == p1_x);
    assert(system_x[1] == p2_x);
    assert(system_y[0] == p1_y);
    assert(system_y[1] == p2_y);
    assert(system_z[0] == p1_z);
    assert(system_z[1] == p2_z);
    cout << "PASSED\n";

    cout << "\nsnapshot test\n";
    const auto [saved_x, saved_y, saved_z] = system.snapshotPositions();
    assert(saved_x.size() == 2);
    assert(saved_y.size() == 2);
    assert(saved_z.size() == 2);

    ParticleInitialConditions p3 =
    {
        "p3",
        1.0,
        1.0,
        {7.0, 8.0, 9.0},
        {0, 0, 0}
    };
    system.add(p3);
    assert(system.size() == 3);
    assert(saved_x.size() == 2);
    assert(saved_y.size() == 2);
    assert(saved_z.size() == 2);

    assert(saved_x[0] == p1_x);
    assert(saved_x[1] == p2_x);
    assert(saved_y[0] == p1_y);
    assert(saved_y[1] == p2_y);
    assert(saved_z[0] == p1_z);
    assert(saved_z[1] == p2_z);

    const auto& [p3_x, p3_y, p3_z] = p3.position;
    const auto live_x = system.x();
    assert(live_x.size() == 3);
    assert(live_x[2] == p3_x);

    const auto live_y = system.y();
    assert(live_y.size() == 3);
    assert(live_y[2] == p3_y);

    const auto live_z = system.z();
    assert(live_z.size() == 3);
    assert(live_z[2] == p3_z);

    cout << "PASSED\n";

    cout << "\nTwo-body batch construction test\n";
    auto sun_earth = make_two_body_orbit();
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx().size() == sun_earth.size());
    assert(sun_earth.vy().size() == sun_earth.size());
    assert(sun_earth.vz().size() == sun_earth.size());
    const auto& [earth_vx, earth_vy, earth_vz] = initial::Earth.velocity;
    assert(sun_earth.vx()[1] == earth_vx);
    assert(sun_earth.vy()[1] == earth_vy);
    assert(sun_earth.vz()[1] == earth_vz);
    sun_earth.step(0.1, math::RK4Integrator{});
    assert(sun_earth.size() == 2);
    assert(sun_earth.vx()[1] != earth_vx);
    cout << "PASSED\n";

    cout << "\nSolar System preset test\n";
    auto solar_system = Physix::Presets::SolarSystem.build({});
    const auto [initial_x, initial_y, initial_z] = solar_system.snapshotPositions();
    assert(initial_x.size() == 9);
    assert(initial_y.size() == 9);
    assert(initial_z.size() == 9);

    solar_system.step(0.1, math::RK4Integrator{});
    assert(solar_system.time() == 0.1);
    const auto [updated_x, updated_y, updated_z] = solar_system.snapshotPositions();
    for (std::size_t i = 0; i < initial_x.size(); ++i)
    {
        assert(std::isfinite(updated_x[i]));
        assert(std::isfinite(updated_y[i]));
        assert(std::isfinite(updated_z[i]));
        assert(updated_x[i] != initial_x[i]);
    }
    cout << "PASSED\n";

    cout << "\nFixed-step recording cadence test\n";
    const auto orbit_start = make_two_body_orbit();
    const math::RK4Integrator rk4;
    const auto fixed_history = record_position({
        .name = "RK4",
        .system = orbit_start,
        .integrator = rk4,
        .dt = 0.25,
        .steps = 3,
        .save_every = 2,
    });
    assert(fixed_history.times.size() == 2);
    assert(fixed_history.times.front() == 0.0 && fixed_history.times.back() == 0.5);
    cout << "PASSED\n";

    cout << "\nAdaptive recording to an end time test\n";
    const math::EmbeddedRKIntegrator<7> dopri{math::tab_DOPRI54, {1e-12, 1e-12}};
    constexpr double end_time = 20.0;
    RecordParams adaptive_params{
        .name = dopri.name(),
        .system = orbit_start,
        .integrator = dopri,
        .dt = 50.0,
        .steps = 1,
        .save_every = 1,
        .end_time = end_time,
    };
    const auto adaptive_history = record_position(adaptive_params);
    assert(adaptive_history.times.size() > 3);
    assert(adaptive_history.times.front() == 0.0 && adaptive_history.times.back() == end_time);
    for (std::size_t i = 1; i < adaptive_history.times.size(); ++i)
    {
        assert(adaptive_history.times[i] > adaptive_history.times[i - 1]);
    }

    auto direct_orbit = orbit_start;
    const auto [dt_used, dt_next] = direct_orbit.step(end_time, dopri);
    assert(dt_used < end_time);
    assert(adaptive_history.times[1] == dt_used);
    direct_orbit.step(dt_next, dopri);
    assert(adaptive_history.times[2] == direct_orbit.time());

    adaptive_params.save_every = adaptive_history.times.size();
    const auto sparse_history = record_position(adaptive_params);
    assert(sparse_history.times.size() == 2 && sparse_history.times.back() == end_time);
    assert(orbit_start.time() == 0.0);
    cout << "PASSED\n";

    cout << "\nEnd-time rounding test\n";
    auto rounding_start = orbit_start;
    rounding_start.step(0.03, rk4);
    const auto rounding_history = record_position({
        .name = "RK4",
        .system = rounding_start,
        .integrator = rk4,
        .dt = 0.5,
        .save_every = 1,
        .end_time = 0.29,
    });
    assert(rounding_history.times.front() == 0.03);
    assert(rounding_history.times.back() == 0.29);
    cout << "PASSED\n";

    return 0;

}
