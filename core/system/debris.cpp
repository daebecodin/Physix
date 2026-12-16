#include "system/debris.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace Physix::Debris
{
    namespace
    {
        using Vector = std::array<double, 3>;

        Vector operator+(const Vector& a, const Vector& b)
        {
            return {a[0] + b[0], a[1] + b[1], a[2] + b[2]};
        }

        Vector operator-(const Vector& a, const Vector& b)
        {
            return {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
        }

        Vector operator*(const Vector& vector, double factor)
        {
            return {vector[0] * factor, vector[1] * factor, vector[2] * factor};
        }

        double dot(const Vector& a, const Vector& b)
        {
            return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
        }

        void absorb(ContactParticle& solid, ContactParticle& particle)
        {
            const double total = solid.mass + particle.mass;
            const double fraction = particle.mass / total;
            solid.position = solid.position + (particle.position - solid.position) * fraction;
            solid.velocity = solid.velocity + (particle.velocity - solid.velocity) * fraction;
            const double ratio = particle.radius / solid.radius;
            solid.radius *= std::cbrt(1.0 + ratio * ratio * ratio);
            solid.mass = total;
            particle.mass = 0.0;
        }

        void bounce(ContactParticle& a, ContactParticle& b)
        {
            const Vector delta = b.position - a.position;
            const double reach = a.radius + b.radius;
            const double distance_squared = dot(delta, delta);
            if (distance_squared >= reach * reach)
            {
                return;
            }

            const double distance = std::sqrt(distance_squared);
            const Vector relative_velocity = b.velocity - a.velocity;
            const double relative_speed = std::sqrt(dot(relative_velocity, relative_velocity));
            Vector normal {1.0, 0.0, 0.0};
            if (distance > 0.0)
            {
                normal = delta * (1.0 / distance);
            }
            else if (relative_speed > 0.0)
            {
                normal = relative_velocity * (-1.0 / relative_speed);
            }
            const double total = a.mass + b.mass;
            const double a_fraction = a.mass / total, b_fraction = b.mass / total;
            const double penetration = reach - distance;
            a.position = a.position - normal * (penetration * b_fraction);
            b.position = b.position + normal * (penetration * a_fraction);
            const double closing_speed = dot(relative_velocity, normal);
            if (closing_speed < 0.0)
            {
                constexpr double restitution = 0.15;
                const double change = -(1.0 + restitution) * closing_speed;
                a.velocity = a.velocity - normal * (change * b_fraction);
                b.velocity = b.velocity + normal * (change * a_fraction);
            }
        }
    }

    void resolve_contacts(std::span<ContactParticle> particles)
    {
        for (auto& particle : particles)
        {
            if (particle.kind != Kind::Debris)
            {
                continue;
            }
            for (auto& solid : particles)
            {
                if (solid.kind != Kind::Solid || solid.mass == 0.0 || solid.radius == 0.0)
                {
                    continue;
                }
                // Check the relative segment so a fast particle can hit between accepted positions.
                const Vector begin = particle.previous_position - solid.previous_position;
                const Vector end = particle.position - solid.position;
                const Vector travel = end - begin;
                const double motion = dot(travel, travel);
                const double fraction = motion > 0.0 ? std::clamp(-dot(begin, travel) / motion, 0.0, 1.0) : 0.0;
                const Vector closest = begin + travel * fraction;
                const double reach = particle.radius + solid.radius;
                if (dot(closest, closest) <= reach * reach)
                {
                    absorb(solid, particle);
                    break;
                }
            }
        }

        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            auto& a = particles[i];
            if (a.kind != Kind::Debris || a.mass == 0.0)
            {
                continue;
            }
            for (auto& b : particles.subspan(i + 1))
            {
                if (b.kind == Kind::Debris && b.mass > 0.0)
                {
                    bounce(a, b);
                }
            }
        }
    }

    std::vector<std::size_t> find_clumps(std::span<const ClumpParticle> particles, double gravity, double softening)
    {
        std::vector<std::size_t> parent(particles.size());
        std::iota(parent.begin(), parent.end(), 0);
        const auto root = [&](std::size_t i) {
            while (i != parent[i])
            {
                parent[i] = parent[parent[i]];
                i = parent[i];
            }
            return i;
        };

        // A wider link for previous group members avoids flicker from small gaps at contacts.
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            const auto& a = particles[i];
            for (std::size_t j = i + 1; j < particles.size(); ++j)
            {
                const auto& b = particles[j];
                const double factor = a.previous_group != 0 && a.previous_group == b.previous_group ? 1.6 : 1.25;
                const double link_distance = factor * (a.radius + b.radius);
                const Vector delta = a.position - b.position;
                const double distance_squared = dot(delta, delta);
                if (distance_squared > link_distance * link_distance)
                {
                    continue;
                }
                const double escape_squared = 2.0 * gravity * (a.mass + b.mass) /
                                              std::sqrt(distance_squared + softening * softening);
                const Vector velocity = a.velocity - b.velocity;
                if (dot(velocity, velocity) <= escape_squared)
                {
                    parent[root(j)] = root(i);
                }
            }
        }
        for (std::size_t i = 0; i < parent.size(); ++i)
        {
            parent[i] = root(i);
        }
        return parent;
    }
}
