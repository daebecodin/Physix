#pragma once

#include "integrators/integrator.h"
#include "system/system.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Render
{
    struct ScenePreset;
    inline constexpr double default_gravity_softening = 0.35;

    struct Point
    {
        double x {}, y {}, z {};
        Point operator+(Point other) const { return {x + other.x, y + other.y, z + other.z}; }
        Point operator-(Point other) const { return {x - other.x, y - other.y, z - other.z}; }
        Point operator*(double factor) const { return {x * factor, y * factor, z * factor}; }
        double squared_length() const { return x * x + y * y + z * z; }
        std::array<double, 3> xyz() const { return {x, y, z}; }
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
            static constexpr std::size_t default_tracers = 4096;

            explicit WorkspaceScene(const ScenePreset& preset);
            explicit WorkspaceScene(System<double> system);
            void load(const ScenePreset& preset, std::size_t tracer_count = default_tracers);
            void clear();
            BodyId add(Point position, Point velocity, double mass, double radius);
            BodyId add_particle_body(Point position, Point velocity, double mass, double radius);
            void erase(BodyId id);
            void set_relative_to(BodyId id);
            void set_method(std::size_t index);
            void set_gravity_solver(GravitySolver solver, double opening_angle);
            void set_gravity(double gravity);
            void advance(double wall_seconds, BodyId inspected = 0);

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
            double accepted_dt() const { return accepted_dt_; }
            double energy() const { return system_.total_energy(); }
            double softening() const { return system_.gravity_softening(); }
            bool smooth_debris() const { return smooth_debris_; }
            bool tracer_disk() const { return tracer_disk_; }
            GravitySolver gravity_solver() const { return system_.gravity_solver(); }
            double opening_angle() const { return system_.barnes_hut_opening_angle(); }
            double gravity() const { return system_.gravity(); }

            double dt = 0.4;
            double speed = 24.0;

        private:
            void step(double proposal);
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
            double accepted_dt_ {}, credit_ {}, next_dt_ {};
            bool smooth_debris_ {}, tracer_disk_ {};
    };

    /** @brief Incremental prediction that advances a copy of every body plus the launch candidate. */
    class OrbitPreview
    {
        public:
            void clear();
            void update(const WorkspaceScene& scene, Point origin, Point velocity, double mass, int step_budget);
            std::span<const Point> points() const { return points_; }

        private:
            std::vector<Point> points_;
            std::optional<System<double>> system_;
            ParticleId candidate_ {};
            Point origin_, velocity_;
            std::size_t revision_ {}, method_ {}, steps_ {};
            double dt_ {}, gravity_ {}, mass_ {}, next_dt_ {};
            bool stopped_ {};
    };

    Point acceleration(Point target, std::span<const Body> sources, double gravity, double softening,
                       BodyId ignore = 0);
}
