#include "particle.h"
#include <string>
#include <utility>

ParticleBatch::ParticleBatch(std::string name)
    : batchName_(std::move(name)) {}

    std::size_t ParticleBatch::batchSize() const {
        return masses_.size();
    }

/* 
 * when adding a particle,
 * the current size of the batch is reserved as its index
 *
 * we append one value to each field array
 * then the function returns the index at which the particle is to be placed
 *
 * every vector must have the same size once an array particle is added
 */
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

    return ParticleId{index};
}

/*
 * returns the mass of a single particle
 * given its index
 */
double ParticleBatch::mass(const ParticleId& pId) const
{
    return masses_.at(pId.index);
}

/*
 * returns an array of the position components of a single particle
 * given its index
 */
std::array<double, 3> ParticleBatch::position(const ParticleId& pId) const
{
    std::array<double, 3> pos_arr {};
    pos_arr[0] = x_.at(pId.index);
    pos_arr[1] = y_.at(pId.index);
    pos_arr[2] = z_.at(pId.index);

    return pos_arr;
}

/*
 * returns an array of the velocity components of a single particle
 * given its index
 */
std::array<double, 3> ParticleBatch::velocity(const ParticleId& pId) const
{
    std::array<double, 3> vel_arr {};

    vel_arr[0] = vx_.at(pId.index);
    vel_arr[1] = vy_.at(pId.index);
    vel_arr[2] = vz_.at(pId.index);
    return vel_arr;
}

/*
 * updates the state of a single particle in the batch
 * the particles is selected by its index and supplied by the pos and vel arrays
 */
void ParticleBatch::setState(const ParticleId& id, const std::array<double, 3>& pos, const std::array<double, 3>& vel)
{
    const std::size_t idx = id.index;

    // write to position vector
    x_.at(idx) = pos[0];
    y_.at(idx) = (pos[1]);
    z_.at(idx) = (pos[2]);

    // write to velocity vector
    vx_.at(idx) = (vel[0]);
    vy_.at(idx) = (vel[1]);
    vz_.at(idx) = (vel[2]);


}



