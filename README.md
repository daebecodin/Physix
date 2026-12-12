# Physix

## Overview

Physix is a C++20 N-body simulator for computational astrophysics. It models
motion under mutual Newtonian gravity. The goal is a reusable workflow for
setting up particle systems, choosing integrators, and recording trajectories
for analysis and visualization.

## Features (current)

- Direct pairwise gravity with a configurable gravitational constant and
  fixed-step forward Euler integration.
- Sun–Earth, Earth–Moon, and nine-body Solar System presets, plus custom
  initial conditions through [`System::build()`](core/system/system.h). The
  presets use JPL Horizons state vectors for January 1, 2026 at 00:00 TDB,
  in astronomical units (AU), days, and solar masses.
- In-memory output through [`record_position()`](core/system/simulation.h).
  It saves the time and XYZ positions for the initial state and then at a fixed
  interval measured in integration steps.
- Static 2D and 3D scatter and trajectory plots using Matplot++. The demos
  display the recorded paths with a marker at each body's final position.

## Build and run

- CMake 3.27 or newer and a C++20 compiler.
- Matplot++ installed where CMake can find its package configuration.
- Gnuplot on `PATH` to render the plots.

Configure, build, and test from the repository root.

```sh
cmake -S . -B build
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
```

Run either Sun–Earth demo. Both simulate 365 days with a timestep of 0.1 days
and save one sample per day, including the initial state.

```sh
./build/initial_positions_2D
./build/initial_positions_3D
```

See [COMMANDS.md](COMMANDS.md) for commands to build individual demos.

## Currently working on

### Adding new integrators

- Leapfrog
- RK4
- Gauss-Radau

## TODO

- [ ] [Implement Leapfrog](docs/todo/leapfrog.md)
- [ ] [Implement RK4](docs/todo/rk4.md)
- [ ] [Implement Gauss-Radau](docs/todo/gauss-radau.md)
- [x] [Complete the Solar System preset](docs/todo/solar-system-preset.md)
- [ ] [Report simulation settings and run statistics](docs/todo/simulation-summary.md)

## Future improvements

### Integration methods

- Add further integrators as simulation accuracy and stability needs change.

### Data and I/O

- Add HDF5 output for simulation snapshots. The plan is to store positions,
  velocities, masses, and simulation times in structured, compressed binary
  datasets that scale to large particle counts. Python users could read the
  data with `h5py`, and other HDF5 tools could use it for analysis and plotting.

### Performance

- Add SIMD vectorization.

### Visualization

- Animate plots from saved simulation samples.
- Render the simulation in real time in 3D using SDL3.

### Physics

- Add smoothed-particle hydrodynamics (SPH).
