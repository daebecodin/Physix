/*
 * 
 */
#pragma once

#include <vector>

namespace Physix::Plot
{
    /*
     * @brief plot the relative energy error of the simulations
     */
    void relative_energy_error(const std::vector<double>& times, const std::vector<double>& energies, bool wait = true);


  
}
