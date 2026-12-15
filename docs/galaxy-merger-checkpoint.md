# Physix galaxy merger checkpoint

The current goal is a repeatable merger of two live galaxies. Each has a stellar disk, a dark matter halo, a gas disk, and one moving compact central mass. The central mass is configurable. Its first role is gravitational, with the same softened force law as the other massive particles. The first gas run is adiabatic apart from shock heating. It gives us a baseline for studying gas compression and, later, cold clump evolution.

## What is in the working tree

| Area | Current implementation |
| --- | --- |
| System and gravity | `System::add()` and `System::add_gas()` return stable particle IDs. All massive components participate in Direct or Barnes–Hut gravity. Gas also participates in SPH. The gravity dispatch currently uses the backends’ default zero softening. [System](../core/system/system.h) · [Gravity dispatch](../core/system/gravity_solver.cpp) |
| SPH | `sph::Solver` is the virtual solver interface. The fixed-h and adaptive-h ideal-gas solvers use kernel density estimates, pressure forces and work, and artificial viscosity and heating. The adaptive solver also solves for individual smoothing lengths and applies grad-h corrections. Both use the octree radius query for neighbors. [Solver interface](../core/sph/solver.h) · [Fixed h](../core/sph/sph.h) · [Adaptive h](../core/sph/adaptive_sph.h) · [Radius query](../core/barns-hut/bhtree.h) |
| Timestepping | Gas positions, velocities, and specific internal energy travel through the trial state. `System` adds SPH acceleration and energy rates to the derivatives. Gas stepping is wired for RK4, the supported adaptive embedded RK integrators, and `SphLeapfrogIntegrator`. [System](../core/system/system.h) · [SPH leapfrog](../core/integrators/sph-leapfrog.h) |
| Sampling and playback | `record_position()` accepts an SPH solver and records timestamped positions. `System::sample_gas()` separately returns accepted gas state, density, pressure, and smoothing length. The asteroid belt demo shows the setup, record, and playback flow. [Recorder](../core/system/simulation.h) · [Gas sampling](../core/sph/sampling.h) · [Belt demo](../demos/asteroid_belt.cpp) |

[System tests](../tests/system_test.cpp) cover radius queries, adaptive smoothing, gas stage integration, and recording. This checkpoint documents the current source. Tests were not rerun for it.

## Builder design

Put the abstract `SystemBuilder` in `core/system/system_builder.h` as a starting location. Give it a virtual destructor and one pure virtual operation, `System<double> build() const`. Concrete builders take their own parameter structs and construct the same `System<double>` used by the timestep and recording APIs.

- `IsolatedGalaxyBuilder` creates one galaxy for stability checks.
- `GalaxyMergerBuilder` creates two galaxies in the same system. It calls the same `add_galaxy(system, params, placement)` helper twice. Each call rotates positions and velocities into the requested orientation, translates positions, and adds the bulk velocity before insertion.
- `GalaxyParams` holds component masses, particle counts, profile scales, gas specific internal energy, compact central mass, and a reproducible seed. `GalaxyPlacement` holds center position, orientation, and bulk velocity.
- `GalaxyParticles` is the proposed helper result. It holds particle IDs grouped by component so measurements can follow each original galaxy after the disks overlap. The typed setup result that exposes those IDs to callers is still an API decision. Keep the generic `build()` interface usable by the existing runner.

The [custom system TODO](todo/todo.md#custom-system-setup) uses `SystemBuilder` for a class that collects manually entered particles. Under this design that would be a concrete builder behind the shared base. The existing [circular belt builder function](../core/orbit/circular_belt.h) already provides a working setup path.

## Resume here

1. **Write `SystemBuilder` and the `IsolatedGalaxyBuilder` declaration first.** Define the parameter types and the shared `add_galaxy()` helper contract. Start with a stellar disk, dark halo, and compact center. Assemble them in the galaxy’s local frame and initialize velocities for the combined mass distribution.
2. **Expose gravitational softening before the isolated stability run.** Pass a shared length through both gravity backends and use the matching potential in the energy diagnostic. Keep this setting separate from SPH smoothing length.
3. **Validate one isolated galaxy.** Compare its radial density profile and disk thickness over several orbits. Add the gas disk with rotational and pressure support, then repeat the check and track its density and thermal state. This run is the control for the merger.
4. **Build and record the merger.** Populate two copies with independent placements and bulk velocities. Sample particle positions and gas properties from the same accepted state at each output time. Use component IDs to track both centers, tidal structure, and gas compression. Let each experiment select expensive diagnostics. Feed the same timestamped XYZ data into the 2D and 3D views.
5. **Validate cold clumps after the adiabatic baseline.** Add a cooling prescription, define how clumps are identified and tracked, and check how their masses and lifetimes change with resolution. Add star formation or black hole accretion when an experiment needs those observables.
