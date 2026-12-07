#pragma once
#include <cstdio>
#include <format>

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
 * 8. batch
 *
 *
 * Functions
 * add()
 * - creating a particle from initial conditions
 *
 *
 */

#include <array>
#include <unordered_map>
#include <vector>
#include <string>
#include <map>

struct ParticleInitialConditions
{
    std::string name;
    double mass {};
    double radius {};
    std::array<double, 3> position {};
    std::array<double, 3> velocity {};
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

        double mass(const ParticleId& pId) const;

        std::array<double, 3> position(const ParticleId& pId) const;

        std::array<double, 3> velocity(const ParticleId& pId) const;

        void setState(const ParticleId& id, const std::array<double, 3>& pos, const std::array<double, 3>& vel);

        // set position
        // set velocity

        std::size_t batchSize() const;


    private:
        std::string batchName_;
        std::vector<std::string> names_;
        std::vector<double> x_, y_, z_;
        std::vector<double> vx_, vy_, vz_;
        std::vector<double> masses_;
        std::vector<double> radii_;
        std::unordered_map<std::size_t, std::size_t> batch_;
        std::size_t next_particle_;

};

inline void print(std::array<double, 3> vec)
{
    std::fputs(std::format("[{}, {}, {}]\n", vec[0], vec[1], vec[2]).c_str(), stdout);
}




