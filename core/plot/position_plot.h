#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

/**
 * @file
 * @brief Options and rendering for particle positions.
 */

/** @brief Particle position plotting. */
namespace Physix::Plot {

    /** @brief Coordinates to display in the plot. */
    enum class Dimension
    {
        TwoD,
        ThreeD
    };

    /** @brief Optional appearance and text for one particle marker. */
    struct PointStyle
    {
        std::optional<std::array<float, 3>> color {}; ///< Red, green, and blue in [0, 1].
        std::string label {}; ///< Text displayed next to the point.
        std::string tooltip {}; ///< Hover text on supported Gnuplot terminals.
        std::string legend_label {}; ///< Legend entry, with the point label as the fallback.
    };

    /** @brief Display settings for a particle position plot. */
    struct Options
    {
        Dimension dimension = Dimension::TwoD;
        std::string title {};
        std::string x_label {};
        std::string y_label {};
        std::string z_label = "z";
        bool show_legend = false;
        float marker_size = 6.0f;
        bool filled = true;
        float azimuth = 40.0f; ///< 3D view azimuth in degrees.
        float elevation = 35.0f; ///< 3D view elevation in degrees.
        std::vector<PointStyle> points {}; ///< One style per particle in insertion order, or empty for defaults.
    };

    /**
     * @brief Shows a 2D or 3D scatter plot of the supplied positions.
     * @param x X coordinates in particle order.
     * @param y Y coordinates in particle order.
     * @param z Z coordinates in particle order, used for 3D plots.
     * @param options Plot appearance and optional styles in particle order.
     * @throws std::invalid_argument If the coordinate sizes or display settings are invalid.
     */
    void positions(const std::vector<double>& x, const std::vector<double>& y,
                   const std::vector<double>& z, const Options& options = {});
}
