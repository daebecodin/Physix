#include "particle.h"
#include <stdexcept>
#include <string>
#include <utility>

ParticleBatch::ParticleBatch(std::string name)
    : batchName_(std::move(name)) {}

    std::size_t ParticleBatch::batchSize() const {
        return masses_.size();
    }

ParticleId ParticleBatch::add(const ParticleInitialConditions& p)
{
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

    std::size_t slot = slotFor(pId);
    pos_arr[0] = x_.at(slot);
    pos_arr[1] = y_.at(slot);
    pos_arr[2] = z_.at(slot);

    return pos_arr;
}

std::array<double, 3> ParticleBatch::velocity(const ParticleId& pId) const
{
    std::array<double, 3> vel_arr {};

    std::size_t p_slot = slotFor(pId);

    vel_arr[0] = vx_.at(p_slot);
    vel_arr[1] = vy_.at(p_slot);
    vel_arr[2] = vz_.at(p_slot);
    return vel_arr;
}

void ParticleBatch::setState(const ParticleId& pId, const std::array<double, 3>& pos, const std::array<double, 3>& vel)
{
    const std::size_t p_slot = slotFor(pId);

    x_.at(p_slot) = pos[0];
    y_.at(p_slot) = (pos[1]);
    z_.at(p_slot) = (pos[2]);

    vx_.at(p_slot) = (vel[0]);
    vy_.at(p_slot) = (vel[1]);
    vz_.at(p_slot) = (vel[2]);

}

std::span<const double> ParticleBatch::masses() const
{
    return masses_;
}

std::span<const double> ParticleBatch::x() const
{
    return x_;
}

std::span<const double> ParticleBatch::y() const
{
    return y_;
}

std::span<const double> ParticleBatch::z() const
{
    return z_;
}

std::span<const double> ParticleBatch::vx() const
{
   return vx_; 
}

std::span<const double> ParticleBatch::vy() const
{
    return vy_;
}

std::span<const double> ParticleBatch:: vz() const
{
    return vz_;
}

std::size_t ParticleBatch::slotFor(const ParticleId& pId) const
{
    return batch_.at(pId.index);
}

void ParticleBatch::setState(std::span<const double> pos, std::span<const double> vel)
{
    const auto expected = 3 * batchSize();
     
    if (pos.size() != expected || vel.size() != expected)
    {
        throw std::invalid_argument("Invalid particle sizes");
    }
    else
    {
        for (std::size_t i = 0; i < batchSize(); ++i)
        {
            const std::size_t base = 3 * i;
            x_[i] = pos[base];
            y_[i] = pos[base + 1];
            z_[i] = pos[base + 2];

            vx_[i] = vel[base];
            vy_[i] = vel[base + 1];
            vz_[i] = vel[base + 2];
        }

    }

}



