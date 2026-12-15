#pragma once

#include "integrators/integrator.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <span>
#include <string_view>
#include <vector>

namespace Physix::Render
{
    struct Point
    {
        double x {}, y {};
        Point operator+(Point other) const { return {x + other.x, y + other.y}; }
        Point operator-(Point other) const { return {x - other.x, y - other.y}; }
        Point operator*(double factor) const { return {x * factor, y * factor}; }
        double squared_length() const { return x * x + y * y; }
    };

    using BodyId = std::uint64_t;

    struct Body
    {
        BodyId id {};
        Point position, velocity;
        double mass {}, radius {};
        std::deque<Point> history;
    };

    enum class PresetView { Empty, Binary, MoonDisk };
    inline constexpr std::array preset_names {"Empty workspace", "Binary orbit", "Moon-forming disk"};

    struct Method
    {
        const math::Integrator& solver;
        bool adaptive;
    };

    std::span<const Method> methods();

    /** @brief Editable, planar simulation for a single workspace. */
    class GravityScene
    {
        public:
            static constexpr std::size_t max_bodies = 2048;

            explicit GravityScene(PresetView preset);
            void load(PresetView preset);
            void clear();
            BodyId add(Point position, Point velocity, double mass, double radius);
            void erase(BodyId id);
            void set_relative_to(BodyId id);
            void set_method(std::size_t index);
            void advance(double wall_seconds);

            std::span<const Body> bodies() const { return bodies_; }
            const Body* find(BodyId id) const;
            BodyId relative_to() const { return relative_to_; }
            std::size_t method() const { return method_; }
            std::size_t revision() const { return revision_; }
            double time() const { return time_; }
            double accepted_dt() const { return accepted_dt_; }
            double energy() const;
            double softening() const { return accretion_ ? 0.025 : 0.35; }
            bool accretion() const { return accretion_; }

            double gravity = 1.0;
            double dt = 0.4;
            double speed = 24.0;

        private:
            void step(double proposal);
            void accrete_contacts();
            void record_history();

            std::vector<Body> bodies_;
            BodyId next_id_ = 1;
            BodyId relative_to_ {};
            std::size_t method_ = 1;
            std::size_t revision_ {};
            double time_ {}, accepted_dt_ {}, credit_ {}, next_dt_ {};
            bool accretion_ {};
    };

    /** @brief Incremental prediction that advances a copy of every body plus the launch candidate. */
    class OrbitPreview
    {
        public:
            void clear();
            void update(const GravityScene& scene, Point origin, Point velocity, double mass, int step_budget);
            std::span<const Point> points() const { return points_; }

        private:
            std::vector<Point> points_;
            std::vector<double> masses_, state_;
            Point origin_, velocity_;
            std::size_t revision_ {}, method_ {}, steps_ {};
            double dt_ {}, gravity_ {}, mass_ {}, next_dt_ {};
            bool active_ {};
            bool stopped_ {};
    };

    Point acceleration(Point target, std::span<const Body> sources, double gravity, double softening,
                       BodyId ignore = 0);
}
