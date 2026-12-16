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

    /** @brief Renderer selected independently of the coordinate dimension. */
    enum class Backend
    {
        Default, ///< Prefer ImPlot3D when enabled, otherwise use Matplot++.
        Matplot,
        ImPlot3D
    };

    /** @brief Optional appearance and text for one particle marker. */
    struct PointStyle
    {
        std::optional<std::array<float, 3>> color {}; ///< Red, green, and blue in [0, 1].
        std::string label {}; ///< Text displayed next to the point.
        std::string tooltip {}; ///< Extra text in a particle's hover tooltip.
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
        std::vector<PointStyle> points {}; ///< Marker and legend metadata in particle insertion order.
        /// XYZ offset from the plot center toward the camera. Overrides the angles in 3D.
        std::optional<std::array<float, 3>> camera_offset {};
        Backend backend = Backend::Default;
        bool show_axis_labels = true; ///< Shows axis titles independently of tick labels and grid lines.
    };

    /*
     * 
     */
    struct Position
    {
        std::vector<double> x;
        std::vector<double> y;
        std::vector<double> z;

    };

    struct PositionSnapshot
    {
        std::vector<double> x {};
        std::vector<double> y {};
        std::vector<double> z {};

        /**
         * @brief Shows a 2D or 3D scatter plot of the saved positions.
         * @param options Plot appearance and optional styles in particle order.
         * @throws std::invalid_argument If the coordinate sizes or display settings are invalid.
         */
        void plot(const Physix::Plot::Options& options = {}) const;
    };

    /** @brief Draws a particle snapshot using the selected backend. */
    void plot(const PositionSnapshot& snapshot, const Options& options = {});

    /**
     * @brief Shows the particles at one instant as a 2D or 3D scatter plot.
     * @param x X coordinates in particle order.
     * @param y Y coordinates in particle order.
     * @param z Z coordinates in particle order, used for 3D plots.
     * @param options Plot dimension, labels, marker appearance, and optional per-particle styles.
     * @throws std::invalid_argument If the plotted coordinate arrays have different lengths,
     * the supplied style count differs from the particle count, or the marker size is invalid.
     */
    void positions(const std::vector<double>& x, const std::vector<double>& y,
            const std::vector<double>& z, const Options& options = {});
}
