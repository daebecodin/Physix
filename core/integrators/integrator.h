/**
 * @file
 * @brief Placeholder for the common integration interface.
 */
#pragma once
#include <span>

/**
 * @brief Placeholder for the Physix integrator base class.
 *
 * Planned features include reading command-line input, periodically writing
 * output to HDF5 or another file f:ormat, and restarting simulations.
 */
class Integrator
{

    public:
        Integrator() = default;
        virtual ~Integrator() = default;

        virtual void step(std::span<double>, std::span<const double>, double) const = 0;
};
