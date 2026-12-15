#pragma once

/**
 * @file
 * @brief Exact radius queries and Barnes–Hut gravity for 3D particle positions.
 */

#include <array>
#include <cstddef>
#include <memory>
#include <span>
#include <vector>

namespace math
{
    /** @brief Indexes a snapshot of particle positions for repeated spatial queries. */
    class Octree
    {
        public:
            /**
             * @brief Builds a spatial index that owns a copy of the supplied positions.
             * @param positions Packed XYZ triples in particle order.
             * @throws std::invalid_argument If the positions are nonfinite or have incomplete triples.
             */
            explicit Octree(std::span<const double> positions);
            ~Octree();

            /**
             * @brief Finds every indexed particle strictly inside a sphere.
             * @param center Finite XYZ coordinates of the query center.
             * @param radius Finite, nonnegative radius. A zero radius returns an empty vector.
             * @return Original particle indices in traversal order, including coincident
             * particles when the radius is positive.
             * @throws std::invalid_argument If the center or radius is invalid.
             */
            std::vector<std::size_t> query_radius(const std::array<double, 3>& center, double radius) const;

            /**
             * @brief Runs a radius query using a reusable buffer for the results.
             * @param center Finite XYZ coordinates of the query center.
             * @param radius Finite, nonnegative exclusive distance cutoff.
             * @param[out] matches Original particle indices in traversal order. Replaces previous results.
             * @throws std::invalid_argument If the center or radius is invalid.
             */
            void query_radius(const std::array<double, 3>& center, double radius,
                              std::vector<std::size_t>& matches) const;

        private:
            struct Index;
            std::unique_ptr<Index> index_;
    };

    /**
     * @brief Builds an octree and evaluates gravity at every particle position.
     * @param[in] positions Packed xyz triples from a single derivative evaluation.
     * @param[in] masses One finite, nonnegative mass per position. Zero-mass
     * particles receive acceleration and contribute no source mass.
     * @param[in] G Finite, nonnegative gravitational constant in the caller's units.
     * @param[out] accelerations Packed xyz acceleration triples in input order.
     * @param[in] openingAngle Finite, nonnegative limit on cell width divided by
     * distance to its center of mass. Zero evaluates individual sources.
     * @param[in] softening Finite, nonnegative softening length in the caller's units.
     * @pre The output span does not overlap either input span.
     * @throws std::invalid_argument If sizes or inputs are invalid, or if an
     * evaluated nonzero-mass source overlaps another particle with zero softening.
     * @throws std::overflow_error If the total source mass is unrepresentable.
     */
    void computeBarnesHutAccelerations(std::span<const double> positions,
                                      std::span<const double> masses, double G,
                                      std::span<double> accelerations,
                                      double openingAngle, double softening = 0.0);
}
