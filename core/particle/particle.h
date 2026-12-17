#pragma once

/**
 * @file
 * @brief Particle initialization data, IDs, and batch access.
 */

#include <cstdio>
#include <format>

#include <array>
#include <unordered_map>
#include <vector>
#include <string>
#include <span>
#include <map>
#include <optional>

/** @brief Initial properties used to create a particle.
 *
 * */
struct ParticleInitialConditions
{
    std::string name;
    double mass {};
    double radius {};
    std::array<double, 3> position {};
    std::array<double, 3> velocity {};
};

/** @brief Identifies a particle within its batch. */
struct ParticleId
{
    /// ID value issued by the batch.
    std::size_t index {};
};

/**
 * @brief Owns the state of a batch of particles.
 * @details Each particle's fields are stored at the same slot across the vectors.
 * Coordinate and mass views borrow these vectors. Reacquire the views after add().
 */
class ParticleBatch
{
    public:
        /**
         * @brief Creates an empty particle batch.
         * @param name Name of the batch.
         */
        explicit ParticleBatch(std::string name);

        /**
         * @brief Adds a particle to the batch.
         * @details Appends each field at the new storage slot and registers that slot
         * under the next particle ID.
         * @param p Initial conditions for the new particle.
         * @return The ID assigned to the particle within this batch.
         */
        ParticleId add(const ParticleInitialConditions& p);

        /** @brief Removes a particle and returns its former storage slot, if found. */
        std::optional<std::size_t> erase(ParticleId id);

        /** @brief Copies stable particle IDs in storage-slot order. */
        std::vector<ParticleId> ids() const;

        /**
         * @brief Reads a particle's mass.
         * @param pId ID of the particle to read.
         * @return The mass supplied when the particle was added.
         * @throws std::out_of_range If the ID is unknown.
         */
        double mass(const ParticleId& pId) const;

        /**
         * @brief Reads a particle's current position.
         * @param pId ID of the particle to read.
         * @return The x, y, and z coordinates, in that order.
         * @throws std::out_of_range If the ID is unknown.
         */
        std::array<double, 3> position(const ParticleId& pId) const;

        /**
         * @brief Reads a particle's current velocity.
         * @param pId ID of the particle to read.
         * @return The x, y, and z velocity components, in that order.
         * @throws std::out_of_range If the ID is unknown.
         */
        std::array<double, 3> velocity(const ParticleId& pId) const;

        /**
         * @brief Updates an existing particle's position and velocity.
         * @param id ID of the particle to update.
         * @param pos New x, y, and z coordinates.
         * @param vel New x, y, and z velocity components.
         * @throws std::out_of_range If the ID is out of range.
         */
        void setState(const ParticleId& id, const std::array<double, 3>& pos, const std::array<double, 3>& vel);

        /** @brief Updates a particle's mechanical state without changing its ID or name. */
        void setState(ParticleId id, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                      double mass, double radius);

        // set position
        // set velocity

        /**
         * @brief Reports the size of the batch.
         * @return The number of stored particles, or zero for an empty batch.
         */
        std::size_t batchSize() const;

        /**
         * @brief Borrows the stored particle masses.
         * @return A read-only view of the masses in storage-slot order.
         */
        std::span<const double> masses() const;

        /** @brief Borrows the stored radii in storage-slot order. */
        std::span<const double> radii() const;

        /**
         * @brief Borrows the x coordinates of all particles.
         * @return A read-only view in storage-slot order.
         */
        std::span<const double> x() const;

        /** @brief Particle names in the same slot order as positions and masses. */
        std::span<const std::string> names() const { return names_; }

        /**
         * @brief Borrows the y coordinates of all particles.
         * @return A read-only view in storage-slot order.
         */
        std::span<const double> y() const;

        /**
         * @brief Borrows the z coordinates of all particles.
         * @return A read-only view in storage-slot order.
         */
        std::span<const double> z() const;

        /*
         * 
         */
        std::span<const double> vx() const;

        /*
         * 
         */
        std::span<const double> vy() const;

        /*
         * 
         */
        std::span<const double> vz() const;


        /*
         * 
         */
        void setState(std::span<const double>, std::span<const double>);



    private:
        template <class> friend class System;

        std::string batchName_;
        std::vector<std::string> names_;
        std::vector<double> x_, y_, z_;
        std::vector<double> vx_, vy_, vz_;
        std::vector<double> masses_;
        std::vector<double> radii_;
        std::unordered_map<std::size_t, std::size_t> batch_;
        std::size_t next_particle_ {};

        /**
         * @brief Looks up a particle's storage slot by ID.
         * @param pId ID of the particle to look up.
         * @return The index of the particle's entries in the field vectors.
         * @throws std::out_of_range If the ID is unknown.
         */
        std::size_t slotFor(const ParticleId& pId) const;

};

/**
 * @brief Prints a three-component vector to standard output.
 * @param vec Components to print in x, y, z order.
 */
inline void print(std::array<double, 3> vec)
{
    const auto& [x, y, z] = vec;
    std::fputs(std::format("[{}, {}, {}]\n", x, y, z).c_str(), stdout);
}




