#include "bhtree.h"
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

            Cube child(std::size_t octant) const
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
                        return false;
                }
                return true;
            }
        };

        /** @brief A cell's total mass and mass-weighted center. */
        struct MassDistribution
        {
            double mass{};
            Position center{};

            void add(double sourceMass, const Position& sourceCenter)
            {
                const double totalMass = mass + sourceMass;
                if (!std::isfinite(totalMass))
                    throw std::overflow_error("Barnes–Hut source mass overflow.");

                const double weight = sourceMass / totalMass;
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                    center[axis] = std::lerp(center[axis], sourceCenter[axis], weight);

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
                using OctantSources = std::array<std::span<std::size_t>, octantCount>;

                Position positionAt(std::size_t index) const;
                Cube rootCube() const;
                OctantSources splitOctants(std::span<std::size_t> sources,
                                           const Position& center) const;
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
                const auto position = positionAt(index);
                if (!std::ranges::all_of(position, [](double value) { return std::isfinite(value); }))
                    throw std::invalid_argument("Barnes–Hut positions must be finite.");

                const double mass = masses_[index];
                if (!std::isfinite(mass) || mass < 0.0)
                    throw std::invalid_argument("Barnes–Hut masses must be finite and nonnegative.");

                if (mass > 0.0)
                    sources_.push_back(index);
            }

            if (!sources_.empty())
                root_ = buildNode(rootCube(), sources_, 0);
        }

        Position BarnesHutTree::positionAt(std::size_t index) const
        {
            const std::size_t offset = dimensions * index;
            return {positions_[offset], positions_[offset + 1], positions_[offset + 2]};
        }

        /** @brief Encloses the source positions in a cube. */
        Cube BarnesHutTree::rootCube() const
        {
            Position minimum = positionAt(sources_.front());
            Position maximum = minimum;
            for (const std::size_t index : sources_)
            {
                const auto position = positionAt(index);
                for (std::size_t axis = 0; axis < dimensions; ++axis)
                {
                    minimum[axis] = std::min(minimum[axis], position[axis]);
                    maximum[axis] = std::max(maximum[axis], position[axis]);
                }
            }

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
        std::size_t octantAt(const Position& position, const Position& center)
        {
            std::size_t octant = 0;
            for (std::size_t axis = 0; axis < dimensions; ++axis)
            {
                if (position[axis] >= center[axis])
                    octant |= 1 << axis;
            }
            return octant;
        }

        /** @brief Partitions the shared source indices in place, once per axis. */
        BarnesHutTree::OctantSources BarnesHutTree::splitOctants(
            std::span<std::size_t> sources, const Position& center) const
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
                        continue;

                    const auto upper = std::ranges::partition(group, [&](std::size_t index)
                    {
                        return positions_[dimensions * index + axis] < center[axis];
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
            if (sources.size() <= leafCapacity || depth == maxDepth || cube.halfWidth / 2.0 == 0.0)
            {
                node->sources = sources;
                for (const auto index : sources)
                    node->distribution.add(masses_[index], positionAt(index));
                return node;
            }

            const auto octants = splitOctants(sources, cube.center);
            for (std::size_t octant = 0; octant < octantCount; ++octant)
            {
                if (octants[octant].empty())
                    continue;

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
                acceleration[axis] += value[axis];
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
                        addAcceleration(target, positionAt(sourceIndex), masses_[sourceIndex], acceleration);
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
                    continue;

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
                const auto target = positionAt(targetIndex);
                const auto location = root_->cube.contains(target)
                    ? TargetLocation::Inside : TargetLocation::Outside;
                accumulateAcceleration(*root_, targetIndex, target, location, acceleration);
            }
            return acceleration;
        }
    }

    void computeBarnesHutAccelerations(std::span<const double> positions,
                                      std::span<const double> masses, double G,
                                      std::span<double> accelerations,
                                      double openingAngle, double softening)
    {
        if (positions.size() % dimensions != 0 || masses.size() != positions.size() / dimensions ||
            accelerations.size() != positions.size())
            throw std::invalid_argument("Invalid Barnes–Hut buffer sizes.");

        if (!std::isfinite(G) || G < 0.0)
            throw std::invalid_argument("Barnes–Hut gravity must be finite and nonnegative.");

        if (!std::isfinite(openingAngle) || openingAngle < 0.0)
            throw std::invalid_argument("Barnes–Hut opening angle must be finite and nonnegative.");

        const double softeningSquared = checkedSofteningSquared(softening);
        const BarnesHutTree tree(positions, masses, G, openingAngle, softeningSquared);
        for (std::size_t index = 0; index < masses.size(); ++index)
        {
            const auto value = tree.accelerationAt(index);
            std::ranges::copy(value, accelerations.subspan(dimensions * index, dimensions).begin());
        }
    }
}
