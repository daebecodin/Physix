# Compile-time evaluation diff report

The C++ diff adds 131 lines and removes 47 across 12 source and test files.
Fixed data and pure calculations can now be checked during compilation while
the same math functions continue to operate on live simulation inputs.

| Area | Change |
| --- | --- |
| Shared math and gravity | Made squared magnitude, cross product, inverse-square magnitude, and direction scaling `constexpr`. Added compile-time examples in the system test. [Numerical helpers](../../core/math/numerical.h) · [Gravity helpers](../../core/math/gravity_detail.h) · [System test](../../tests/system_test.cpp) |
| Barnes–Hut | Made octant indexing and child geometry `constexpr`. Assertions check the XYZ bit order, how a point on a split is assigned, and the child center for a mixed octant. [Octree](../../core/barns-hut/bhtree.cpp) |
| SPH | Moved the existing cubic-spline shape and gradient-factor formulas into the shared internal header as `constexpr` functions. Assertions cover the origin, the join between polynomial pieces, and the kernel cutoff. [Shared kernel math](../../core/sph/sph_detail.h) · [Assertions](../../core/sph/sph.cpp) |
| Embedded Runge–Kutta | Added a `consteval` validator for RKF45, DOPRI54, RKF78, and DVERK65. It checks that each stage uses earlier derivatives, stage row sums match the listed times, both output weight sets sum to one within `1e-12`, and the embedded orders are positive and increasing. These are coefficient consistency checks. [Tableaus](../../core/integrators/rk4-embedded.h) |
| Built-in presets | Added a `consteval` catalog validator for unique nonempty names, build functions, and finite timestep, simulation speed, launch scale, and camera scale. Timesteps and camera scales must be positive. Speed and launch scale may be zero. [Preset catalog](../../demo/presets/catalog.cpp) |
| Plotting and demos | Made the ImPlot3D sample-index helper `constexpr` and checked its single-sample and final-sample cases. Made the 3D Solar System demo's fixed camera offset `constexpr`. [Trajectory view](../../core/plot/implot3d/trajectory.cpp) · [3D demo](../../demo/plots/initial_positions_3D.cpp) |
| SDL workspace | Made `Point` arithmetic and XYZ conversion usable in constant expressions. The workspace test checks them at build time. [Workspace points](../../render/app/workspace_scene.h) · [Workspace test](../../tests/workspace_scene_test.cpp) |

## Validation

- Four temporary compiler checks verified rejection of incorrect RK weights,
  a stage using its own derivative, a duplicate preset, and a zero preset timestep.
- `release-none` built and passed both CTest tests. The build reported 40
  unused-variable diagnostics in the system test with Release assertions disabled.
- `release-both` built the SDL app and ImPlot3D demos and passed all three
  CTest tests.
- An optimized build with SDL, both plotting backends, and assertions enabled
  (`-O2 -g -UNDEBUG`) passed all three CTest tests.
- Debug builds with SDL, ImPlot3D, and Matplot++ completed with zero warning
  diagnostics on both the original commit and the updated code. Both passed
  `particle` and `system`. In both builds, `workspace_scene` stopped with
  `The scene did not reach the requested time.`
