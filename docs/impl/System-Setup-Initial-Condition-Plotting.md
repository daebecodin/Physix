# implementation plan

**Build order:** Check the existing `System` callers → change particle IDs → connect `System` to `ParticleBatch` → plot the initial state.

## 0. Check the existing `System`

- [x] Review the `System<Real>` callers. The system test constructs `System<double>` and exercises `add()` and the position views.
- [x] Keep `System<Real>` and expose the owned `ParticleBatch` through `add()`, `x()`, `y()`, and `z()`. The batch views use `double`. `Real` controls the packed solver's precision.

## 1. Stable particle IDs

**Decisions**

- IDs are unique within a batch. Issue them from an increasing counter and never reuse them within that batch.
- Keep a hash map from ID value to storage slot. `ParticleId` is the public handle, and slots are internal.
- Unknown IDs throw `std::out_of_range`. This keeps the existing checked-access behavior and gives reads and `setState()` the same failure rule.

**Tasks**

- [x] Keep `ParticleBatch::add(const ParticleInitialConditions&)` returning `ParticleId`. Have it register the new ID and slot.
- [x] Resolve the ID to a slot in `mass()`, `position()`, `velocity()`, and `setState()`.
- [x] Add read-only `x()`, `y()`, `z()`, and `masses()` accessors to `ParticleBatch`, each with the signature `std::span<const double> name() const`.
- [x] Update `sim::computeAccel()` to read positions and masses by slot from those views.

**Done when**

- [x] Two particles with distinct positions read back correctly by ID after a third is added.
- [x] An unknown ID throws `std::out_of_range`.

## 2. Connect `System` to the batch

**Decisions**

- `System` owns one `ParticleBatch` and `G`.
- Callers add through `System`. The batch handles storage and assigns the ID.
- Use `system.x().size()` for the number of points to plot. `System::size()` reports the packed solver's body count.

**Tasks**

- [x] Add `System::add(const ParticleInitialConditions&)`, returning the `ParticleId` from `ParticleBatch::add()`.
- [x] Expose read-only position views through `System` using the batch's `x()`, `y()`, and `z()` accessors.

**Done when**

- [x] A caller can create a system, add two particles through it, and read both positions from the system's views.

## 3. Plot initial conditions

- [ ] After setup and before the first simulation step, copy `x`, `y`, and `z` into an owned snapshot.
- [ ] Use that snapshot for both plots. The 2D plot uses `x` and `y`. The 3D plot uses all three axes.
- [ ] Verify the XY projection and height with a particle whose `z` is nonzero. Update the live position and verify that both plots still use the saved coordinates.

## Open question

Should timestep, integrator choice, and output settings use a dedicated run configuration type or stay as launcher arguments? Decide when wiring up the simulation entry point.

## Later

Removal and sorting. Surviving particles keep their IDs. If removal uses swap-and-pop, update the moved particle's slot in the lookup.
