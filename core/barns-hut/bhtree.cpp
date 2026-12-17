/**
 * @file
 * @brief Octree construction and walks for exact radius queries and Barnes–Hut gravity.
 */

#include "bhtree.h"
#include "math/numerical.h"
#include "math/gravity_detail.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

namespace math
{
    namespace
    {
        using Position = std::array<double, 3>;

        constexpr std::size_t dimensions = 3;
        constexpr std::size_t octantCount = 1 << dimensions;
        constexpr std::size_t leafCapacity = 8;
        constexpr std::size_t maxDepth = 48;

        using OctantSources = std::array<std::span<std::size_t>, octantCount>;

        /** @brief Reads one packed XYZ triple at its original input index. */
        Position positionAt(std::span<const double> positions, std::size_t index)
        {
            const std::size_t offset = dimensions * index;
            return {positions[offset], positions[offset + 1], positions[offset + 2]};
        }

        /** @brief Axis-aligned bounds of the actual source positions inside a node. */
        struct Bounds
        {
            Position minimum;
            Position maximum;

            /** @brief Expands the bounds to include an entire child. */
            void include(const Bounds& child)
            {
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    minimum[axis] = std::min(minimum[axis], child.minimum[axis]);
                    maximum[axis] = std::max(maximum[axis], child.maximum[axis]);
                }
            }

            /**
             * @brief Checks whether a sphere can reach any point inside these bounds.
             * @param center Query sphere center.
             * @param radius Query sphere radius.
             * @return True if the closest point in the bounds is at most radius away.
             */
            bool reaches(const Position& center, double radius) const
            {
                Position offset{};
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    // Clamp to the closest point of the box on each axis.
                    const double closest = std::clamp(center[axis], minimum[axis], maximum[axis]);
                    offset[axis] = closest - center[axis];
                }
                const auto& [dx, dy, dz] = offset;
                return std::hypot(dx, dy, dz) <= radius;
            }
        };

        /**
         * @brief Computes tight bounds for a nonempty set of source indices.
         * @param positions Packed XYZ coordinates of the indexed points.
         * @param sources Original indices of the enclosed points.
         * @return Componentwise minimum and maximum coordinates.
         */
        Bounds boundsOf(std::span<const double> positions, std::span<const std::size_t> sources)
        {
            const auto first = positionAt(positions, sources.front());
            Bounds bounds{first, first};
            for (const std::size_t index : sources.subspan(1))
            {
                const auto position = positionAt(positions, index);
                bounds.include({position, position});
            }
            return bounds;
        }

        /** @brief Records whether the traversal must open the target's cell. */
        enum class TargetLocation
        {
            Inside,
            Outside
        };

        /** @brief Center and half-width of an octree cell. */
        struct Cube
        {
            Position center{};
            double halfWidth{};

            constexpr Cube child(std::size_t octant) const
            {
                const double offset = halfWidth / 2.0;
                Cube result{center, offset};
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    const bool upperHalf = (octant & (1 << axis)) != 0;
                    result.center[axis] += upperHalf ? offset : -offset;
                }
                return result;
            }

            bool contains(const Position& position) const
            {
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    if (std::abs(position[axis] - center[axis]) > halfWidth)
                    {
                        return false;
                    }
                }
                return true;
            }
        };

        Cube enclosingCube(const Bounds& bounds);

        /** @brief Stops subdividing at the leaf capacity or the representable depth limit. */
        bool isLeaf(const Cube& cube, std::size_t sourceCount, std::size_t depth)
        {
            return sourceCount <= leafCapacity || depth == maxDepth || cube.halfWidth / 2.0 == 0.0;
        }

        /** @brief A cell's total mass and mass-weighted center. */
        struct MassDistribution
        {
            double mass{};
            Position center{};

            void add(double sourceMass, const Position& sourceCenter)
            {
                const double totalMass = mass + sourceMass;
                if (!std::isfinite(totalMass))
                {
                    throw std::overflow_error("Barnes–Hut source mass overflow.");
                }

                const double weight = sourceMass / totalMass;
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    center[axis] = std::lerp(center[axis], sourceCenter[axis], weight);
                }

                mass = totalMass;
            }
        };

        /** @brief Stores either children or a span of source indices in a leaf. */
        struct Node
        {
            Cube cube;
            MassDistribution distribution;
            std::span<const std::size_t> sources;
            std::array<std::unique_ptr<Node>, octantCount> children;
        };

        /** @brief Builds and walks the tree for one set of trial positions. */
        class BarnesHutTree
        {
            public:
                BarnesHutTree(std::span<const double> positions, std::span<const double> masses,
                              double G, double openingAngle, double softeningSquared);

                Position accelerationAt(std::size_t targetIndex) const;

            private:
                std::unique_ptr<Node> buildNode(const Cube& cube, std::span<std::size_t> sources,
                                                std::size_t depth) const;
                bool canApproximate(const Node& node, const Position& target) const;
                void accumulateAcceleration(const Node& node, std::size_t targetIndex,
                                            const Position& target, TargetLocation location,
                                            Position& acceleration) const;
                void addAcceleration(const Position& target, const Position& source,
                                     double sourceMass, Position& acceleration) const;

                std::span<const double> positions_;
                std::span<const double> masses_;
                double G_;
                double openingAngle_;
                double softeningSquared_;
                std::vector<std::size_t> sources_;
                std::unique_ptr<Node> root_;
        };

        BarnesHutTree::BarnesHutTree(std::span<const double> positions,
                                     std::span<const double> masses, double G,
                                     double openingAngle, double softeningSquared)
            : positions_(positions), masses_(masses), G_(G), openingAngle_(openingAngle),
              softeningSquared_(softeningSquared)
        {
            sources_.reserve(masses_.size());
            for (std::size_t index = 0; index < masses_.size(); ++index)
            {
                const auto position = positionAt(positions_, index);
                if (!std::ranges::all_of(position, [](double value) { return std::isfinite(value); }))
                {
                    throw std::invalid_argument("Barnes–Hut positions must be finite.");
                }

                const double mass = masses_[index];
                if (!math::nonnegative_finite(mass))
                {
                    throw std::invalid_argument("Barnes–Hut masses must be finite and nonnegative.");
                }

                if (mass > 0.0)
                {
                    sources_.push_back(index);
                }
            }

            if (!sources_.empty())
            {
                root_ = buildNode(enclosingCube(boundsOf(positions_, sources_)), sources_, 0);
            }
        }

        /** @brief Encloses the source bounds in a cube for octant partitioning. */
        Cube enclosingCube(const Bounds& bounds)
        {
            const auto& [minimum, maximum] = bounds;
            Cube cube;
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                const double center = std::midpoint(minimum[axis], maximum[axis]);
                cube.center[axis] = center;
                cube.halfWidth = std::max({cube.halfWidth, center - minimum[axis],
                                           maximum[axis] - center});
            }
            return cube;
        }

        /** @brief Encodes the upper halves of x, y, and z in bits 0, 1, and 2. */
        constexpr std::size_t octantAt(const Position& position, const Position& center)
        {
            std::size_t octant = 0;
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                if (position[axis] >= center[axis])
                {
                    octant |= 1 << axis;
                }
            }
            return octant;
        }

        static_assert(octantAt({1.0, -1.0, 1.0}, {}) == 0b101);
        static_assert(octantAt({}, {}) == 0b111);
        static_assert(Cube{{}, 2.0}.child(0b101).center == Position{1.0, -1.0, 1.0});

        /** @brief Partitions the shared source indices in place, once per axis. */
        OctantSources splitOctants(std::span<const double> positions,
                                  std::span<std::size_t> sources, const Position& center)
        {
            OctantSources octants{};
            octants[0] = sources;
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                const std::size_t upperBit = 1 << axis;
                for (std::size_t octant = 0; octant < upperBit; ++octant)
                {
                    const auto group = octants[octant];
                    if (group.empty())
                    {
                        continue;
                    }

                    const auto upper = std::ranges::partition(group, [&](std::size_t index)
                    {
                        return positions[dimensions * index + axis] < center[axis];
                    });
                    const auto lowerCount = static_cast<std::size_t>(upper.begin() - group.begin());
                    octants[octant] = group.first(lowerCount);
                    octants[octant | upperBit] = group.subspan(lowerCount);
                }
            }
            return octants;
        }

        /** @brief Builds children first, then combines their mass distributions. */
        std::unique_ptr<Node> BarnesHutTree::buildNode(const Cube& cube,
                                                      std::span<std::size_t> sources,
                                                      std::size_t depth) const
        {
            auto node = std::make_unique<Node>();
            node->cube = cube;

            // Keep coincident and tightly clustered sources in a leaf if subdivision runs out.
            if (isLeaf(cube, sources.size(), depth))
            {
                node->sources = sources;
                for (const auto index : sources)
                {
                    node->distribution.add(masses_[index], positionAt(positions_, index));
                }
                return node;
            }

            const auto octants = splitOctants(positions_, sources, cube.center);
            for (std::size_t octant = 0; octant < octantCount; ++octant)
            {
                if (octants[octant].empty())
                {
                    continue;
                }

                auto child = buildNode(cube.child(octant), octants[octant], depth + 1);
                const auto& [mass, center] = child->distribution;
                node->distribution.add(mass, center);
                node->children[octant] = std::move(child);
            }
            return node;
        }

        bool BarnesHutTree::canApproximate(const Node& node, const Position& target) const
        {
            const auto& [cx, cy, cz] = node.distribution.center;
            const auto& [tx, ty, tz] = target;

            const double distance = std::sqrt(squaredMagnitude(
                cx - tx, cy - ty, cz - tz));
            return distance > 0.0 && node.cube.halfWidth / distance < openingAngle_ / 2.0;
        }

        void BarnesHutTree::addAcceleration(const Position& target, const Position& source,
                                            double sourceMass, Position& acceleration) const
        {
            const auto value = pointMassAcceleration(target, source, G_ * sourceMass, softeningSquared_);
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                acceleration[axis] += value[axis];
            }
        }

        /** @brief Uses direct gravity in leaves and opens cells containing the target. */
        void BarnesHutTree::accumulateAcceleration(const Node& node, std::size_t targetIndex,
                                                    const Position& target, TargetLocation location,
                                                    Position& acceleration) const
        {
            if (!node.sources.empty())
            {
                for (const auto sourceIndex : node.sources)
                {
                    if (sourceIndex != targetIndex)
                    {
                        addAcceleration(target, positionAt(positions_, sourceIndex), masses_[sourceIndex], acceleration);
                    }
                }
                return;
            }

            if (location == TargetLocation::Outside && canApproximate(node, target))
            {
                const auto& [mass, center] = node.distribution;
                addAcceleration(target, center, mass, acceleration);
                return;
            }

            const auto targetOctant = octantAt(target, node.cube.center);
            for (std::size_t octant = 0; octant < octantCount; ++octant)
            {
                if (!node.children[octant])
                {
                    continue;
                }

                const auto childLocation = location == TargetLocation::Inside && octant == targetOctant
                    ? TargetLocation::Inside : TargetLocation::Outside;
                accumulateAcceleration(*node.children[octant], targetIndex, target, childLocation, acceleration);
            }
        }

        Position BarnesHutTree::accelerationAt(std::size_t targetIndex) const
        {
            Position acceleration{};
            if (root_)
            {
                const auto target = positionAt(positions_, targetIndex);
                const auto location = root_->cube.contains(target)
                    ? TargetLocation::Inside : TargetLocation::Outside;
                accumulateAcceleration(*root_, targetIndex, target, location, acceleration);
            }
            return acceleration;
        }

        /** @brief Spatial query node with tight bounds and no gravitational data. */
        struct RadiusNode
        {
            Bounds bounds{};
            std::span<const std::size_t> sources;
            std::array<std::unique_ptr<RadiusNode>, octantCount> children;
        };

        /**
         * @brief Builds query nodes using the same octant partitioning as gravity.
         * @param positions Packed XYZ coordinates for all indexed points.
         * @param cube Cell used to partition the contents into octants.
         * @param sources Nonempty span of original point indices to partition in place.
         * @param depth Current subdivision depth, measured from the root.
         * @return Node whose query bounds enclose all its points.
         */
        std::unique_ptr<RadiusNode> buildRadiusNode(std::span<const double> positions, const Cube& cube,
                                                    std::span<std::size_t> sources, std::size_t depth)
        {
            auto node = std::make_unique<RadiusNode>();
            if (isLeaf(cube, sources.size(), depth))
            {
                node->bounds = boundsOf(positions, sources);
                node->sources = sources;
                return node;
            }

            // Use actual point bounds rather than rounded child cube boundaries for pruning.
            const auto first = positionAt(positions, sources.front());
            node->bounds = {first, first};
            const auto octants = splitOctants(positions, sources, cube.center);
            for (std::size_t octant = 0; octant < octantCount; ++octant)
            {
                if (octants[octant].empty())
                {
                    continue;
                }

                auto child = buildRadiusNode(positions, cube.child(octant), octants[octant], depth + 1);
                node->bounds.include(child->bounds);
                node->children[octant] = std::move(child);
            }
            return node;
        }

        /**
         * @brief Walks intersecting nodes and measures exact distances at the leaves.
         * @param node Current node in the query tree.
         * @param positions Packed XYZ coordinates for all indexed points.
         * @param center Center of the query sphere.
         * @param radius Exclusive distance cutoff.
         * @param matches Output indices to append.
         */
        void collectWithinRadius(const RadiusNode& node, std::span<const double> positions,
                                 const Position& center, double radius, std::vector<std::size_t>& matches)
        {
            if (!node.bounds.reaches(center, radius))
            {
                return;
            }

            // A box intersection only makes the points candidates. Test each leaf distance.
            const auto& [cx, cy, cz] = center;
            for (const std::size_t index : node.sources)
            {
                const auto [x, y, z] = positionAt(positions, index);
                if (std::hypot(x - cx, y - cy, z - cz) < radius)
                {
                    matches.push_back(index);
                }
            }

            for (const auto& child : node.children)
            {
                if (child)
                {
                    collectWithinRadius(*child, positions, center, radius, matches);
                }
            }
        }
    }

    /** @brief Owns the position snapshot and the index storage borrowed by the leaves. */
    struct Octree::Index
    {
        explicit Index(std::span<const double> input)
            : positions(input.begin(), input.end()), sources(input.size() / dimensions)
        {
            // Index all positions. Callers can supply gas positions alone for an SPH query.
            std::iota(sources.begin(), sources.end(), std::size_t{0});
            if (!sources.empty())
            {
                root = buildRadiusNode(positions, enclosingCube(boundsOf(positions, sources)), sources, 0);
            }
        }

        std::vector<double> positions;
        std::vector<std::size_t> sources;
        std::unique_ptr<RadiusNode> root;
    };

    Octree::Octree(std::span<const double> positions)
    {
        if (positions.size() % dimensions != 0 ||
            !std::ranges::all_of(positions, [](double value) { return std::isfinite(value); }))
        {
            throw std::invalid_argument("Octree positions must be finite XYZ triples.");
        }

        index_ = std::make_unique<Index>(positions);
    }

    Octree::~Octree() = default;

    std::vector<std::size_t> Octree::query_radius(const std::array<double, 3>& center, double radius) const
    {
        std::vector<std::size_t> matches;
        query_radius(center, radius, matches);
        return matches;
    }

    void Octree::query_radius(const std::array<double, 3>& center, double radius,
                              std::vector<std::size_t>& matches) const
    {
        if (!math::nonnegative_finite(radius) ||
            !std::ranges::all_of(center, [](double coordinate) { return std::isfinite(coordinate); }))
        {
            throw std::invalid_argument("Octree radius queries require a finite center and a finite nonnegative radius.");
        }

        // Keep the allocation available for the next query.
        matches.clear();
        if (index_->root && radius > 0.0)
        {
            collectWithinRadius(*index_->root, index_->positions, center, radius, matches);
        }
    }

    void computeBarnesHutAccelerations(std::span<const double> positions,
                                      std::span<const double> masses, double G,
                                      std::span<double> accelerations,
                                      double openingAngle, double softening)
    {
        if (positions.size() % dimensions != 0 || masses.size() != positions.size() / dimensions ||
            accelerations.size() != positions.size())
        {
            throw std::invalid_argument("Invalid Barnes–Hut buffer sizes.");
        }

        if (!math::nonnegative_finite(G))
        {
            throw std::invalid_argument("Barnes–Hut gravity must be finite and nonnegative.");
        }

        if (!math::nonnegative_finite(openingAngle))
        {
            throw std::invalid_argument("Barnes–Hut opening angle must be finite and nonnegative.");
        }

        const double softeningSquared = checkedSofteningSquared(softening);
        const BarnesHutTree tree(positions, masses, G, openingAngle, softeningSquared);
        for (std::size_t index = 0; index < masses.size(); ++index)
        {
            const auto value = tree.accelerationAt(index);
            std::ranges::copy(value, accelerations.subspan(dimensions * index, dimensions).begin());
        }
    }
}
