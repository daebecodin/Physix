#pragma once

/**
 * @file
 * @brief Declaration of the in-place orbital simulation interface.
 */

#include "body.h"
#include <vector>

namespace Physix {

    /**
     * @brief Declares an operation to advance an orbital system in place.
     * @param[in,out] bodies Bodies whose state would be advanced.
     * @param dt Duration of the simulation step.
     */
    void simulateSystem(std::vector<Body>& bodies, double dt);
}
