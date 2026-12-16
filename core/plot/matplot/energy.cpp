/*
 * 
 */

#include "plot/energy.h"
#include "math/energy.h"
#include "matplot_backend.h"
#include "plot_figure.h"
#include <stdexcept>
#include <matplot/matplot.h>

namespace Physix::Plot
{

    /*
     * 
     */
    void relative_energy_error(const std::vector<double>& times, const std::vector<double>& energies, bool wait)
    {
        detail::matplot_energy_error(times, energies, wait, Options{}.show_axis_labels);
    }

    void detail::matplot_energy_error(const std::vector<double>& times, const std::vector<double>& energies,
                                     bool wait, bool show_axis_labels)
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
            errors.push_back(math::compute_relative_evergy_error(energies[i], initial_energy));
        }

        const auto figure = detail::make_figure();
        const auto axes = matplot::gca();
        axes->plot(times, errors);
        const Options options {.x_label = "Time", .y_label = "Relative energy error",
                               .show_axis_labels = show_axis_labels};
        apply_axis_labels(axes, options);

        detail::display_figure(figure, wait);
    }
}
