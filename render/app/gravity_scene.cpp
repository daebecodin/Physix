#include "gravity_scene.h"

#include "barns-hut/bhtree.h"
#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4-embedded.h"
#include "integrators/rk4.h"
#include "math/gravity_detail.h"
#include "math/ode.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>
#include <random>
#include <ranges>
#include <stdexcept>

namespace Physix::Render
{
    namespace
    {
        using Clock = std::chrono::steady_clock;
        bool finite(Point point)
        {
            return std::isfinite(point.x) && std::isfinite(point.y);
        }

        void gravity_derivatives(std::span<const double> trial, std::span<double> derivative,
                                 std::span<const double> masses, double gravity, double softening,
                                 bool use_tree)
        {
            if (!use_tree)
            {
                math::ode_n_body_first_order<double>(trial, masses.size(), gravity, masses, derivative, softening);
                return;
            }
            const std::size_t stride = 3 * masses.size();
            std::ranges::copy(trial.last(stride), derivative.begin());
            math::computeBarnesHutAccelerations(trial.first(stride), masses, gravity,
                                                derivative.last(stride), 0.4, softening);
        }
    }

    std::span<const Method> methods()
    {
        static const math::EulerIntegrator euler;
        static const math::LeapfrogIntegrator leapfrog;
        static const math::RK4Integrator rk4;
        static const math::EmbeddedRKIntegrator fehlberg(math::tab_RKF45, {1e-8, 1e-7});
        static const math::EmbeddedRKIntegrator dormand_prince(math::tab_DOPRI54, {1e-8, 1e-7});
        static const math::EmbeddedRKIntegrator fehlberg78(math::tab_RKF78, {1e-8, 1e-7});
        static const math::EmbeddedRKIntegrator dverk(math::tab_DVERK65, {1e-8, 1e-7});
        static const Method result[] {{euler, false}, {leapfrog, false}, {rk4, false}, {fehlberg, true},
                                      {dormand_prince, true}, {fehlberg78, true}, {dverk, true}};
        return result;
    }

    Point acceleration(Point target, std::span<const Body> sources, double gravity, double softening, BodyId ignore)
    {
        Point sum;
        for (const Body& body : sources)
        {
            if (body.id == ignore || body.mass == 0.0)
                continue;
            const auto a = math::pointMassAcceleration(std::array {target.x, target.y, 0.0},
                                                       std::array {body.position.x, body.position.y, 0.0},
                                                       gravity * body.mass, softening * softening);
            sum = sum + Point {a[0], a[1]};
        }
        return sum;
    }

    GravityScene::GravityScene(PresetView preset)
    {
        load(preset);
    }

    void GravityScene::load(PresetView preset)
    {
        clear();
        gravity = 1.0;
        accretion_ = preset == PresetView::MoonDisk;
        dt = accretion_ ? 0.04 : 0.4;
        speed = accretion_ ? 8.0 : 24.0;
        if (preset == PresetView::Binary)
        {
            const double speed = std::sqrt(600.0 / 480.0);
            add({-120, 0}, {0, -speed}, 600, 15);
            add({120, 0}, {0, speed}, 600, 15);
        }
        if (!accretion_)
            return;

        add({}, {}, 1.0, 1.0);
        constexpr double parcel_mass = 0.075 / 512;
        const double parcel_radius = 1.25 * std::cbrt(parcel_mass);
        std::mt19937 random(2026);
        std::uniform_real_distribution<double> unit(0.0, 1.0);
        while (bodies_.size() <= 512)
        {
            const double radius = std::sqrt(std::lerp(3.1 * 3.1, 4.6 * 4.6, unit(random)));
            const double angle = 2.0 * std::numbers::pi * unit(random);
            const Point direction {std::cos(angle), std::sin(angle)};
            const Point position = direction * radius;
            if (std::ranges::any_of(bodies_ | std::views::drop(1), [&](const Body& body) {
                    return (position - body.position).squared_length() < 4 * parcel_radius * parcel_radius;
                }))
                continue;
            add(position, Point {-direction.y, direction.x} * std::sqrt(1.0 / radius), parcel_mass, parcel_radius);
        }
    }

    void GravityScene::clear()
    {
        bodies_.clear();
        relative_to_ = 0;
        next_dt_ = credit_ = time_ = accepted_dt_ = 0.0;
        ++revision_;
    }

    BodyId GravityScene::add(Point position, Point velocity, double mass, double radius)
    {
        if (bodies_.size() >= max_bodies)
            throw std::length_error("This workspace has reached its body limit.");
        if (!finite(position) || !finite(velocity) || !std::isfinite(mass) || !std::isfinite(radius) ||
            mass < 0 || radius < 0)
            throw std::invalid_argument("A body needs finite coordinates, nonnegative mass, and nonnegative radius.");
        const auto id = next_id_++;
        bodies_.push_back({id, position, velocity, mass, radius, {}});
        ++revision_;
        return id;
    }

    void GravityScene::erase(BodyId id)
    {
        if (std::erase_if(bodies_, [id](const Body& body) { return body.id == id; }) == 0)
            return;
        if (relative_to_ == id)
            set_relative_to(0);
        ++revision_;
    }

    const Body* GravityScene::find(BodyId id) const
    {
        const auto found = std::ranges::find(bodies_, id, &Body::id);
        return found == bodies_.end() ? nullptr : &*found;
    }

    void GravityScene::set_relative_to(BodyId id)
    {
        relative_to_ = find(id) ? id : 0;
        for (auto& body : bodies_)
            body.history.clear();
    }

    void GravityScene::set_method(std::size_t index)
    {
        if (index >= methods().size())
            throw std::out_of_range("Unknown integrator");
        method_ = index;
        next_dt_ = 0.0;
    }

    void GravityScene::advance(double wall_seconds)
    {
        if (dt <= 0.0 || speed <= 0.0 || bodies_.empty())
        {
            credit_ = 0.0;
            return;
        }

        credit_ = std::min(credit_ + wall_seconds * speed, 24.0 * dt);
        const bool adaptive = methods()[method_].adaptive;
        const auto deadline = Clock::now() + std::chrono::milliseconds(8);
        for (int step_index = 0; step_index < 32; ++step_index)
        {
            const double proposal = adaptive && next_dt_ > 0.0 ? std::min(dt, next_dt_) : dt;
            if (credit_ < proposal || Clock::now() >= deadline)
                break;
            step(proposal);
            credit_ -= accepted_dt_;
        }
        record_history();
    }

    void GravityScene::step(double proposal)
    {
        const std::size_t count = bodies_.size(), stride = count * 3;
        std::vector<double> state(2 * stride), masses(count);
        for (std::size_t i = 0; i < count; ++i)
        {
            const auto& body = bodies_[i];
            state[3 * i] = body.position.x;
            state[3 * i + 1] = body.position.y;
            state[stride + 3 * i] = body.velocity.x;
            state[stride + 3 * i + 1] = body.velocity.y;
            masses[i] = body.mass;
        }

        const auto result = methods()[method_].solver.step(state, [&](auto trial, auto derivative) {
            gravity_derivatives(trial, derivative, masses, gravity, softening(), accretion_);
        }, proposal);

        const double accepted_time = time_ + result.dt_used;
        if (!(accepted_time > time_) || !std::isfinite(accepted_time) ||
            !std::ranges::all_of(state, [](double x) { return std::isfinite(x); }))
            throw std::runtime_error("The step could not produce a finite state. Try a smaller timestep.");
        for (std::size_t i = 0; i < count; ++i)
        {
            bodies_[i].position = {state[3 * i], state[3 * i + 1]};
            bodies_[i].velocity = {state[stride + 3 * i], state[stride + 3 * i + 1]};
        }
        if (accretion_)
            accrete_contacts();
        time_ = accepted_time;
        accepted_dt_ = result.dt_used;
        next_dt_ = result.dt_next;
    }

    void GravityScene::record_history()
    {
        if (!(time_ > 0.0))
            return;
        const Body* reference = find(relative_to_);
        const Point offset = reference ? reference->position : Point {};
        for (auto& body : bodies_)
        {
            const Point point = body.position - offset;
            if (!body.history.empty() && (point - body.history.back()).squared_length() == 0.0)
                continue;
            body.history.push_back(point);
            if (body.history.size() > 125)
                body.history.pop_front();
        }
    }

    void GravityScene::accrete_contacts()
    {
        if (bodies_.size() < 2 || bodies_.front().mass == 0.0)
            return;
        const Body& primary = bodies_.front();
        for (std::size_t i = 0; i < bodies_.size(); ++i)
        {
            Body& first = bodies_[i];
            if (first.mass == 0.0)
                continue;
            for (std::size_t j = i + 1; j < bodies_.size(); ++j)
            {
                Body& second = bodies_[j];
                const double contact = first.radius + second.radius;
                const double reach = (first.position - second.position).squared_length();
                if (second.mass == 0.0 || reach > contact * contact)
                    continue;
                const double mass = first.mass + second.mass;
                if (i != 0)
                {
                    const double orbit = std::sqrt((first.position - primary.position).squared_length());
                    const double hill = orbit * std::cbrt(mass / (3.0 * primary.mass));
                    const double escape_squared = 2.0 * gravity * mass / std::sqrt(reach + softening() * softening());
                    if (orbit < 2.9 * primary.radius || contact > hill ||
                        (first.velocity - second.velocity).squared_length() > escape_squared)
                        continue;
                }
                const double ratio = second.mass / mass;
                first.position = first.position + (second.position - first.position) * ratio;
                first.velocity = first.velocity + (second.velocity - first.velocity) * ratio;
                first.mass = mass;
                first.radius = (i == 0 ? 1.0 : 1.25) * std::cbrt(mass);
                second.mass = 0.0;
                second.radius = -1.0; // Internal marker for a merged body; zero-mass tracers stay in the scene.
            }
        }
        if (std::erase_if(bodies_, [](const Body& body) { return body.radius < 0.0; }) > 0)
        {
            ++revision_;
            if (relative_to_ && !find(relative_to_))
                set_relative_to(0);
        }
    }

    double GravityScene::energy() const
    {
        double total = 0.0;
        for (std::size_t i = 0; i < bodies_.size(); ++i)
        {
            const Body& body = bodies_[i];
            total += 0.5 * body.mass * body.velocity.squared_length();
            for (std::size_t j = i + 1; j < bodies_.size(); ++j)
            {
                const auto& other = bodies_[j];
                const double distance = std::sqrt((body.position - other.position).squared_length() +
                                                  softening() * softening());
                total -= gravity * body.mass * other.mass / distance;
            }
        }
        return total;
    }

    void OrbitPreview::clear()
    {
        points_.clear();
        active_ = false;
    }

    void OrbitPreview::update(const GravityScene& scene, Point origin, Point velocity, double mass, int step_budget)
    {
        if (scene.dt <= 0.0)
        {
            clear();
            return;
        }
        const bool restart = !active_ || revision_ != scene.revision() || method_ != scene.method() ||
                             dt_ != scene.dt || gravity_ != scene.gravity || mass_ != mass ||
                             (origin_ - origin).squared_length() > 1e-10 ||
                             (velocity_ - velocity).squared_length() > 1e-10;
        if (restart)
        {
            origin_ = origin;
            velocity_ = velocity;
            revision_ = scene.revision();
            method_ = scene.method();
            gravity_ = scene.gravity;
            mass_ = mass;
            next_dt_ = dt_ = scene.dt;
            steps_ = 0;
            masses_.clear();
            state_.assign(6 * (scene.bodies().size() + 1), 0.0);
            const std::size_t stride = state_.size() / 2;
            const auto pack = [&](Point position, Point speed, double body_mass) {
                const std::size_t slot = 3 * masses_.size();
                state_[slot] = position.x;
                state_[slot + 1] = position.y;
                state_[stride + slot] = speed.x;
                state_[stride + slot + 1] = speed.y;
                masses_.push_back(body_mass);
            };
            pack(origin, velocity, mass);
            for (const Body& body : scene.bodies())
                pack(body.position, body.velocity, body.mass);
            points_.assign(1, origin);
            active_ = true;
            stopped_ = false;
        }

        const auto selected = methods()[method_];
        const double softness = scene.softening();
        const auto deadline = Clock::now() + std::chrono::microseconds(7500);
        for (int step = 0; !stopped_ && step < step_budget && points_.size() < 10'000 && Clock::now() < deadline; ++step)
        {
            try
            {
                const double proposal = selected.adaptive ? std::min(dt_, next_dt_) : dt_;
                const auto result = selected.solver.step(state_, [&](auto trial, auto derivative) {
                    gravity_derivatives(trial, derivative, masses_, gravity_, softness, scene.accretion());
                }, proposal);
                next_dt_ = result.dt_next;
                if (!std::ranges::all_of(state_, [](double value) { return std::isfinite(value); }))
                {
                    stopped_ = true;
                    break;
                }
                ++steps_;
                if (steps_ == 1 || steps_ % 10 == 0)
                    points_.push_back({state_[0], state_[1]});
            }
            catch (const std::exception&)
            {
                stopped_ = true;
                break;
            }
        }
    }
}
