# Physix

Physix is a C++20 project for computational astrophysics. Build custom
particle systems, simulate Newtonian gravity, and view the results in plots
or an SDL3 window.

## Build and run

- CMake 3.27 or newer and a C++20 compiler.

See [COMMANDS.md](COMMANDS.md#build-configurations) for build presets and dependencies.

| Build | `PHYSIX_ENABLE_IMPLOT3D` | `PHYSIX_ENABLE_SDL_GPU` | Additional dependencies |
| --- | --- | --- | --- |
| Headless | `OFF` | `OFF` | None |
| Plots | `ON` | `OFF` | SDL3, Dear ImGui sources, ImPlot3D sources |
| SDL | `OFF` | `ON` | SDL3, SDL_shadercross, Dear ImGui sources |
| Plots and SDL | `ON` | `ON` | Dependencies for both |

### Headless quick start

```sh
cmake --preset release-none
cmake --build --preset release-none --parallel 4
ctest --preset release-none
```

## SDL demos

[`demo/sdl/`](demo/sdl) contains the standalone and full-app examples.
[`demo/plots/`](demo/plots) contains the plotting demos, and
[`demo/presets/`](demo/presets) contains the named simulation presets.
The two SDL demos and the two-body plot share the same
[custom initial conditions](demo/two_body_system.h).

```sh
cmake --preset release-sdl
cmake --build --preset release-sdl --target two_body_window two_body_app
```

| Demo | Launch command | What it exercises |
| --- | --- | --- |
| [Standalone two-body window](demo/sdl/two_body_window.cpp) | `./build/release/sdl/two_body_window` | `physix_window()` advances the demo's own system with Leapfrog. |
| [Two-body system in the full app](demo/sdl/two_body_app.cpp) | `./build/release/sdl/two_body_app` | `run_physix_app()` opens the custom system with the scene editor and simulation controls. |

Use `release-both` to build these demos and `two_body_plot` in the same configuration.
Run the executables from `build/release/both/` to view the recorded orbit and a live window side by side.

## Plotting

### 3D Solar System example

This example uses the [3D demo's preset](demo/plots/initial_positions_3D.cpp) to
run Leapfrog for one year with a 0.25-day timestep. It records a sample each
day and at the endpoint. The same history supplies the 3D trajectories and
the energy conservation plot, which shows the relative energy error
`abs((E(t) - E(0)) / E(0))` over time.

```cpp
#include "integrators/leapfrog.h"
#include "plot/plot_runs.h"
#include "system/simulation.h"
#include "demo/presets/solar_system/solar_system.h"
#include <array>

int main()
{
    const auto system = Physix::Presets::SolarSystem.build({});
    const math::LeapfrogIntegrator leapfrog;

    const RecordParams run{
        .name = leapfrog.name(),
        .system = system,
        .integrator = leapfrog,
        .dt = 0.25,
        .save_every = 4,
        .end_time = system.time() + 365.25,
    };

    const std::array names{run.name};
    const std::array histories{record_position(run)};
    const Physix::Plot::Options options{
        .dimension = Physix::Plot::Dimension::ThreeD,
        .x_label = "x (AU)",
        .y_label = "y (AU)",
        .z_label = "z (AU)",
    };
    Physix::Plot::plot(names, histories, options);
}
```

### Select a plot backend

The [ImPlot3D build](COMMANDS.md#implot3d) adds an interactive backend to the
same plotting API. Choose the dimension and backend independently.

```cpp
const auto snapshot = system.snapshotPositions();
Physix::Plot::plot(snapshot, {
    .dimension = Physix::Plot::Dimension::ThreeD,
    .backend = Physix::Plot::Backend::ImPlot3D,
});
```

The picker also works with the trajectory, recorded-run, and playback
overloads. `Backend::Default` selects ImPlot3D when enabled and Matplot++
in a Matplot++-only build. With ImPlot3D, `Dimension::TwoD` displays a
top-down XY projection, and grouped plots appear in tabs. Call the plotting
functions on the main thread and close the window to return.

Orbit tabs have playback controls for stepping through the recorded positions.
Click a body in the legend to show or hide it, or hover over its marker to
inspect the saved position. Use **View options** to adjust the legend or set
the 3D rotation. Right-drag inside a 3D plot to rotate it directly.

### Plot demos

Use a [plots build](COMMANDS.md#plots-only) to run these demos with ImPlot3D.

| Demo | Plot build |
| --- | --- |
| [Two-body orbit](demo/plots/two_body_plot.cpp) | `./build/release/plot/two_body_plot` |
| [2D Solar System](demo/plots/initial_positions_2D.cpp) | `./build/release/plot/initial_positions_2D` |
| [3D Solar System](demo/plots/initial_positions_3D.cpp) | `./build/release/plot/initial_positions_3D` |
| [Asteroid belt playback](demo/plots/asteroid_belt.cpp) | `./build/release/plot/asteroid_belt` |
| [Tidal force playback](demo/plots/debris_playback.cpp) | `./build/release/plot/debris_playback` |

Both Solar System demos simulate 200 years at a timestep of 0.1 days and mark
each body's last saved position. The 2D demo compares Forward Euler and
Leapfrog with trajectory and relative energy error plots, sampling every half
day. The 3D demo plots trajectories for Forward Euler, Leapfrog, and RK4,
sampling once per day.

## Benchmarks

The [adaptive integrator comparison](demo/benchmarks/adaptive_integrator_comparison.cpp)
runs the four embedded pairs on the
Solar System preset for 365.25 days with tolerance settings of `1e-7`,
`1e-9`, and `1e-11` for both absolute and relative error. Each point plots the
median integration runtime of five trials against the final relative energy error
`abs((E_final - E_initial) / E_initial)` on logarithmic axes. Timing covers the
integration loop, with the initial state copied before each trial.

After configuring `release-plot`, build and run the adaptive comparison.

```sh
cmake --build --preset release-plot --target adaptive_integrator_comparison --parallel 4 && \
  ./build/release/plot/adaptive_integrator_comparison
```

## Future improvements

See the [project TODO](docs/todo/todo.md).
