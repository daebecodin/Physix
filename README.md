# Physix

## Overview

Physix is a C++20 project for computational astrophysics. Its core simulates
particle systems under mutual Newtonian gravity, with optional
smoothed-particle hydrodynamics (SPH) for ideal gas. The goal is a
reusable workflow for setting up simulations, choosing integrators, measuring
quantities relevant to an experiment, and viewing the results in interactive
plots or the standalone SDL3 workspace.

## Current workflow

1. **Set up** a system with [`System<double>::Builder`](core/system/system.h)
   or `System::build()` and your own particle masses, positions, and velocities.
   Use the [preset catalog](demo/presets/catalog.h) and `Physix::Demo::build_preset(Preset, PresetOptions)` to build any of the nine systems.
   Use `System::build_preset()` for Sun–Earth, Earth–Moon, or the Sun and eight
   planets. The
   [presets](core/constants/solar_system_constants.h) use JPL Horizons state
   vectors for January 1, 2026 at 00:00 TDB, in AU, days, and solar masses.
   Custom systems supply a gravitational constant that matches their units.
2. **Run** with Forward Euler, kick–drift–kick Leapfrog, fourth-order
   Runge–Kutta (RK4), or an [adaptive embedded Runge–Kutta pair](core/integrators/rk4-embedded.h).
   Choose direct pairwise gravity or the 3D Barnes–Hut octree. Both support a
   configurable gravitational softening length that defaults to zero.
   Adaptive methods take an initial timestep and error tolerances.
3. **Measure** with [`record_position()`](core/system/simulation.h), which
   advances a copy of the starting system. It stores time, XYZ positions,
   total energy, and angular momentum about the center of mass in memory.
   Select a pair of bodies to also record eccentricity and orbital period when
   available. Sampling starts at the initial state and repeats every `save_every`
   accepted steps. Set `end_time` to finish at an absolute simulation time and
   record a final sample there.
4. **Plot** static 2D or 3D positions and trajectories, relative energy error,
   and integrator performance in ImPlot3D. Matplot++ also offers angular
   momentum and orbital evolution diagnostics through Gnuplot.
   Use [`Physix::Plot::animate()`](core/plot/animation.h) to play back recorded
   positions in a 2D or 3D plot.

### Gas simulations

The core can evolve ordinary bodies and SPH gas in one system. Add gas with
`add_gas()` and configure a [fixed smoothing length](core/sph/sph.h) or
[adaptive smoothing length](core/sph/adaptive_sph.h) solver. Gas steps use SPH
Leapfrog, RK4, or an adaptive embedded Runge–Kutta integrator.
[`System::sample_gas()`](core/system/system.h) returns accepted particle states
and reconstructed density, pressure, and smoothing length.

### Custom measurements

[`System`](core/system/system.h) exposes the particle
count through `size()` and live coordinate and velocity views through `x()`,
`y()`, `z()` and `vx()`, `vy()`, `vz()`. Use `snapshotPositions()` to keep a copy
of the current positions.

### 3D Solar System example

This example uses the [3D demo's preset](demo/initial_positions_3D.cpp) to
run Leapfrog for one year with a 0.25-day timestep. It records a sample each
day and at the endpoint. The same history supplies the 3D trajectories and
the energy conservation plot, which shows the relative energy error
`abs((E(t) - E(0)) / E(0))` over time.

```cpp
#include "integrators/leapfrog.h"
#include "plot/plot_runs.h"
#include "system/simulation.h"
#include "system/system.h"
#include <array>

int main()
{
    const auto system = System<double>::build_preset(Preset::SolarSystem);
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

## Build and run

- CMake 3.27 or newer and a C++20 compiler.

Choose a configuration in [COMMANDS.md](COMMANDS.md#build-configurations).
The guide includes regular and [Release builds](COMMANDS.md#release-builds).

| Build | `PHYSIX_ENABLE_IMPLOT3D` | `PHYSIX_ENABLE_SDL_GPU` | Additional dependencies |
| --- | --- | --- | --- |
| Headless | `OFF` | `OFF` | None |
| Plots | `ON` | `OFF` | SDL3, Dear ImGui sources, ImPlot3D sources |
| SDL | `OFF` | `ON` | SDL3, SDL_shadercross, Dear ImGui sources |
| Plots and SDL | `ON` | `ON` | Dependencies for both |

### Headless quick start

```sh
cmake -S . -B build/headless -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=OFF -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=OFF
cmake --build build/headless --parallel 4
ctest --test-dir build/headless --output-on-failure
```

### Standalone SDL app

Build and run [`physix_sdl`](COMMANDS.md#sdl-only) for an interactive, top-down
workspace. Use **Presets → Tidal disruption** to follow a 200-particle rubble
pile through a close pass, or **Moon-forming disk** to start with loose debris.
The **Create** menu lets you launch a solid or a particle body. With **Trails**
enabled, each clump has one center-of-mass trail, including lone particles.
Click a particle to inspect its current clump. Press `H` for keymaps.

The **Barnes-Hut** menu selects the gravity solver and opening angle. Use
**Load tracer disk** to orbit thousands of equal-size, massless particles
around a compact primary.

[`renderer_demo`](demo/renderer.cpp) is a separate moon-accretion demo that
uses softened gravity and inelastic mergers. For a custom view of
your own `System`, use [`RenderApp`](render/render_app.h) and
[`SystemRenderer`](render/system_renderer.h). These views can also display SPH
samples as colored particles or a smooth surface.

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

| Demo | Regular build | Release build |
| --- | --- | --- |
| [2D Solar System](demo/initial_positions_2D.cpp) | `./build/plots/initial_positions_2D` | `./build/plots-release/initial_positions_2D` |
| [3D Solar System](demo/initial_positions_3D.cpp) | `./build/plots/initial_positions_3D` | `./build/plots-release/initial_positions_3D` |
| [Fixed-step integrator comparison](demo/fixed_step_comparison.cpp) | `./build/plots/fixed_step_comparison` | `./build/plots-release/fixed_step_comparison` |
| [Fixed-step and adaptive integrator comparison](demo/integrator_comparison.cpp) | `./build/plots/integrator_comparison` | `./build/plots-release/integrator_comparison` |
| [Adaptive integrator comparison](demo/adaptive_integrator_comparison.cpp) | `./build/plots/adaptive_integrator_comparison` | `./build/plots-release/adaptive_integrator_comparison` |
| [Asteroid belt playback](demo/asteroid_belt.cpp) | `./build/plots/asteroid_belt` | `./build/plots-release/asteroid_belt` |
| [Tidal force playback](demo/debris_playback.cpp) | `./build/plots/debris_playback` | `./build/plots-release/debris_playback` |

Open any catalog entry from the SDL **Presets** menu or pass its display name at startup, for example `./build/full/physix_sdl "Solar System"`. Both position demos accept `--snapshot` followed by the same display name, for example `./build/full/initial_positions_3D --snapshot "Asteroid Belt"`. The snapshot defaults to the solar system and uses the configured plotting backend.

With no arguments, both Solar System demos simulate 200 years at a timestep of 0.1 days and mark
each body's last saved position. The 2D demo compares Forward Euler and
Leapfrog with trajectory and relative energy error plots, sampling every half
day. The 3D demo plots trajectories for Forward Euler, Leapfrog, and RK4,
sampling once per day.

The fixed-step demo runs Euler, Leapfrog, and RK4 on the same Sun–Earth initial
state for 3,650 days across 12 timesteps. The mixed demo compares those three
methods and the four embedded Runge–Kutta pairs over 20 days with an initial
timestep of 0.5 days. The adaptive demo runs the four embedded pairs on the
Solar System preset for 365.25 days with tolerance settings of `1e-7`,
`1e-9`, and `1e-11` for both absolute and relative error. Each point plots the
median integration runtime of five trials against the final relative energy error
`abs((E_final - E_initial) / E_initial)` on logarithmic axes. Timing covers the
integration loop, with the initial state copied before each trial.

After configuring Release, this command rebuilds and runs just the adaptive comparison.

```sh
cmake --build build/plots-release --target adaptive_integrator_comparison --parallel 4 && \
  ./build/plots-release/adaptive_integrator_comparison
```

## Future improvements

See the [project TODO](docs/todo/todo.md) for planned work on gravity benchmarks,
SPH validation, experiment-defined measurements, and visualization.
