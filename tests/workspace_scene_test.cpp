#include "workspace_scene.h"
#include "demo/presets/debris_presets.h"
#include "system/simulation.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_set>

namespace
{
    using namespace Physix::Render;
    namespace demo = Physix::Demo;
    namespace debris = Physix::Debris;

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
        WorkspaceScene scene(demo::preset_info(Preset::TidalDisruption));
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
        WorkspaceScene scene(demo::preset_info(Preset::Empty));
        scene.set_gravity(0.0);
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
        WorkspaceScene scene(demo::preset_info(Preset::MoonDisk));
        const auto largest = [&]() {
            std::size_t count = 0;
            for (const auto& clump : scene.clumps())
            {
                count = std::max(count, clump.members.size());
            }
            return count;
        };
        const auto initial_largest = largest();
        const auto initial_count = scene.bodies().size();
        advance_to(scene, 10.0);
        require(largest() >= 2 * initial_largest, "Disk particles should collect into larger clumps.");
        require(scene.bodies().size() == initial_count,
                "Reaggregating debris should retain its original particles.");
        check_recorded_debris(scene, debris::build_moon_disk(), false);
    }

    void test_reload_presets()
    {
        WorkspaceScene scene(demo::preset_info(Preset::Binary));
        require(scene.bodies().size() == 2 && scene.gravity_solver() == GravitySolver::Direct,
                "The binary preset should load both stars with direct gravity.");
        const auto last_id = scene.bodies().back().id;
        advance_to(scene, 0.4);

        scene.load(demo::preset_info(Preset::TracerDisk), {.tracer_count = 8});
        require(scene.time() == 0.0 && scene.tracer_disk() && scene.bodies().size() == 9 &&
                scene.gravity_solver() == GravitySolver::BarnesHut && scene.bodies().front().id > last_id,
                "Reloading should apply the next preset and assign fresh body IDs.");
        require(std::ranges::all_of(scene.bodies().subspan(1), [](const Body& body) { return body.mass == 0.0; }),
                "The requested disk members should be massless tracers.");

        scene.load(demo::preset_info(Preset::Empty));
        require(scene.bodies().empty() && scene.clumps().empty() && !scene.tracer_disk(),
                "The empty preset should clear debris and tracer settings.");
    }

    void test_catalog_scenes()
    {
        WorkspaceScene scene(demo::preset_info(Preset::Empty));
        for (const auto& preset : demo::preset_catalog())
        {
            const auto plot_source = demo::build_preset(preset.id);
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

        const auto& solar = demo::preset_info(Preset::SolarSystem);
        scene.load(solar);
        const auto system = demo::build_preset(solar.id);
        require(scene.bodies().size() == 9 && system.particle_batch().names().front() == "Sun" &&
                solar.units == demo::UnitSystem::SolarDays, "Expected the Sun and eight planets in AU and days.");
        const auto history = record_position({.name = solar.name, .system = system,
                                              .integrator = methods()[scene.method()].solver,
                                              .dt = scene.dt, .steps = 1, .save_every = 1});
        scene.speed = 1.0;
        scene.advance(scene.dt);
        const auto accepted = scene.system().snapshotPositions();
        const auto& expected = history.snapshots.back();
        require(scene.time() == history.times.back() && accepted.x != history.snapshots.front().x &&
                accepted.x == expected.x && accepted.y == expected.y && accepted.z == expected.z,
                "One accepted SDL solar step must move the bodies to the recorded plot positions.");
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
        WorkspaceScene scene(demo::preset_info(Preset::Empty));
        scene.load(demo::preset_info(Preset::TracerDisk), {.tracer_count = 128});
        scene.speed = 1.0;
        const auto plot_source = demo::build_preset(Preset::TracerDisk, {.tracer_count = 128});
        const auto expected = record_position({.name = "Shared tracer disk", .system = plot_source,
                                               .integrator = methods()[scene.method()].solver,
                                               .dt = scene.dt, .steps = 1, .save_every = 1});
        advance_to(scene, scene.dt);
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
    test_orbit_preview_tight_turn();
}
