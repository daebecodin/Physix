#include "collider.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Physix
{
    namespace
    {
        using Vector = std::array<double, 3>;

        Vector difference(const Vector& to, const Vector& from)
        {
            return {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
        }

        double length(const Vector& value)
        {
            return std::hypot(value[0], value[1], value[2]);
        }

        void merge(Collider::Particle& survivor, const Collider::Particle& other)
        {
            const double mass = survivor.mass + other.mass;
            if (mass > 0.0)
            {
                const double fraction = other.mass / mass;
                for (std::size_t axis = 0; axis < survivor.position.size(); ++axis)
                {
                    survivor.position[axis] = std::lerp(survivor.position[axis], other.position[axis], fraction);
                    survivor.velocity[axis] = std::lerp(survivor.velocity[axis], other.velocity[axis], fraction);
                }
            }

            // Add volumes after scaling the radii to keep the cubes in range.
            const double larger = std::max(survivor.radius, other.radius);
            if (larger > 0.0)
            {
                const double ratio = std::min(survivor.radius, other.radius) / larger;
                survivor.radius = larger * std::cbrt(1.0 + ratio * ratio * ratio);
            }
            survivor.mass = mass;
        }

        bool touches(const Collider::Particle& a, const Collider::Particle& b)
        {
            return length(difference(a.position, b.position)) <= a.radius + b.radius;
        }
    }

    void SolidBodyCollider::resolve(std::span<Particle> particles) const
    {
        std::vector<std::size_t> massive_solids;
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            if (particles[i].kind == Kind::Solid && particles[i].mass > 0.0)
            {
                massive_solids.push_back(i);
            }
        }
        if (massive_solids.empty())
        {
            return;
        }

        std::vector<bool> resolved(particles.size());
        for (std::size_t i = 0; i < particles.size(); ++i)
        {
            auto& survivor = particles[i];
            if (survivor.kind != Kind::Solid || resolved[i])
            {
                continue;
            }

            // Keep the first participant as the survivor, like SIMple Gravity. A group needs
            // positive total mass to define its center of mass and merged velocity.
            if (survivor.mass == 0.0 && std::ranges::none_of(massive_solids, [&](std::size_t j) {
                    return !resolved[j] && touches(survivor, particles[j]);
                }))
            {
                continue;
            }

            // Test every contact against the original sphere so this pass does not expand the group.
            const auto initial = survivor;
            for (std::size_t j = 0; j < particles.size(); ++j)
            {
                auto& other = particles[j];
                if (j != i && other.kind == Kind::Solid && !resolved[j] && touches(initial, other))
                {
                    merge(survivor, other);
                    other.merged_into = i;
                    resolved[i] = resolved[j] = true;
                }
            }
        }
    }
}
