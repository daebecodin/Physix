# Physix

A C++20 physics library for N-body gravity, finite-radius contact, and
smoothed particle hydrodynamics (SPH).

## Build and test

Requires CMake 3.27+ and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

## Project organization

| Path | Responsibility |
| --- | --- |
| `core/bodies/vector3.h` | Shared float/double vector implementation |
| `core/physics/nbody.*` | Packed-state N-body derivatives |
| `core/physics/sph.h` | SPH, softened gravity, grain contacts and thermal evolution |
| `core/physics/gravity_tree.h` | Mutual octree gravity for particle systems |
| `core/physics/contact.h` | Finite-radius sphere contacts |
| `core/integrators/` | Euler step and integrator work in progress |
| `core/system/` | Initial conditions and gravity-only simulation state |
| `core/particle/` | ParticleBatch storage prototype |
| `include/physix/`, `src/` | Orbital and projectile library APIs |
| `tests/` | Native C++ physics tests |

`Vec3` is a compatibility alias for `Vector<double>`. The orbital library uses
SI-gravity leapfrog. `core/system/System` uses configurable gravity and supports
Euler and softened leapfrog. The SPH solver uses softened gravity and explicit
midpoint RK2. These paths currently have separate state and force laws.

See [docs/sph.md](docs/sph.md) for SPH equations, units, and limitations.
