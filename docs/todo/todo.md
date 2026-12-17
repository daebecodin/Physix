# Physix TODO

## Gravity and integration

- [x] Add `System::Builder` for custom bodies, gas, and solver settings. The
  system tests exercise custom setup and stepping.
- [x] Expose gravitational softening as a length in the system's distance
  units. Use the same value in the force and potential energy calculations.
- [ ] Benchmark 3D Barnes–Hut against direct pairwise gravity using identical
  initial conditions. Measure acceleration error and force-evaluation time
  across opening angles. Time recording and energy diagnostics separately.
- [ ] Add Gauss–Radau integration and compare its accuracy and runtime with
  the existing integrators.
- [ ] Profile the force loops before choosing where to add SIMD.

## SPH validation

- [x] Add fixed and adaptive smoothing-length SPH solvers, coupled gas
  stepping, and accepted-state gas sampling.
- [ ] Validate shock capture against a reference shock-tube solution. Compare
  density, pressure, and velocity profiles at the same simulated time.
- [ ] Set up an off-center gas-cloud collision to examine compression and
  heating. Start with gravity disabled and compare density and specific
  internal energy from the same accepted state.

## Recording and output

- [x] Record by accepted-step cadence and support a final sample at a
  specified end time.
- [ ] Add sampling at requested simulation times for comparisons across
  adaptive integrators.
- [ ] Let experiments choose which measurements to record and at what cadence.
- [ ] Add a run summary with initial conditions, solver and integrator settings,
  simulated duration, runtime, and sample count.
- [ ] Add HDF5 output for timestamped simulation snapshots and selected
  measurements.

## Visualization

- [x] Add Matplot++ playback for saved positions and a top-down SDL workspace
  with Binary orbit, Tracer disk, Tidal disruption, and Asteroid Belt presets.
- [ ] Add an option to hide plot axis labels while keeping the default visible.
- [ ] Add a live 3D SDL view for experiments where vertical structure matters.

## WebAssembly

- [ ] Add an Emscripten build target for the simulation core and a JavaScript
  interface for constructing custom systems, stepping them, and reading
  particle snapshots. Verify a browser run from custom initial conditions.
