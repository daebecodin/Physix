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
