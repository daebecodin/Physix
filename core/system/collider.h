#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>

namespace Physix
{
    /** @brief Resolves contact on a particle state supplied by the caller. */
    class Collider
    {
        public:
            enum class Kind { Solid, Debris, Gas };

            struct Particle
            {
                std::array<double, 3> position, velocity;
                double mass {}, radius {};
                Kind kind = Kind::Solid;
                std::optional<std::size_t> merged_into {};
            };

            virtual ~Collider() = default;
            virtual void resolve(std::span<Particle> particles) const = 0;
    };

    /** @brief Merges overlapping spheres while conserving mass, volume, and linear momentum. */
    class SolidBodyCollider final : public Collider
    {
        public:
            void resolve(std::span<Particle> particles) const override;
    };
}
