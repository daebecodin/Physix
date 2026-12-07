#pragma once

/**
 * @file
 * @brief Body state used by the public orbital calculations.
 */

#include "vec3.h"
#include <string>

/** @brief Named body with a mass, position, and velocity. */
struct Body {
    std::string name;
    double mass {};
    Vec3 position {};
    Vec3 velocity {};
};
