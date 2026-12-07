/**
 * @file
 * @brief Particle batch storage, insertion, and ID lookup.
 */

#include "particle.h"
#include <string>
#include <utility>

ParticleBatch::ParticleBatch(std::string name)
    : batchName_(std::move(name)) {}

    std::size_t ParticleBatch::batchSize() const {
        return masses_.size();
    }

ParticleId ParticleBatch::add(const ParticleInitialConditions& p)
{
    // Appending places each field of the new particle at this slot.
    const std::size_t index = masses_.size();

    names_.push_back(p.name); 

    x_.push_back(p.position[0]);
    y_.push_back(p.position[1]);
    z_.push_back(p.position[2]);

    vx_.push_back(p.velocity[0]);
    vy_.push_back(p.velocity[1]);
    vz_.push_back(p.velocity[2]);

    masses_.push_back(p.mass);
    radii_.push_back(p.radius);

    const std::size_t id = next_particle_;
    // Register the ID against the slot where the particle's fields are stored.
    batch_.emplace(id, index);
    ++next_particle_;

    return ParticleId{id};
}

double ParticleBatch::mass(const ParticleId& pId) const
{
    const std::size_t slot = slotFor(pId);
    return masses_.at(slot);
}

std::array<double, 3> ParticleBatch::position(const ParticleId& pId) const
{
    std::array<double, 3> pos_arr {};
    pos_arr[0] = x_.at(pId.index);
    pos_arr[1] = y_.at(pId.index);
    pos_arr[2] = z_.at(pId.index);

    return pos_arr;
}

std::array<double, 3> ParticleBatch::velocity(const ParticleId& pId) const
{
    std::array<double, 3> vel_arr {};

    vel_arr[0] = vx_.at(pId.index);
    vel_arr[1] = vy_.at(pId.index);
    vel_arr[2] = vz_.at(pId.index);
    return vel_arr;
}

void ParticleBatch::setState(const ParticleId& id, const std::array<double, 3>& pos, const std::array<double, 3>& vel)
{
    const std::size_t idx = id.index;

    // Write the position components.
    x_.at(idx) = pos[0];
    y_.at(idx) = (pos[1]);
    z_.at(idx) = (pos[2]);

    // Write the velocity components.
    vx_.at(idx) = (vel[0]);
    vy_.at(idx) = (vel[1]);
    vz_.at(idx) = (vel[2]);

}

std::size_t ParticleBatch::slotFor(const ParticleId& pId) const
{
    return batch_.at(pId.index);


}



