#pragma once

class ParticleBatch;

namespace math
{
    /** @brief Returns the sum of kinetic energy and signed Newtonian potential energy. */
    double compute_total_energy(const ParticleBatch& batch, double G);

    /** @brief Returns the absolute fractional change from a nonzero initial energy. */
    double compute_relative_evergy_error(double total_energy, double initial_energy);
}
