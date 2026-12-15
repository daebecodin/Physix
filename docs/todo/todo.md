#### simulation out put
```
----------------------------------------------------------
Simulation Info:
num_particles: 9
G: 0.00029591220828411956
tf: 73048.0 days (Actual tf = dt * num_steps = 73048.0 days)
dt: 1.0 days
Num_steps: 73048

Output interval: 36.524 days
Estimated solution size: 2001
----------------------------------------------------------
Current time: 73012.00 days
Done! Runtime: 1.1 seconds, Solution size: 2000
```


#### Plot labels

- [ ] - plots have axis labels enabled by default, input bool value to apply the to the plot.

#### Custom system setup

- [ ] Implement a `SystemBuilder` that collects user-supplied particle masses,
  positions, velocities, and unit-dependent constants for custom systems.
- [ ] Add `SystemBuilder::build()` to validate the inputs and construct the system
  through `System::build()`. Verify the workflow by building and running a
  system from custom initial conditions.

#### Gravity

- [ ] Expose gravitational softening as a length in the system's distance
  units. Default to zero and use the chosen value in both the force calculation
  and the matching potential energy used by conservation diagnostics.
- [ ] Add a 3D Barnes–Hut gravity backend with a configurable opening angle.
  Compare its acceleration error and runtime against direct pairwise gravity
  for the same initial conditions.

#### WebAssembly

- [ ] Add an Emscripten build target for the simulation core and a JavaScript
  interface for constructing custom systems, stepping them, and reading
  particle snapshots. Verify a browser run from custom initial conditions.
