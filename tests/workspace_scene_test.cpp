#include "workspace_scene.h"
#include "demo/presets/asteroid_belt/asteroid_belt.h"
#include "demo/presets/binary/binary_preset.h"
#include "demo/presets/debris/debris_presets.h"
#include "demo/presets/solar_system/solar_system.h"
#include "demo/presets/solitary/solitary_preset.h"
#include "demo/presets/tracer_disk/tracer_disk.h"
#include "system/simulation.h"
#include "core/system/particle_body.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <unordered_set>

namespace
{
    using namespace Physix::Render;
    namespace demo = Physix::Demo;
    namespace debris = Physix::Debris;
    namespace presets = Physix::Presets;

    static_assert(((Point{1.0, 2.0, 3.0} - Point{1.0, 1.0, 1.0}) * 2.0).xyz() ==
                  std::array{0.0, 2.0, 4.0});
    static_assert((Point{1.0, 0.0, 0.0} + Point{2.0, 4.0, 0.0}).squared_length() == 25.0);

    void require(bool condition, const char* message)
    {
        if (!condition)
        {
            throw std::runtime_error(message);
        }
    }

    void advance_to(WorkspaceScene& scene, double time)
    {
        for (int i = 0; i < 1200 && scene.time() < time; ++i)
        {
            scene.advance(0.1);
        }
        require(scene.time() >= time, "The scene did not reach the requested time.");
    }

    void check_recorded_debris(const WorkspaceScene& scene, const System<double>& initial, bool expect_absorption)
    {
        const auto steps = static_cast<std::size_t>(std::llround(scene.time() / scene.dt));
        const auto history = record_position({.name = "Debris playback check", .system = initial,
                                              .integrator = methods()[scene.method()].solver,
                                              .dt = scene.dt, .steps = steps, .save_every = steps});
        const auto accepted = scene.system().snapshotPositions();
        const auto& recorded = history.snapshots.back();
        require(history.times.back() == scene.time() && recorded.x == accepted.x &&
                recorded.y == accepted.y && recorded.z == accepted.z &&
                history.energies.back() == scene.energy(),
                "Plot recording and SDL should have identical debris state at the same step.");
        if (expect_absorption)
        {
            require(recorded.x.size() < history.snapshots.front().x.size(),
                    "A recorded impact should remove absorbed particles from subsequent frames.");
        }
    }

    void test_tidal_split()
    {
        WorkspaceScene scene(presets::TidalDisruption);
        require(scene.clumps().size() == 1 && scene.clumps().front().members.size() == 200,
                "The preset should begin with one intact asteroid.");
        const BodyId parent = scene.clumps().front().id;
        advance_to(scene, 22.0);
        require(scene.clumps().size() == 1 && scene.clumps().front().id == parent,
                "The asteroid should keep one trail during the early orbit.");
        require(scene.clumps().front().history.size() > 1, "The live clump should record its own path.");

        advance_to(scene, 53.0);
        require(scene.clumps().size() > 1 && !scene.find_clump(parent) && !scene.former_trails().empty(),
                "Disruption should create new tracks and keep a former trail.");
        std::unordered_set<BodyId> seen;
        bool singleton = false;
        for (const auto& clump : scene.clumps())
        {
            require(!clump.history.empty(), "Every clump needs a trail.");
            for (const BodyId id : clump.members)
            {
                const auto* particle = scene.find(id);
                require(particle && particle->particle && particle->clump == clump.id &&
                        particle->history.empty() && seen.insert(id).second,
                        "Each live particle should appear in exactly one clump with no individual body trail.");
            }
            if (clump.members.size() == 1)
            {
                singleton = true;
                const auto& particle = *scene.find(clump.members.front());
                require((clump.position - particle.position).squared_length() < 1e-20,
                        "A singleton track should follow the particle.");
            }
        }
        require(singleton && seen.size() + 1 == scene.bodies().size(), "All surviving debris needs a track.");
        check_recorded_debris(scene, debris::build_tidal_disruption(), true);
    }

    void test_solid_absorption()
    {
        WorkspaceScene scene(System<double>{0.0, 0.0});
        scene.speed = 1.0;
        const BodyId id = scene.add({}, {}, 2.0, 2.0);
        scene.add_particle_body({}, {1.5, 0.0}, 1.0, 0.5);
        double expected_radius_cubed = 0.0;
        for (const auto& body : scene.bodies())
        {
            expected_radius_cubed += body.radius * body.radius * body.radius;
        }
        advance_to(scene, 0.02);
        const auto* solid = scene.find(id);
        require(solid && scene.bodies().size() == 1 && scene.clumps().empty(),
                "The solid should absorb every overlapping particle.");
        require(std::abs(solid->mass - 3.0) < 1e-10 && std::abs(solid->velocity.x - 0.5) < 1e-10,
                "Absorption must conserve mass and momentum.");
        require(std::abs(std::pow(solid->radius, 3) - expected_radius_cubed) < 1e-10,
                "Absorption must sum the material volumes.");
        const auto& batch = scene.system().particle_batch();
        require(batch.batchSize() == 1 && batch.mass(solid->particle_id) == solid->mass &&
                batch.radii().front() == solid->radius && scene.system().velocity(solid->particle_id) == solid->velocity.xyz(),
                "Absorption should update the same particle batch read by plots.");
    }

    void test_debris_reaggregates()
    {
        System<double> initial(1.0, 0.0);
        initial.set_gravity_softening(debris::gravity_softening);
        initial.add_debris({"Debris", 1.0, 0.5, {-0.7, 0.0}, {0.15, 0.0}});
        initial.add_debris({"Debris", 1.0, 0.5, {0.7, 0.0}, {-0.15, 0.0}});
        WorkspaceScene scene(initial);
        scene.dt = debris::timestep;
        scene.speed = 1.0;
        require(scene.clumps().size() == 2, "The two particles should start in separate clumps.");
        advance_to(scene, 0.4);
        require(scene.clumps().size() == 1 && scene.clumps().front().members.size() == 2,
                "The approaching particles should join one clump and retain both bodies.");
        check_recorded_debris(scene, initial, false);
    }

    void test_reload_presets()
    {
        WorkspaceScene scene(presets::Binary);
        require(scene.bodies().size() == 2 && scene.gravity_solver() == GravitySolver::Direct,
                "The binary preset should load both stars with direct gravity.");
        const auto last_id = scene.bodies().back().id;
        advance_to(scene, 0.4);

        scene.load(presets::TracerDisk, {.tracer_count = 8});
        require(scene.time() == 0.0 && scene.tracer_disk() && scene.bodies().size() == 9 &&
                scene.gravity_solver() == GravitySolver::BarnesHut && scene.bodies().front().id > last_id,
                "Reloading should apply the next preset and assign fresh body IDs.");
        require(std::ranges::all_of(scene.bodies().subspan(1), [](const Body& body) { return body.mass == 0.0; }),
                "The requested disk members should be massless tracers.");

        scene.load(presets::TidalDisruption);
        require(scene.clumps().size() == 1 && !scene.tracer_disk(),
                "Loading tidal disruption should replace the disk and reset tracer settings.");
        scene.clear();
        require(scene.bodies().empty() && scene.clumps().empty(),
                "Clearing the workspace should remove debris and clumps.");
    }

    void test_catalog_scenes()
    {
        const auto catalog = demo::preset_catalog();
        constexpr std::array expected_presets {&presets::Solitary, &presets::Binary, &presets::SolarSystem,
                                               &presets::TidalDisruption, &presets::TracerDisk, &presets::AsteroidBelt};
        require(std::ranges::equal(catalog, expected_presets,
                    [](const demo::PresetInfo& entry, const demo::PresetInfo* expected) {
                        return entry.name == expected->name && entry.build == expected->build;
                    }),
                "The workspace should expose exactly the six supported presets.");
        WorkspaceScene scene(System<double>{1.0, 0.0});
        for (const auto& preset : catalog)
        {
            const auto plot_source = preset.build({});
            const auto& batch = plot_source.particle_batch();
            scene.load(preset);
            require(scene.bodies().size() == plot_source.size() && scene.gravity() == plot_source.gravity() &&
                    scene.system().speed_of_light() == plot_source.speed_of_light(),
                    "The workspace and plots must use the same preset and units.");
            for (std::size_t i = 0; i < scene.bodies().size(); ++i)
            {
                const auto& body = scene.bodies()[i];
                require(body.position.xyz() == plot_source.position(body.particle_id) &&
                        body.velocity.xyz() == plot_source.velocity(body.particle_id) &&
                        body.mass == batch.masses()[i] && body.radius == batch.radii()[i],
                        "Displayed bodies must retain the preset's ordered XYZ state.");
            }
        }

        const auto& belt = presets::AsteroidBelt;
        scene.load(belt);
        const auto system = belt.build({});
        require(scene.bodies().size() == 129 && system.particle_batch().names().front() == "Sun" &&
                belt.units == demo::UnitSystem::SolarYears, "Expected the Sun and 128 asteroids in AU and years.");
        const auto history = record_position({.name = belt.name, .system = system,
                                              .integrator = methods()[scene.method()].solver,
                                              .dt = scene.dt, .steps = 1, .save_every = 1});
        scene.speed = 1.0;
        scene.advance(scene.dt);
        const auto accepted = scene.system().snapshotPositions();
        const auto& expected = history.snapshots.back();
        require(scene.time() == history.times.back() && accepted.x != history.snapshots.front().x &&
                accepted.x == expected.x && accepted.y == expected.y && accepted.z == expected.z,
                "One accepted SDL belt step must move the bodies to the recorded plot positions.");
    }

    void test_orbit_preview_reference_frame()
    {
        WorkspaceScene scene(System<double>{1.0, 0.0});
        const auto star = scene.add({10.0, -5.0, 0.0}, {3.0, 2.0, 0.0}, 100.0, 2.0);
        const Point origin {35.0, -5.0, 0.0};
        const Point velocity {3.0, 4.0, 0.0};
        OrbitPreview preview;
        preview.update(scene, origin, velocity, 0.0, 5);
        require(preview.samples().size() == 1, "The preview should wait ten steps between samples.");
        require(preview.samples().front().position.xyz() == origin.xyz(),
                "An unanchored preview should start at the world-space launch point.");
        require(!preview.update(scene, origin, velocity, 0.0, 5) && preview.samples().size() == 2,
                "The sampling interval should carry across frame budgets.");

        scene.set_relative_to(star);
        const int sample_interval = 4;
        require(preview.update(scene, origin, velocity, 0.0, 12, sample_interval),
                "Changing the reference or cadence should restart the prediction.");
        const auto samples = preview.samples();
        require(samples.size() == 4, "The preview should keep the start and every fourth accepted step.");

        auto expected = scene.system();
        const auto star_particle = scene.find(star)->particle_id;
        const auto candidate = expected.add({"Candidate", 0.0, 0.0, origin.xyz(), velocity.xyz()});
        for (const auto& sample : samples)
        {
            const auto [x, y, z] = expected.position(candidate);
            const auto [sx, sy, sz] = expected.position(star_particle);
            require(sample.time == expected.time() &&
                    sample.position.xyz() == Point{x - sx, y - sy, z - sz}.xyz(),
                    "The preview should subtract the star's position at each predicted time.");
            for (int step = 0; step < sample_interval; ++step)
            {
                expected.step(scene.dt, methods()[scene.method()].solver);
            }
        }
        require(preview.update(scene, origin, {3.0, 4.1, 0.0}, 0.0, 0, sample_interval) &&
                preview.samples().size() == 1, "A changed launch should discard the previous prediction.");
    }

    void test_shared_system()
    {
        WorkspaceScene scene(System<double>{1.0, 0.0});
        scene.load(presets::TracerDisk, {.tracer_count = 128});
        scene.speed = 1.0;
        const auto plot_source = presets::TracerDisk.build({.tracer_count = 128});
        const auto expected = record_position({.name = "Shared tracer disk", .system = plot_source,
                                               .integrator = methods()[scene.method()].solver,
                                               .dt = scene.dt, .steps = 1, .save_every = 1});
        scene.advance(scene.dt / scene.speed);
        require(scene.time() == scene.dt, "The scene should advance exactly one accepted step.");
        const auto actual = scene.system().snapshotPositions();
        const auto& recorded = expected.snapshots.back();
        require(actual.x == recorded.x && actual.y == recorded.y && actual.z == recorded.z,
                "The tracer preset should agree with the plot recorder for the same System and step.");
        require(scene.energy() == 0.0 && expected.energies.back() == 0.0,
                "A stationary primary with massless tracers should have zero total energy.");

        System<double> inclined(0.0, 0.0);
        const auto id = inclined.add({"Inclined", 1.0, 0.2, {1, 2, 3}, {0, 0, 5}});
        WorkspaceScene imported(std::move(inclined));
        imported.speed = 1.0;
        advance_to(imported, imported.dt);
        const auto accepted = imported.system().position(id);
        require(accepted[2] == 5.0 && imported.bodies().front().position.xyz() == accepted,
                "The workspace view should preserve the live system's full XYZ state.");
    }

    void test_adaptive_scene_timestep()
    {
        WorkspaceScene scene(System<double>{0.0, 0.0});
        scene.dt = 0.1;
        scene.speed = 1.0;
        scene.merge_solids = false;
        const auto body = scene.add({}, {1.0, 0.0, 0.0}, 1.0, 0.0);
        scene.set_method(3); // RKF45

        scene.advance(0.1);
        require(std::abs(scene.accepted_dt() - 0.1) < 1e-12,
                "The first adaptive step should use the initial timestep.");
        scene.advance(0.5);
        require(scene.accepted_dt() > scene.dt && std::abs(scene.time() - 0.6) < 1e-12,
                "Adaptive stepping should grow beyond the initial timestep when credit allows it.");
        for (int i = 0; i < 30; ++i)
        {
            scene.advance(0.1);
        }
        require(scene.time() > 3.4 && std::abs(scene.find(body)->position.x - scene.time()) < 1e-12,
                "A large suggested step must not stall scene updates or lose simulation time.");

        OrbitPreview preview;
        preview.update(scene, {}, {1.0, 0.0, 0.0}, 0.0, 2, 1);
        require(preview.samples().size() == 3 && preview.samples().back().time > 0.2,
                "An adaptive preview should also allow timesteps to grow.");
    }

    void test_solid_body_collider()
    {
        WorkspaceScene scene(System<double>{0.0, 0.0});
        scene.dt = 0.125;
        scene.speed = 1.0;
        const auto survivor = scene.add({-1, 0, 0}, {}, 3.0, 1.0);
        const auto incoming = scene.add({1, 0, 0}, {-4, 0, 0}, 1.0, 1.0);
        scene.set_relative_to(incoming);
        scene.merge_solids = false;
        require(scene.advance(scene.dt, incoming) == incoming && scene.bodies().size() == 2,
                "Turning off solid collisions should allow bodies to overlap.");
        scene.merge_solids = true;

        require(scene.advance(scene.dt, incoming) == survivor && scene.relative_to() == survivor,
                "The inspected body and relative-trail reference should follow the merger.");
        require(scene.bodies().size() == 1 && scene.system().size() == 1 && !scene.find(incoming),
                "A merger should remove the absorbed body from both the scene and System.");
        const auto& body = scene.bodies().front();
        require(body.mass == 4.0 && body.velocity.x == -1.0 && body.position.x == -0.75 &&
                    std::abs(body.radius - std::cbrt(2.0)) < 1e-12,
                "A merger should preserve mass, momentum and volume and start at the center of mass.");
    }

    void test_solid_collision_group_order()
    {
        WorkspaceScene scene(System<double>{0.0, 0.0});
        scene.dt = 0.125;
        scene.speed = 1.0;
        const auto first = scene.add({}, {}, 0.0, 1.0);
        scene.add({1.875, 0, 0}, {}, 0.0, 1.0);
        scene.add({-1.875, 0, 0}, {}, 2.0, 1.0);
        const auto selected = scene.add({0, 1.875, 0}, {}, 2.0, 1.0);

        require(scene.advance(scene.dt, selected) == first && scene.bodies().size() == 1,
                "The first solid should absorb every body touching its original sphere in the same pass.");
        const auto& body = scene.bodies().front();
        require(body.id == first && body.mass == 4.0 && body.position.xyz() == Point{-0.9375, 0.9375, 0.0}.xyz() &&
                    std::abs(body.radius - std::cbrt(4.0)) < 1e-12,
                "A massless survivor should still preserve the mass, center of mass and volume of the group.");

        scene.clear();
        scene.add({-0.5, 0, 0}, {}, 0.0, 1.0);
        scene.add({0.5, 0, 0}, {}, 0.0, 1.0);
        scene.advance(scene.dt);
        require(scene.bodies().size() == 2, "A zero-total-mass group should remain finite and separate.");
    }

    void test_orbit_preview_continues_through_solid()
    {
        WorkspaceScene scene(System<double>{0.0, 0.0});
        scene.dt = 0.5;
        const auto star = scene.add({}, {1, 0, 0}, 10.0, 2.0);
        scene.set_relative_to(star);

        OrbitPreview preview;
        const Point launch {4, 0.25, 0};
        const Point velocity {-4, 0, 0};
        preview.update(scene, launch, velocity, 0.0, 1, 1, 0.01);
        auto samples = preview.samples();
        require(samples.size() == 2 && samples.back().position.x == 1.5,
                "The preview should show predicted samples inside a solid even when live merging is enabled.");

        preview.update(scene, launch, velocity, 0.0, 2, 1, 0.01);
        samples = preview.samples();
        require(samples.size() == 4 && samples.back().time == 1.5 && samples.back().position.x == -3.5,
                "The preview should continue across later frames and draw the path past the solid.");
        require(scene.time() == 0.0 && scene.bodies().size() == 1,
                "Prediction should only advance its scratch system.");
    }

    void test_orbit_preview_tight_turn()
    {
        WorkspaceScene scene(System<double>{1.0, 0.0});
        const auto star = scene.add({}, {}, 1'000.0, 8.0);
        scene.set_relative_to(star);
        const Point launch {10.0, 0.0, 0.0};
        const Point velocity {0.0, 10.0, 0.0};
        OrbitPreview sparse, refined, accepted;
        sparse.update(scene, launch, velocity, 0.0, 20);
        refined.update(scene, launch, velocity, 0.0, 20, 10, 0.1);
        accepted.update(scene, launch, velocity, 0.0, 20, 1);
        require(sparse.samples().size() == 3 && refined.samples().size() > 12,
                "The preview should retain extra accepted positions along a tight turn.");
        const auto positions = accepted.samples();
        for (const auto& sample : refined.samples())
        {
            const auto it = std::ranges::find(positions, sample.time, &OrbitSample::time);
            require(it != positions.end() && it->position.xyz() == sample.position.xyz(),
                    "Refined points must come from the selected integrator at the same timestep.");
        }
        require(refined.samples().back().time == sparse.samples().back().time,
                "Refinement should preserve the prediction horizon for the same step budget.");

        OrbitPreview straight;
        WorkspaceScene empty(System<double>{0.0, 0.0});
        straight.update(empty, launch, velocity, 0.0, 20, 10, 0.1);
        require(straight.samples().size() == 3,
                "A straight path should retain the ten-step sampling cadence.");
    }
}

int main()
{
    test_tidal_split();
    test_solid_absorption();
    test_debris_reaggregates();
    test_reload_presets();
    test_catalog_scenes();
    test_orbit_preview_reference_frame();
    test_shared_system();
    test_adaptive_scene_timestep();
    test_orbit_preview_tight_turn();
    test_orbit_preview_continues_through_solid();
    test_solid_body_collider();
    test_solid_collision_group_order();
}
