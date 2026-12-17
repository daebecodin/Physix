#include "workspace_scene.h"
#include "math/numerical.h"
#include "system/collider.h"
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
        constexpr std::size_t max_preview_samples = 10'000;
        constexpr std::size_t rk4_method = 2;

        // Keep enough credit for an adaptive proposal, while bounding backlog.
        double credit_limit(double initial_step, double next_step, bool adaptive)
        {
            return 24.0 * (adaptive ? std::max(initial_step, next_step) : initial_step);
        }

        bool finite(Point point)
        {
            return std::isfinite(point.x) && std::isfinite(point.y) && std::isfinite(point.z);
        }

        void append_trail(std::deque<Point>& trail, Point point)
        {
            if (!trail.empty() && (point - trail.back()).squared_length() == 0.0)
            {
                return;
            }
            trail.push_back(point);
            if (trail.size() > trail_length)
            {
                trail.pop_front();
            }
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
            {
                continue;
            }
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
        {
            set_method(rk4_method);
        }
    }

    void WorkspaceScene::load(const ScenePreset& preset, Demo::PresetOptions options)
    {
        auto initial = preset.build(options);
        if (preset.method)
        {
            set_method(*preset.method);
        }
        dt = preset.timestep;
        speed = preset.speed;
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
        {
            bodies_.push_back({.id = next_id_++, .particle = system_.is_debris(id), .particle_id = id,
                               .gas = system_.is_gas(id)});
        }
        sample_bodies();
        if (std::ranges::any_of(bodies_, &Body::particle))
        {
            identify_clumps();
        }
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
        {
            throw std::invalid_argument("A body needs finite coordinates, nonnegative mass, and nonnegative radius.");
        }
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
        {
            return;
        }
        if (relative_to_ == id)
        {
            set_relative_to(0);
        }
        ++revision_;
        if (!clumps_.empty())
        {
            identify_clumps();
        }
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
        {
            return body->position;
        }
        if (const auto* clump = find_clump(relative_to_))
        {
            return clump->position;
        }
        return {};
    }

    void WorkspaceScene::set_relative_to(BodyId id)
    {
        relative_to_ = find(id) || find_clump(id) ? id : 0;
        for (auto& body : bodies_)
        {
            body.history.clear();
        }
        for (auto& clump : clumps_)
        {
            clump.history.clear();
        }
        former_trails_.clear();
    }

    void WorkspaceScene::set_method(std::size_t index)
    {
        if (index >= methods().size())
        {
            throw std::out_of_range("Unknown integrator");
        }
        method_ = index;
        next_dt_ = 0.0;
    }

    void WorkspaceScene::set_gravity_solver(GravitySolver solver, double opening_angle)
    {
        if (!math::nonnegative_finite(opening_angle))
        {
            throw std::invalid_argument("Opening angle must be finite and nonnegative.");
        }
        if (solver == gravity_solver() && opening_angle == this->opening_angle())
        {
            return;
        }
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

    BodyId WorkspaceScene::advance(double wall_seconds, BodyId inspected)
    {
        if (dt <= 0.0 || speed <= 0.0 || bodies_.empty())
        {
            credit_ = 0.0;
            return inspected;
        }

        const bool adaptive = methods()[method_].adaptive;
        const double initial_step = clumps_.empty() ? dt : std::min(dt, 0.02);
        const double suggested_step = adaptive && next_dt_ > 0.0 ? next_dt_ : initial_step;
        credit_ = std::min(credit_ + wall_seconds * speed,
                           credit_limit(initial_step, suggested_step, adaptive));
        const auto deadline = Clock::now() + std::chrono::milliseconds(8);
        const double start = time();
        for (int step_index = 0; step_index < 32; ++step_index)
        {
            const double suggested = adaptive && next_dt_ > 0.0 ? next_dt_ : initial_step;
            // Debris contacts still need the existing short step; ordinary adaptive
            // steps may grow, but cannot advance beyond the accumulated scene time.
            const double bounded = clumps_.empty() ? suggested : std::min(suggested, initial_step);
            const double minimum_credit = adaptive ? std::min(initial_step, bounded) : bounded;
            if (credit_ < minimum_credit || Clock::now() >= deadline)
            {
                break;
            }
            const double proposal = adaptive ? std::min(bounded, credit_) : bounded;
            if (merge_solids && bodies_.size() > 1)
            {
                inspected = merge_solid_contacts(inspected);
            }
            step(proposal);
            credit_ -= accepted_dt_;
        }
        if (time() == start)
        {
            return inspected;
        }
        if (!clumps_.empty())
        {
            identify_clumps();
        }
        record_history(inspected);
        return inspected;
    }

    BodyId WorkspaceScene::merge_solid_contacts(BodyId inspected)
    {
        std::vector<Collider::Particle> contacts;
        contacts.reserve(bodies_.size());
        for (const auto& body : bodies_)
        {
            const auto kind = body.gas ? Collider::Kind::Gas
                            : body.particle ? Collider::Kind::Debris : Collider::Kind::Solid;
            contacts.push_back({body.position.xyz(), body.velocity.xyz(), body.mass, body.radius, kind});
        }
        SolidBodyCollider{}.resolve(contacts);

        std::vector<std::size_t> absorbed;
        std::vector<std::size_t> updated;
        for (std::size_t i = 0; i < contacts.size(); ++i)
        {
            const auto& contact = contacts[i];
            const auto& body = bodies_[i];
            if (contact.merged_into)
            {
                absorbed.push_back(i);
            }
            else if (contact.mass != body.mass || contact.radius != body.radius)
            {
                const Point position {contact.position[0], contact.position[1], contact.position[2]};
                const Point velocity {contact.velocity[0], contact.velocity[1], contact.velocity[2]};
                if (!finite(position) || !finite(velocity) ||
                    !std::isfinite(contact.mass) || !std::isfinite(contact.radius))
                {
                    throw std::domain_error("Merged body state must be finite.");
                }
                updated.push_back(i);
            }
        }
        if (absorbed.empty())
        {
            return inspected;
        }

        for (const auto i : updated)
        {
            const auto& merged = contacts[i];
            system_.set_particle_state(bodies_[i].particle_id, merged.position, merged.velocity, merged.mass, merged.radius);
        }

        bool reference_changed = false;
        for (const auto i : absorbed)
        {
            const auto& body = bodies_[i];
            auto& survivor = bodies_[*contacts[i].merged_into];
            survivor.history.clear();
            if (inspected == body.id)
            {
                inspected = survivor.id;
            }
            if (relative_to_ == body.id || relative_to_ == survivor.id)
            {
                relative_to_ = survivor.id;
                reference_changed = true;
            }
            system_.erase(body.particle_id);
        }

        synchronize_bodies();
        next_dt_ = 0.0;
        if (reference_changed)
        {
            set_relative_to(relative_to_);
        }
        return inspected;
    }

    void WorkspaceScene::step(double proposal)
    {
        const auto result = system_.step(proposal, methods()[method_].solver);
        synchronize_bodies();
        accepted_dt_ = result.dt_used;
        next_dt_ = result.dt_next;
    }

    void WorkspaceScene::synchronize_bodies()
    {
        if (system_.size() != bodies_.size())
        {
            // Absorption removes slots from the System. Keep view history for surviving IDs.
            const auto live_ids = system_.particle_batch().ids();
            auto live = live_ids.begin();
            std::erase_if(bodies_, [&](const Body& body) {
                if (live == live_ids.end() || live->index != body.particle_id.index)
                {
                    return true;
                }
                ++live;
                return false;
            });
            ++revision_;
        }
        sample_bodies();
    }

    void WorkspaceScene::record_history(BodyId inspected)
    {
        if (!(time() > 0.0))
        {
            return;
        }
        const Point offset = trail_origin();
        for (auto& body : bodies_)
        {
            if (body.particle)
            {
                continue;
            }
            if (tracer_disk_ && body.mass == 0.0 && body.id != inspected)
            {
                body.history.clear();
                continue;
            }
            append_trail(body.history, body.position - offset);
        }
        for (auto& clump : clumps_)
        {
            append_trail(clump.history, clump.position - offset);
        }
    }

    void WorkspaceScene::identify_clumps()
    {
        std::vector<Body*> particles;
        std::vector<Debris::ClumpParticle> samples;
        for (auto& body : bodies_)
        {
            if (!body.particle)
            {
                continue;
            }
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
            {
                predecessors[index] = 0;
            }
            if (particle.clump)
            {
                const auto [entry, inserted] = descendants.try_emplace(particle.clump, index);
                if (!inserted && entry->second != index)
                {
                    entry->second = no_group;
                }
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
        {
            previous.emplace(clump.id, &clump);
        }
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
            {
                clump.id = next_id_++;
            }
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
            {
                continue;
            }
            if (former_trails_.size() == trail_length)
            {
                former_trails_.pop_front();
            }
            former_trails_.push_back(std::move(clump.history));
        }
        clumps_ = std::move(next);
        if (relative_to_ && !find(relative_to_) && !find_clump(relative_to_))
        {
            set_relative_to(0);
        }
        const Point offset = trail_origin();
        for (auto& clump : clumps_)
        {
            if (clump.history.empty())
            {
                append_trail(clump.history, clump.position - offset);
            }
        }
    }

    void OrbitPreview::clear()
    {
        samples_.clear();
        pending_samples_.clear();
        reference_.clear();
        system_.reset();
    }

    OrbitSample OrbitPreview::current_sample() const
    {
        const auto [x, y, z] = system_->position(candidate_);
        OrbitSample sample {{x, y, z}, system_->time()};
        for (const auto& [id, weight] : reference_)
        {
            const auto [rx, ry, rz] = system_->position(id);
            sample.position = sample.position - Point{rx, ry, rz} * weight;
        }
        return sample;
    }

    void OrbitPreview::keep_curve_samples(std::span<const OrbitSample> block)
    {
        if (block.size() < 2 || samples_.size() == max_preview_samples)
        {
            return;
        }

        // Split the chord where it deviates most from the sampled path in the canvas plane.
        const Point start = block.front().position;
        const Point chord = block.back().position - start;
        const double chord_squared = chord.x * chord.x + chord.y * chord.y;
        double max_error_squared = max_chord_error_ * max_chord_error_;
        std::size_t split = 0;
        for (std::size_t i = 1; i + 1 < block.size(); ++i)
        {
            const Point delta = block[i].position - start;
            const double along = chord_squared > 0.0
                ? std::clamp((delta.x * chord.x + delta.y * chord.y) / chord_squared, 0.0, 1.0)
                : 0.0;
            const Point error = delta - chord * along;
            const double error_squared = error.x * error.x + error.y * error.y;
            if (error_squared > max_error_squared)
            {
                split = i;
                max_error_squared = error_squared;
            }
        }
        if (split == 0)
        {
            samples_.push_back(block.back());
            return;
        }
        keep_curve_samples(block.first(split + 1));
        keep_curve_samples(block.subspan(split));
    }

    bool OrbitPreview::update(const WorkspaceScene& scene, Point origin, Point velocity, double mass, int step_budget,
                              int sample_interval, double max_chord_error)
    {
        if (scene.dt <= 0.0)
        {
            clear();
            return true;
        }
        sample_interval = std::clamp(sample_interval, 1, 100);
        const bool restart = !system_ || revision_ != scene.revision() || method_ != scene.method() ||
                             dt_ != scene.dt || scene_time_ != scene.time() || mass_ != mass ||
                             relative_to_ != scene.relative_to() || sample_interval_ != sample_interval ||
                             max_chord_error_ != max_chord_error ||
                             origin_.xyz() != origin.xyz() || velocity_.xyz() != velocity.xyz();
        if (restart)
        {
            clear();
            origin_ = origin;
            velocity_ = velocity;
            revision_ = scene.revision();
            method_ = scene.method();
            scene_time_ = scene.time();
            mass_ = mass;
            relative_to_ = scene.relative_to();
            next_dt_ = dt_ = scene.dt;
            sample_interval_ = sample_interval;
            max_chord_error_ = max_chord_error;
            system_.emplace(scene.gravity(), scene.system().speed_of_light());
            system_->set_gravity_solver(scene.gravity_solver());
            system_->set_barnes_hut_opening_angle(scene.opening_angle());
            system_->set_gravity_softening(scene.softening());
            candidate_ = system_->add({"Candidate", mass, 0.0, origin.xyz(), velocity.xyz()});
            const auto* clump = scene.find_clump(relative_to_);
            for (const auto& body : scene.bodies())
            {
                const bool is_reference = body.id == relative_to_;
                if (body.mass <= 0.0 && !is_reference)
                {
                    continue;
                }
                const auto id = system_->add({"Body", body.mass, body.radius, body.position.xyz(), body.velocity.xyz()});
                if (is_reference)
                {
                    reference_.push_back({id, 1.0});
                }
                else if (clump && body.clump == relative_to_)
                {
                    reference_.push_back({id, body.mass / clump->mass});
                }
            }
            const auto start = current_sample();
            stopped_ = !finite(start.position);
            if (!stopped_)
            {
                samples_.push_back(start);
                pending_samples_.push_back(start);
            }
        }

        const auto selected = methods()[method_];
        const auto deadline = Clock::now() + std::chrono::microseconds(7500);
        for (int step = 0; !stopped_ && step < step_budget && samples_.size() < max_preview_samples &&
             Clock::now() < deadline; ++step)
        {
            try
            {
                const double proposal = selected.adaptive ? next_dt_ : dt_;
                const auto result = system_->step(proposal, selected.solver);
                next_dt_ = result.dt_next;
                const auto sample = current_sample();
                if (!finite(sample.position))
                {
                    stopped_ = true;
                    break;
                }
                pending_samples_.push_back(sample);
                if (pending_samples_.size() > static_cast<std::size_t>(sample_interval_))
                {
                    keep_curve_samples(pending_samples_);
                    pending_samples_.front() = sample;
                    pending_samples_.resize(1);
                }
            }
            catch (const std::exception&)
            {
                stopped_ = true;
                break;
            }
        }
        if (stopped_)
        {
            keep_curve_samples(pending_samples_);
            pending_samples_.clear();
        }
        return restart;
    }
}
