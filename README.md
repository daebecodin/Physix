# Physix

## Overview

Physix is a C++20 N-body simulator for computational astrophysics. It models
motion under mutual Newtonian gravity. The goal is a reusable workflow for
setting up particle systems, choosing integrators, and recording trajectories
for analysis and visualization.

## Features (current)

- Direct pairwise gravity with a configurable gravitational constant and
  fixed-step Forward Euler, Leapfrog, and fourth-order Runge–Kutta (RK4) integration.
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
| 2D Solar System | `./build/initial_positions_2D` | `./build/release/initial_positions_2D` |
| 3D Sun–Earth | `./build/initial_positions_3D` | `./build/release/initial_positions_3D` |

Both demos simulate about 200 years with a timestep of 0.1 days. The 2D demo
compares Forward Euler and Leapfrog, recording positions every half day. The
3D demo also runs RK4 and records positions once per day. Both include the
initial positions.

See [COMMANDS.md](COMMANDS.md) for rebuilding individual demos and selecting
Release with a multi-config generator.

## Currently working on

### Adding new integrators

- Verify Leapfrog and RK4 on two-body orbits.
- Add Gauss-Radau.

## TODO

- [ ] [Verify Leapfrog on a two-body orbit](docs/todo/leapfrog.md)
- [ ] [Verify RK4 on a two-body orbit](docs/todo/rk4.md)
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
