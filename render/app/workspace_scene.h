#pragma once

#include "integrators/integrator.h"
#include "demo/presets/catalog.h"
#include "core/system/system.h"
#include "system/simulation_stepper.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <limits>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Render
{
    using ScenePreset = Physix::Demo::PresetInfo;

    struct Point
    {
        double x {}, y {}, z {};
        constexpr Point operator+(Point other) const { return {x + other.x, y + other.y, z + other.z}; }
        constexpr Point operator-(Point other) const { return {x - other.x, y - other.y, z - other.z}; }
        constexpr Point operator*(double factor) const { return {x * factor, y * factor, z * factor}; }
        constexpr double squared_length() const { return x * x + y * y + z * z; }
        constexpr std::array<double, 3> xyz() const { return {x, y, z}; }
    };

    using BodyId = std::uint64_t;

    struct Body
    {
        BodyId id {};
        Point position, velocity;
        double mass {}, radius {};
        std::deque<Point> history;
        bool particle {};
        BodyId clump {};
        ParticleId particle_id {};
        bool gas {};

        double density() const;
    };

    struct Clump
    {
        BodyId id {};
        std::vector<BodyId> members;
        Point position, velocity;
        double mass {}, radius {};
        std::deque<Point> history;
    };

    struct Method
    {
        const math::Integrator& solver;
        bool adaptive;
    };

    std::span<const Method> methods();

    /** @brief Controls a live System and maintains per-workspace selection and trails. */
    class WorkspaceScene
    {
        public:
            static constexpr std::size_t default_tracers = Demo::default_disk_tracers;

            explicit WorkspaceScene(const ScenePreset& preset);
            explicit WorkspaceScene(System<double> system);
            void load(const ScenePreset& preset, Demo::PresetOptions options = {});
            void clear();
            BodyId add(Point position, Point velocity, double mass, double radius);
            BodyId add_particle_body(Point position, Point velocity, double mass, double radius);
            void erase(BodyId id);
            void set_relative_to(BodyId id);
            void set_method(std::size_t index);
            void set_gravity_solver(GravitySolver solver, double opening_angle);
            void set_gravity(double gravity);
            /** @return The inspected body ID after resolving any mergers. */
            BodyId advance(double wall_seconds, BodyId inspected = 0);

            std::span<const Body> bodies() const { return bodies_; }
            const System<double>& system() const { return system_; }
            const Body* find(BodyId id) const;
            const Clump* find_clump(BodyId id) const;
            std::span<const Clump> clumps() const { return clumps_; }
            const std::deque<std::deque<Point>>& former_trails() const { return former_trails_; }
            BodyId relative_to() const { return relative_to_; }
            Point trail_origin() const;
            std::size_t method() const { return method_; }
            std::size_t revision() const { return revision_; }
            double time() const { return system_.time(); }
            double accepted_dt() const { return stepper_.accepted_dt; }
            double energy() const { return system_.total_energy(); }
            double softening() const { return system_.gravity_softening(); }
            bool tracer_disk() const { return tracer_disk_; }
            GravitySolver gravity_solver() const { return system_.gravity_solver(); }
            double opening_angle() const { return system_.barnes_hut_opening_angle(); }
            double gravity() const { return system_.gravity(); }

            double dt = 0.4;
            double speed = 24.0;
            bool merge_solids = true;

        private:
            math::StepResult step(double proposal);
            BodyId merge_solid_contacts(BodyId inspected);
            void synchronize_bodies();
            void load_system(System<double> system);
            void reset_view();
            void sample_bodies();
            void identify_clumps();
            void record_history(BodyId inspected);

            System<double> system_ {1.0, 0.0};
            std::vector<Body> bodies_; ///< Accepted body samples and workspace trail metadata.
            std::vector<Clump> clumps_;
            std::deque<std::deque<Point>> former_trails_;
            BodyId next_id_ = 1;
            BodyId relative_to_ {};
            std::size_t method_ = 1;
            std::size_t revision_ {};
            SimulationStepper stepper_;
            bool tracer_disk_ {};
    };

    struct OrbitSample
    {
        Point position;
        double time;
    };

    /** @brief Predicts a launch and samples it in the workspace trail frame. */
    class OrbitPreview
    {
        public:
            void clear();
            /** @return Whether the prediction restarted from the launch point. */
            bool update(const WorkspaceScene& scene, Point origin, Point velocity, double mass, int step_budget,
                        int sample_interval = 10, double max_chord_error = std::numeric_limits<double>::infinity());
            std::span<const OrbitSample> samples() const { return samples_; }

        private:
            struct ReferenceParticle
            {
                ParticleId id;
                double weight;
            };

            OrbitSample current_sample() const;
            void keep_curve_samples(std::span<const OrbitSample> block);

            std::vector<OrbitSample> samples_;
            std::vector<OrbitSample> pending_samples_;
            std::vector<ReferenceParticle> reference_;
            std::optional<System<double>> system_;
            ParticleId candidate_ {};
            BodyId relative_to_ {};
            Point origin_, velocity_;
            std::size_t revision_ {}, method_ {};
            double dt_ {}, scene_time_ {}, mass_ {}, next_dt_ {}, max_chord_error_ {};
            int sample_interval_ {};
            bool stopped_ {};
    };

    Point acceleration(Point target, std::span<const Body> sources, double gravity, double softening,
                       BodyId ignore = 0);
}
