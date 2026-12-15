# Physix

## Overview

Physix is a C++20 project for computational astrophysics. Its current core
simulates particle systems under mutual Newtonian gravity. The goal is a
reusable workflow for setting up simulations, choosing integrators, measuring
quantities relevant to an experiment, and plotting the results.

## Current workflow

1. **Set up** a system with [`System::build()`](core/system/system.h) and your
   own particle masses, positions, and velocities, or use `System::build_preset()`
   for Sun–Earth, Earth–Moon, or the Sun and eight planets. The
   [presets](core/constants/solar_system_constants.h) use JPL Horizons state
   vectors for January 1, 2026 at 00:00 TDB, in AU, days, and solar masses.
   Custom systems supply a gravitational constant that matches their units.
2. **Run** with Forward Euler, kick–drift–kick Leapfrog, fourth-order
   Runge–Kutta (RK4), or an [adaptive embedded Runge–Kutta pair](core/integrators/rk4-embedded.h).
   Each method uses direct pairwise gravity. Adaptive methods take an initial
   timestep and error tolerances.
3. **Measure** with [`record_position()`](core/system/simulation.h), which
   advances a copy of the starting system. It stores time, XYZ positions,
   total energy, and angular momentum about the center of mass in memory.
   Select a pair of bodies to also record eccentricity and orbital period when
   available. Sampling starts at the initial state and repeats every `save_every`
   accepted steps. Set `end_time` to finish at an absolute simulation time and
   record a final sample there.
4. **Plot** static 2D or 3D positions and trajectories, relative energy error,
   angular momentum and its drift, or changes in the selected pair's
   eccentricity and orbital period. Matplot++ renders the figures through Gnuplot.

The current solver uses unsoftened point-mass gravity. The cost of each force
evaluation grows quadratically with particle count, and the recorder provides
a fixed set of measurements in memory.

For custom measurements, [`System`](core/system/system.h) exposes the particle
count through `size()` and live coordinate and velocity views through `x()`,
`y()`, `z()` and `vx()`, `vy()`, `vz()`. Use `snapshotPositions()` to keep a copy
of the current positions.

### 3D Solar System example

This example uses the [3D demo's preset](demos/initial_positions_3D.cpp) to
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
- Matplot++ installed where CMake can find its package configuration.
- Gnuplot on `PATH` to render the plots.

Run the build commands from the repository root.

### Regular build

```sh
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

### Release build

Use this build for integrator timing comparisons.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
```

### Run a demo

| Demo | Regular build | Release build |
| --- | --- | --- |
| [2D Solar System](demos/initial_positions_2D.cpp) | `./build/initial_positions_2D` | `./build/release/initial_positions_2D` |
| [3D Solar System](demos/initial_positions_3D.cpp) | `./build/initial_positions_3D` | `./build/release/initial_positions_3D` |
| [Fixed-step integrator comparison](demos/fixed_step_comparison.cpp) | `./build/fixed_step_comparison` | `./build/release/fixed_step_comparison` |
| [Fixed-step and adaptive integrator comparison](demos/integrator_comparison.cpp) | `./build/integrator_comparison` | `./build/release/integrator_comparison` |
| [Adaptive integrator comparison](demos/adaptive_integrator_comparison.cpp) | `./build/adaptive_integrator_comparison` | `./build/release/adaptive_integrator_comparison` |

Both Solar System demos simulate 200 years at a timestep of 0.1 days and mark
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
cmake --build build/release --target adaptive_integrator_comparison --parallel 4 && ./build/release/adaptive_integrator_comparison
```

See [COMMANDS.md](COMMANDS.md) for the full command list and multi-config builds.

## Future improvements

- Support experiment-defined measurements and HDF5 output for simulation snapshots.
- Add [run summaries](docs/todo/simulation-summary.md) and improve
  [duration and sampling controls](docs/todo/todo.md).
- Add Gauss–Radau integration.
- Add SIMD vectorization and smoothed-particle hydrodynamics (SPH).
- Animate saved samples and add real-time 3D visualization with SDL3.
