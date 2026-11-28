# Astrophysical SPH foundation

The header-only solver is `core/physics/sph.h`, namespace `sim::sph`.
It is independent of graphics. This example runs a small 3D gas annulus in C++
and exports an HTML animation of its x/y projection. The browser plays frames.

From the repository root:

```sh
cd examples/sph-disk
c++ -O2 -std=c++20 disk.cpp -o disk
./disk > disk.html
open disk.html
```

Or, from the root using the existing project dependencies:

```sh
cmake -S . -B build
cmake --build build --target sph_disk sph_tests -j 4
ctest --test-dir build -R '^sph$' --output-on-failure
./build/sph_disk > examples/sph-disk/disk.html
```

## API and units

```cpp
#include "physics/sph.h" // physix's CMake target exports core/.

sim::sph::Options options;
options.gravitational_constant = 1;
options.smoothing_length = 0.2;
options.gravity_softening = 0.05;
sim::sph::Solver solver(options, sim::sph::ideal_gas(5.0 / 3.0));
std::vector<sim::sph::Particle> particles{
    {{-0.1, 0, 0}, {0, -0.1, 0}, 0.5, 0.02},
    {{ 0.1, 0, 0}, {0,  0.1, 0}, 0.5, 0.02}
};
auto state = solver.evaluate(particles);
double dt = std::min(0.001, 0.8 * state.suggested_dt);
solver.step(particles, dt);
```

Use a consistent unit system. Defaults use SI G; the disk uses dimensionless G=1,
central mass=1 and total gas mass=0.01. Specific internal energy has velocity-squared
units. Density is mass/volume, not the surface density of a 2D fluid.

A resolved planet is a three-dimensional sphere of many fluid elements. Its mass
is their sum; smoothing length h is resolution, not planet radius. Initial density
and thermal profiles need an appropriate equation of state and hydrostatic
balance. Merely placing particles in a sphere does not create equilibrium.

A particle with `fluid=false` is a moving gravity-only point mass. It receives
backreaction but contributes no SPH density, pressure or heating. It is not a
sink: the solver does not swallow, merge or remove particles. All fluid elements
interact regardless of material ID.

Supply an equation-of-state callback `(density, specific_energy, material_id)`
returning `Thermodynamics{pressure, sound_speed}` to select material behavior.
The default is an ideal gas, not rock or ice. Current validation requires
nonnegative pressure and internal energy, and there is no solid strength/stress
model. A realistic rock/ice EOS may require adjusting these constraints as well
as providing tabulated thermodynamics. Callbacks must be deterministic.

## Numerical method

A fixed common h and the normalized 3D cubic spline with support radius 2h give:

- `rho_i = sum_j m_j W(r_ij,h)`, including self, over fluid particles.
- `a_i = -sum_j m_j (P_i/rho_i^2 + P_j/rho_j^2 + Pi_ij) grad_i W_ij`.
- `du_i/dt = sum_j m_j (P_i/rho_i^2 + Pi_ij/2) v_ij dot grad_i W_ij`.
- For approaching pairs, `mu = h (v_ij dot r_ij)/(r_ij^2 + 0.01 h^2)` and
  `Pi_ij = (-alpha c_mean mu + beta mu^2)/rho_mean`; otherwise viscosity is zero.
- All masses feel Plummer gravity:
  `a_i = -G sum_j m_j r_ij/(r_ij^2+epsilon^2)^(3/2)`.

Paired forces conserve momentum and pressure/viscous work balances kinetic and
thermal energy at the derivative level. The matching gravitational potential is
`-G m_i m_j/sqrt(r_ij^2+epsilon^2)`. Explicit midpoint RK2 advances position,
velocity and internal energy together; it introduces finite-step energy error
and is not symplectic. Negative thermal energy is rejected, never silently clamped.

The timestep estimate combines acoustic/viscous signals, acceleration, gravity
crossing and energy-loss limits. It is a heuristic, not an error tolerance.
`step` checks the initial and midpoint limits, validates the candidate state,
and commits only on success. On a stability rejection reduce dt and retry;
do not hide configuration errors in an unbounded loop. The example bounds retries.

## Scope and verification

This is an O(N^2), fixed-resolution CPU foundation for small experiments, not a
production formation solver. There is no adaptive h, spatial/tree acceleration,
cooling, sink accretion, magnetic field, solid strength or material interface
model. Gas disks and particulate planetary rings require different additional
physics. Artificial shock viscosity is not prescribed physical disk viscosity
and can cause unwanted angular-momentum transport in shear.

The example has finite thickness and a 3D kernel, but is not vertically relaxed
or calibrated as an accretion solution. Planet initial conditions and EOS models
still need hydrostatic and convergence validation.

`tests/sph.cpp` checks kernel normalization/gradients, density self terms,
pressure direction, pair momentum and energy work, shock heating, integrated
energy/momentum, RK2 convergence, softened gravity, point-mass exclusion,
material dispatch and rejected-step state preservation. These checks do not
replace shock-tube, collapse or hydrostatic-planet benchmarks.

The fixed-h equations follow Daniel Price's
[Smoothed particle hydrodynamics and magnetohydrodynamics](https://users.monash.edu.au/~dprice/pubs/spmhd/price-spmhd-jcp.pdf).
The requested 2D water source was not present in this checkout; the supplied
shell commands were used as the example's run interface.
