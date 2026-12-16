#include "particle.h"
#include <stdexcept>
#include <string>
#include <tuple>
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

    const auto& [x, y, z] = p.position;
    x_.push_back(x);
    y_.push_back(y);
    z_.push_back(z);

    const auto& [vx, vy, vz] = p.velocity;
    vx_.push_back(vx);
    vy_.push_back(vy);
    vz_.push_back(vz);

    masses_.push_back(p.mass);
    radii_.push_back(p.radius);

    const std::size_t id = next_particle_;
    batch_.emplace(id, index);
    ++next_particle_;

    return ParticleId{id};
}

std::optional<std::size_t> ParticleBatch::erase(ParticleId id)
{
    const auto found = batch_.find(id.index);
    if (found == batch_.end())
    {
        return std::nullopt;
    }

    const auto slot = found->second;
    const auto erase_field = [slot](auto& field) { field.erase(field.begin() + slot); };
    std::apply([&](auto&... fields) { (erase_field(fields), ...); },
               std::tie(names_, x_, y_, z_, vx_, vy_, vz_, masses_, radii_));
    batch_.erase(found);
    for (auto& entry : batch_)
    {
        if (entry.second > slot)
        {
            --entry.second;
        }
    }
    return slot;
}

double ParticleBatch::mass(const ParticleId& pId) const
{
    const std::size_t slot = slotFor(pId);
    return masses_.at(slot);
}

std::vector<ParticleId> ParticleBatch::ids() const
{
    std::vector<ParticleId> ids(batchSize());
    for (const auto& [id, slot] : batch_)
    {
        ids[slot] = ParticleId{id};
    }
    return ids;
}

std::array<double, 3> ParticleBatch::position(const ParticleId& pId) const
{
    std::array<double, 3> pos_arr {};
    auto& [x, y, z] = pos_arr;

    const std::size_t slot = slotFor(pId);
    x = x_.at(slot);
    y = y_.at(slot);
    z = z_.at(slot);

    return pos_arr;
}

std::array<double, 3> ParticleBatch::velocity(const ParticleId& pId) const
{
    std::array<double, 3> vel_arr {};
    auto& [vx, vy, vz] = vel_arr;

    const std::size_t p_slot = slotFor(pId);

    vx = vx_.at(p_slot);
    vy = vy_.at(p_slot);
    vz = vz_.at(p_slot);
    return vel_arr;
}

void ParticleBatch::setState(const ParticleId& pId, const std::array<double, 3>& pos, const std::array<double, 3>& vel)
{
    const std::size_t p_slot = slotFor(pId);

    const auto& [x, y, z] = pos;
    x_.at(p_slot) = (x);
    y_.at(p_slot) = (y);
    z_.at(p_slot) = (z);

    const auto& [vx, vy, vz] = vel;
    vx_.at(p_slot) = (vx);
    vy_.at(p_slot) = (vy);
    vz_.at(p_slot) = (vz);

}

void ParticleBatch::setState(ParticleId id, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                             double mass, double radius)
{
    const auto slot = slotFor(id);
    setState(id, pos, vel);
    masses_[slot] = mass;
    radii_[slot] = radius;
}

std::span<const double> ParticleBatch::masses() const
{
    return masses_;
}

std::span<const double> ParticleBatch::radii() const
{
    return radii_;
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

            const auto [x, y, z] = std::array { pos[base], pos[base + 1], pos[base + 2] };
            x_[i] = x;
            y_[i] = y;
            z_[i] = z;

            const auto [vx, vy, vz] = std::array { vel[base], vel[base + 1], vel[base + 2] };
            vx_[i] = vx;
            vy_[i] = vy;
            vz_[i] = vz;
        }

    }

}



