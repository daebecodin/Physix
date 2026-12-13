/*
 * 
 */

#include "plot/energy.h"
#include <cmath>
#include <stdexcept>
#include <matplot/matplot.h>

namespace Physix::Plot
{

    /*
     * @brief compute relative energy error
     */
    static double compute_relative_evergy_error(const double total_energy, const double initial_energy)
    {
        if (initial_energy == 0)
        {
            throw std::invalid_argument("initial energy cannot be 0");
        }

        double relative_energy 
        {
            std::abs((total_energy - initial_energy) / initial_energy)
        };

        return relative_energy;
    }

    /*
     * 
     */
    void relative_energy_error(const std::vector<double>& times, const std::vector<double>& energies, bool wait)
    {
        bool empty = times.empty();
        bool not_same_size = times.size() != energies.size();


        if (empty || not_same_size)
        {
            throw std::invalid_argument("empty vectors");
        }

        const double initial_energy = energies.front();
        std::vector<double> errors;

        for (std::size_t i = 0; i < energies.size(); ++i)
        {
            errors.push_back(compute_relative_evergy_error(energies[i], initial_energy));
        }

        const auto figure = matplot::figure(true);
        figure->backend()->run_command("unset warnings");
        const auto axes = matplot::gca();
        axes->plot(times, errors);
        axes->xlabel("Time");
        axes->ylabel("Relative energy error");

        if (wait)
        {
            figure->show();
        }
        else
        {
            figure->draw();
        }
    }
}
