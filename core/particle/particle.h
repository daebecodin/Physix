#pragma once

/*
 * Storage class owning state for all related particles
 *
 * Fields
 * 1. mass
 * 2. position
 * 3. velocity
 * 4. radius
 * 5. particle type
 * 6. primary body
 * 7. name
 *
 *
 * Functions
 * add()
 * - creating a particle from initial conditions
 *
 *
 */

#include <array>
#include <vector>
#include <string>

struct ParticleInitialConditions
{
    std::string name;
    double mass {};
    double radius {};
    std::array<double, 3> position;
    std::array<double, 3> velocity;

};

struct ParticleId
{
    // maybe a concrete size  from std
    std::size_t index {};
};

class ParticleBatch
{
    public:
        explicit ParticleBatch(std::string name);

        ParticleId add(const ParticleInitialConditions& p);
        std::size_t batchSize() const;

    private:
        std::string batchName_;
        std::vector<std::string> names_;
        // kv container for names and ids
        std::vector<double> x_, y_, z_;
        std::vector<double> vx_, vy_, vz_;
        std::vector<double> masses_;
        std::vector<double> radii_;
};
