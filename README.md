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
2. **Run** with Forward Euler, kick–drift–kick Leapfrog, or fourth-order
   Runge–Kutta (RK4). Each run uses a fixed timestep and direct pairwise gravity.
3. **Measure** with [`record_position()`](core/system/simulation.h), which
   advances a copy of the starting system. It stores time, XYZ positions,
   total energy, and angular momentum about the center of mass in memory.
   Select a pair of bodies to also record eccentricity and orbital period when
   available. Sampling starts at the initial state and repeats every `save_every`
   steps, so the final step is saved only when it lands on that interval.
4. **Plot** static 2D or 3D positions and trajectories, relative energy error,
   angular momentum and its drift, or changes in the selected pair's
   eccentricity and orbital period. Matplot++ renders the figures through Gnuplot.

The current solver uses unsoftened point-mass gravity. The cost of each force
evaluation grows quadratically with particle count, and the recorder provides
a fixed set of measurements in memory.

For custom measurements, [`System::snapshotPositions()`](core/system/system.h)
and `x()`, `y()`, and `z()` read the particle state advanced by the solver.
The older `size()`, `positions()`, and `velocities()` accessors still read
separate storage and can return empty or stale data.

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

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
```

### Run a demo

| Demo | Regular build | Release build |
| --- | --- | --- |
| [2D Solar System](demos/initial_positions_2D.cpp) | `./build/initial_positions_2D` | `./build/release/initial_positions_2D` |
| [3D Solar System](demos/initial_positions_3D.cpp) | `./build/initial_positions_3D` | `./build/release/initial_positions_3D` |
| [Sun–Earth integrator benchmark](demos/orbit_diagnostics.cpp) | `./build/orbit_diagnostics` | `./build/release/orbit_diagnostics` |

Both Solar System demos simulate 200 years at a timestep of 0.1 days and mark
each body's last saved position. The 2D demo compares Forward Euler and
Leapfrog with trajectory and relative energy error plots, sampling every half
day. The 3D demo plots trajectories for Forward Euler, Leapfrog, and RK4,
sampling once per day.

The benchmark runs all three integrators on the same Sun–Earth initial state
for 3,650 days across 12 timesteps. Each point plots the median integration
runtime of five trials against the final relative energy error
`abs((E_final - E_initial) / E_initial)` on logarithmic axes. Timing covers the
integration loop, with the initial state copied before each trial.

See [COMMANDS.md](COMMANDS.md) for rebuilding individual demos and selecting
Release with a multi-config generator.

## Future improvements

- Support experiment-defined measurements and HDF5 output for simulation snapshots.
- Add [run summaries](docs/todo/simulation-summary.md) and improve
  [duration and sampling controls](docs/todo/todo.md).
- Add Gauss–Radau integration and adaptive timesteps.
- Add SIMD vectorization and smoothed-particle hydrodynamics (SPH).
- Animate saved samples and add real-time 3D visualization with SDL3.
