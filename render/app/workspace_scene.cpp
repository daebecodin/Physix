#include "workspace_scene.h"
#include "system/particle_body.h"

#include "integrators/euler.h"
#include "integrators/leapfrog.h"
#include "integrators/rk4-embedded.h"
#include "integrators/rk4.h"
#include "math/gravity_detail.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numbers>
#include <ranges>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace Physix::Render
{
    namespace
    {
        using Clock = std::chrono::steady_clock;
        constexpr double sphere_volume_factor = 4.0 * std::numbers::pi / 3.0;
        constexpr std::size_t trail_length = 125;
        constexpr std::size_t rk4_method = 2;

        bool finite(Point point)
        {
            return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
        }

        void append_trail(std::deque<Point>& trail, Point point)
        {
            if (!trail.empty() && (point - trail.back()).squared_length() == 0.0)
                return;
            trail.push_back(point);
            if (trail.size() > trail_length)
                trail.pop_front();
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
            const auto a = math::pointMassAcceleration(target.xyz(), body.position.xyz(),
                                                       gravity * body.mass, softening * softening);
            sum = sum + Point {a[0], a[1], a[2]};
        }
        return sum;
    }

    WorkspaceScene::WorkspaceScene(const ScenePreset& preset)
    {
        load(preset);
    }

    double Body::density() const
    {
        return radius > 0.0 ? mass / (sphere_volume_factor * radius * radius * radius) : 0.0;
    }

    WorkspaceScene::WorkspaceScene(System<double> system)
    {
        load_system(std::move(system));
        if (std::ranges::any_of(bodies_, &Body::gas))
            set_method(rk4_method);
    }

    void WorkspaceScene::load(const ScenePreset& preset, Demo::PresetOptions options)
    {
        auto initial = Demo::build_preset(preset.id, options);
        if (preset.method)
            set_method(*preset.method);
        dt = preset.timestep;
        speed = preset.speed;
        smooth_debris_ = preset.smooth_debris;
        tracer_disk_ = preset.tracer_disk;
        load_system(std::move(initial));
    }

    void WorkspaceScene::load_system(System<double> system)
    {
        const auto ids = system.particle_batch().ids();
        reset_view();
        system_ = std::move(system);
        bodies_.reserve(ids.size());
        for (ParticleId id : ids)
            bodies_.push_back({.id = next_id_++, .particle = system_.is_debris(id), .particle_id = id,
                               .gas = system_.is_gas(id)});
        sample_bodies();
        if (std::ranges::any_of(bodies_, &Body::particle))
            identify_clumps();
    }

    void WorkspaceScene::sample_bodies()
    {
        const auto& batch = system_.particle_batch();
        const auto x = batch.x(), y = batch.y(), z = batch.z();
        const auto vx = batch.vx(), vy = batch.vy(), vz = batch.vz();
        const auto masses = batch.masses(), radii = batch.radii();
        for (std::size_t i = 0; i < bodies_.size(); ++i)
        {
            auto& body = bodies_[i];
            body.position = {x[i], y[i], z[i]};
            body.velocity = {vx[i], vy[i], vz[i]};
            body.mass = masses[i];
            body.radius = radii[i];
        }
    }

    void WorkspaceScene::reset_view()
    {
        bodies_.clear();
        clumps_.clear();
        former_trails_.clear();
        relative_to_ = 0;
        next_dt_ = credit_ = accepted_dt_ = 0.0;
        ++revision_;
    }

    void WorkspaceScene::clear()
    {
        System<double> empty(gravity(), system_.speed_of_light());
        empty.set_gravity_solver(gravity_solver());
        empty.set_barnes_hut_opening_angle(opening_angle());
        empty.set_gravity_softening(softening());
        load_system(std::move(empty));
    }

    BodyId WorkspaceScene::add(Point position, Point velocity, double mass, double radius)
    {
        if (!finite(position) || !finite(velocity) || !std::isfinite(mass) || !std::isfinite(radius) ||
            mass < 0 || radius < 0)
            throw std::invalid_argument("A body needs finite coordinates, nonnegative mass, and nonnegative radius.");
        bodies_.reserve(bodies_.size() + 1);
        const auto particle_id = system_.add({"Body", mass, radius, position.xyz(), velocity.xyz()});
        const auto id = next_id_;
        bodies_.push_back({.id = id, .position = position, .velocity = velocity, .mass = mass, .radius = radius,
                           .particle_id = particle_id});
        ++next_id_;
        ++revision_;
        return id;
    }

    BodyId WorkspaceScene::add_particle_body(Point position, Point velocity, double mass, double radius)
    {
        auto particles = Debris::make_particle_body(position.xyz(), velocity.xyz(), mass, radius);
        const auto first = bodies_.size();
        bodies_.reserve(first + particles.size());
        for (const auto& particle : particles)
        {
            const auto id = system_.add_debris(particle);
            bodies_.push_back({.id = next_id_++, .particle = true, .particle_id = id});
        }
        ++revision_;
        system_.set_gravity_softening(Debris::gravity_softening);
        sample_bodies();
        identify_clumps();
        return bodies_[first].clump;
    }

    void WorkspaceScene::erase(BodyId id)
    {
        if (id == 0 || std::erase_if(bodies_, [&](const Body& body) {
                return (body.id == id || body.clump == id) && system_.erase(body.particle_id);
            }) == 0)
            return;
        if (relative_to_ == id)
            set_relative_to(0);
        ++revision_;
        if (!clumps_.empty())
            identify_clumps();
    }

    const Body* WorkspaceScene::find(BodyId id) const
    {
        const auto found = std::ranges::find(bodies_, id, &Body::id);
        return found == bodies_.end() ? nullptr : &*found;
    }

    const Clump* WorkspaceScene::find_clump(BodyId id) const
    {
        const auto found = std::ranges::find(clumps_, id, &Clump::id);
        return found == clumps_.end() ? nullptr : &*found;
    }

    Point WorkspaceScene::trail_origin() const
    {
        if (const auto* body = find(relative_to_))
            return body->position;
        if (const auto* clump = find_clump(relative_to_))
            return clump->position;
        return {};
    }

    void WorkspaceScene::set_relative_to(BodyId id)
    {
        relative_to_ = find(id) || find_clump(id) ? id : 0;
        for (auto& body : bodies_)
            body.history.clear();
        for (auto& clump : clumps_)
            clump.history.clear();
        former_trails_.clear();
    }

    void WorkspaceScene::set_method(std::size_t index)
    {
        if (index >= methods().size())
            throw std::out_of_range("Unknown integrator");
        method_ = index;
        next_dt_ = 0.0;
    }

    void WorkspaceScene::set_gravity_solver(GravitySolver solver, double opening_angle)
    {
        if (!std::isfinite(opening_angle) || opening_angle < 0.0)
            throw std::invalid_argument("Opening angle must be finite and nonnegative.");
        if (solver == gravity_solver() && opening_angle == this->opening_angle())
            return;
        system_.set_barnes_hut_opening_angle(opening_angle);
        system_.set_gravity_solver(solver);
        next_dt_ = 0.0;
        ++revision_;
    }

    void WorkspaceScene::set_gravity(double gravity)
    {
        system_.set_gravity(gravity);
        next_dt_ = 0.0;
        ++revision_;
    }

    void WorkspaceScene::advance(double wall_seconds, BodyId inspected)
    {
        if (dt <= 0.0 || speed <= 0.0 || bodies_.empty())
        {
            credit_ = 0.0;
            return;
        }

        const double maximum_step = clumps_.empty() ? dt : std::min(dt, 0.02);
        credit_ = std::min(credit_ + wall_seconds * speed, 24.0 * maximum_step);
        const bool adaptive = methods()[method_].adaptive;
        const auto deadline = Clock::now() + std::chrono::milliseconds(8);
        const double start = time();
        for (int step_index = 0; step_index < 32; ++step_index)
        {
            const double proposal = adaptive && next_dt_ > 0.0 ? std::min(maximum_step, next_dt_) : maximum_step;
            if (credit_ < proposal || Clock::now() >= deadline)
                break;
            step(proposal);
            credit_ -= accepted_dt_;
        }
        if (time() == start)
            return;
        if (!clumps_.empty())
            identify_clumps();
        record_history(inspected);
    }

    void WorkspaceScene::step(double proposal)
    {
        const auto result = system_.step(proposal, methods()[method_].solver);
        if (system_.size() != bodies_.size())
        {
            // Absorption removes slots from the System. Keep view history for surviving IDs.
            const auto live_ids = system_.particle_batch().ids();
            auto live = live_ids.begin();
            std::erase_if(bodies_, [&](const Body& body) {
                if (live == live_ids.end() || live->index != body.particle_id.index)
                    return true;
                ++live;
                return false;
            });
            ++revision_;
        }
        sample_bodies();
        accepted_dt_ = result.dt_used;
        next_dt_ = result.dt_next;
    }

    void WorkspaceScene::record_history(BodyId inspected)
    {
        if (!(time() > 0.0))
            return;
        const Point offset = trail_origin();
        for (auto& body : bodies_)
        {
            if (body.particle)
                continue;
            if (tracer_disk_ && body.mass == 0.0 && body.id != inspected)
            {
                body.history.clear();
                continue;
            }
            append_trail(body.history, body.position - offset);
        }
        for (auto& clump : clumps_)
            append_trail(clump.history, clump.position - offset);
    }

    void WorkspaceScene::identify_clumps()
    {
        std::vector<Body*> particles;
        std::vector<Debris::ClumpParticle> samples;
        for (auto& body : bodies_)
        {
            if (!body.particle)
                continue;
            particles.push_back(&body);
            samples.push_back({body.position.xyz(), body.velocity.xyz(), body.mass, body.radius, body.clump});
        }
        const auto groups = Debris::find_clumps(samples, gravity(), softening());

        std::vector<Clump> next;
        std::vector<BodyId> predecessors;
        std::unordered_map<BodyId, std::size_t> descendants;
        const auto no_group = particles.size();
        std::vector<std::size_t> group_index(particles.size(), no_group);
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            const auto& particle = *particles[i];
            auto& index = group_index[groups[i]];
            if (index == no_group)
            {
                index = next.size();
                next.emplace_back();
                predecessors.push_back(particle.clump);
            }
            if (predecessors[index] != particle.clump)
                predecessors[index] = 0;
            if (particle.clump)
            {
                const auto [entry, inserted] = descendants.try_emplace(particle.clump, index);
                if (!inserted && entry->second != index)
                    entry->second = no_group;
            }

            auto& clump = next[index];
            clump.members.push_back(particle.id);
            clump.mass += particle.mass;
            const double fraction = particle.mass / clump.mass;
            clump.position = clump.position + (particle.position - clump.position) * fraction;
            clump.velocity = clump.velocity + (particle.velocity - clump.velocity) * fraction;
        }

        std::unordered_map<BodyId, Clump*> previous;
        for (auto& clump : clumps_)
            previous.emplace(clump.id, &clump);
        for (std::size_t i = 0; i < next.size(); ++i)
        {
            auto& clump = next[i];
            const auto predecessor = predecessors[i];
            // A one-to-one continuation keeps its trail, even if the planet absorbed some members.
            if (predecessor && descendants.at(predecessor) == i)
            {
                auto& old = *previous.at(predecessor);
                clump.id = old.id;
                clump.history.swap(old.history);
            }
            else
                clump.id = next_id_++;
        }
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            auto& clump = next[group_index[groups[i]]];
            auto& particle = *particles[i];
            particle.clump = clump.id;
            clump.radius = std::max(clump.radius, std::sqrt((particle.position - clump.position).squared_length()) +
                                                  particle.radius);
        }

        for (auto& clump : clumps_)
        {
            if (clump.history.size() < 2)
                continue;
            if (former_trails_.size() == trail_length)
                former_trails_.pop_front();
            former_trails_.push_back(std::move(clump.history));
        }
        clumps_ = std::move(next);
        if (relative_to_ && !find(relative_to_) && !find_clump(relative_to_))
            set_relative_to(0);
        const Point offset = trail_origin();
        for (auto& clump : clumps_)
            if (clump.history.empty())
                append_trail(clump.history, clump.position - offset);
    }

    void OrbitPreview::clear()
    {
        points_.clear();
        system_.reset();
    }

    void OrbitPreview::update(const WorkspaceScene& scene, Point origin, Point velocity, double mass, int step_budget)
    {
        if (scene.dt <= 0.0)
        {
            clear();
            return;
        }
        const bool restart = !system_ || revision_ != scene.revision() || method_ != scene.method() ||
                             dt_ != scene.dt || gravity_ != scene.gravity() || mass_ != mass ||
                             (origin_ - origin).squared_length() > 1e-10 ||
                             (velocity_ - velocity).squared_length() > 1e-10;
        if (restart)
        {
            origin_ = origin;
            velocity_ = velocity;
            revision_ = scene.revision();
            method_ = scene.method();
            gravity_ = scene.gravity();
            mass_ = mass;
            next_dt_ = dt_ = scene.dt;
            steps_ = 0;
            system_.emplace(scene.gravity(), scene.system().speed_of_light());
            system_->set_gravity_solver(scene.gravity_solver());
            system_->set_barnes_hut_opening_angle(scene.opening_angle());
            system_->set_gravity_softening(scene.softening());
            candidate_ = system_->add({"Candidate", mass, 0.0, origin.xyz(), velocity.xyz()});
            for (const auto& body : scene.bodies())
                if (body.mass > 0.0)
                    system_->add({"Body", body.mass, body.radius, body.position.xyz(), body.velocity.xyz()});
            points_.assign(1, origin);
            stopped_ = false;
        }

        const auto selected = methods()[method_];
        const auto deadline = Clock::now() + std::chrono::microseconds(7500);
        for (int step = 0; !stopped_ && step < step_budget && points_.size() < 10'000 && Clock::now() < deadline; ++step)
        {
            try
            {
                const double proposal = selected.adaptive ? std::min(dt_, next_dt_) : dt_;
                const auto result = system_->step(proposal, selected.solver);
                next_dt_ = result.dt_next;
                ++steps_;
                if (steps_ == 1 || steps_ % 10 == 0)
                {
                    const auto [x, y, z] = system_->position(candidate_);
                    points_.push_back({x, y, z});
                }
            }
            catch (const std::exception&)
            {
                stopped_ = true;
                break;
            }
        }
    }
}
