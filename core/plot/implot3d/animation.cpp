#include "implot3d_backend.h"
#include "plot_view.h"
#include "plot_window.h"
#include "sampling.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace Physix::Plot::detail
{
    void implot3d_animation(std::span<const PositionSnapshot> snapshots, std::span<const double> times,
                            double playback_seconds, const Options& options, const AnimationLimits& limits)
    {
        std::size_t max_particles = 0;
        for (const auto& frame : snapshots)
        {
            implot3d::plot_count(frame.x.size());
            max_particles = std::max(max_particles, frame.x.size());
        }
        const bool flat = options.dimension == Dimension::TwoD;
        const std::vector<double> zeros(flat ? max_particles : 0, 0.0);
        const auto names = implot3d::particle_names(max_particles);
        std::vector<implot3d::BodyMarker> hover_markers;
        hover_markers.reserve(max_particles);
        const auto marker = implot3d::marker_style(options);
        using Clock = std::chrono::steady_clock;
        std::optional<Clock::time_point> start;

        implot3d::PlotWindow window;
        window.run([&] {
            if (!implot3d::begin_plot(options.title.empty() ? "Particle playback" : options.title.c_str(), options))
            {
                return;
            }
            ImPlot3D::SetupAxesLimits(limits[0][0], limits[0][1], limits[1][0], limits[1][1],
                                      limits[2][0], limits[2][1], ImPlot3DCond_Once);

            const auto now = Clock::now();
            if (!start)
            {
                start = now;
            }
            const double elapsed = std::chrono::duration<double>(now - *start).count();
            const double fraction = std::clamp(elapsed / playback_seconds, 0.0, 1.0);
            const double time = std::lerp(times.front(), times.back(), fraction);
            const auto index = implot3d::frame_at_or_before(times, time);
            const auto& [x, y, z] = snapshots[index];
            const auto* depth = flat ? zeros.data() : z.data();
            ImPlot3D::PlotScatter("Particles", x.data(), y.data(), depth, implot3d::plot_count(x.size()), marker);
            hover_markers.clear();
            for (std::size_t i = 0; i < x.size(); ++i)
            {
                hover_markers.push_back({names[i], {}, {x[i], y[i], depth[i]}});
            }
            implot3d::show_body_hover(hover_markers, options, times[index]);
            ImPlot3D::EndPlot();
        });
    }
}
