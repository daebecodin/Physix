#pragma once

/**
 * @file
 * @brief Playback of recorded particle positions in 2D or 3D.
 */

#include "plot/position_plot.h"

#include <span>

struct PositionHistory;

namespace Physix::Plot
{
    /** @brief Plot appearance and playback speed for a recorded experiment. */
    struct AnimationOptions
    {
        Options plot;
        double playback_seconds = 8.0; ///< Target wall-clock time between first and last frame.
    };

    /**
     * @brief Draws the initial snapshot and starts playback in the same figure.
     * @param history Timestamped positions returned by record_position.
     * @param options Plot appearance and target duration.
     */
    void animate(const PositionHistory& history, const AnimationOptions& options = {});

    /**
     * @brief Plays saved positions in one scatter plot and leaves the last frame visible.
     * @details Consecutive frame delays are proportional to their simulated time intervals.
     * The plot keeps one set of axis limits for the full recording and uses a shared
     * marker style. The function waits for input after playback.
     * @param snapshots Saved coordinate arrays in frame order.
     * @param times Finite, strictly increasing simulation times, one per frame.
     * @param playback_seconds Wall-clock duration to aim for between first and last frame.
     * @param options Plot dimension, labels, camera, and shared marker size and fill.
     * @throws std::invalid_argument If frames, times, duration, or display settings are invalid.
     */
    void animate(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                 double playback_seconds, const Options& options = {});
}
