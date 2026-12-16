#pragma once

#include <array>
#include <cstdint>
#include <span>
#include <vector>

namespace Physix::Debris
{
    enum class Kind { Solid, Debris, Gas };

    struct ContactParticle
    {
        std::array<double, 3> previous_position, position, velocity;
        double mass {}, radius {};
        Kind kind = Kind::Solid;
    };

    /** @brief Resolves 3D debris contacts. A zero-mass debris result has been absorbed. */
    void resolve_contacts(std::span<ContactParticle> particles);

    struct ClumpParticle
    {
        std::array<double, 3> position, velocity;
        double mass {}, radius {};
        std::uint64_t previous_group {};
    };

    /** @brief Returns one group representative index per particle, including singletons. */
    std::vector<std::size_t> find_clumps(std::span<const ClumpParticle> particles, double gravity, double softening);
}
