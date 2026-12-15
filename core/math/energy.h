#pragma once

class ParticleBatch;

namespace math
{
    /** @brief Returns kinetic energy plus pair potential energy with optional Plummer softening. */
    double compute_total_energy(const ParticleBatch& batch, double G, double softening = 0.0);

    /** @brief Returns the absolute fractional change from a nonzero initial energy. */
    double compute_relative_evergy_error(double total_energy, double initial_energy);
}
