#pragma once

/**
 * @file
 * @brief Declaration of the numeric input helper.
 */

#include <string>

namespace Physix::Input {

    /**
     * @brief Declares a helper for requesting a floating-point value.
     * @param prompt Text shown to the user.
     * @return The requested value as a double.
     */
    double getDouble(const std::string& prompt);
}
