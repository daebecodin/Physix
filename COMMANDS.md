# Physix commands

Run these from the Physix repo.

```sh
cd ~/c++/physix
```

## SDL only

Build and run the SDL workspace. It starts with **Binary orbit**.

```sh
cmake --preset release-sdl && \
  cmake --build --preset release-sdl --target physix_sdl --parallel 6 && \
  ./build/release/sdl/physix_sdl
```

Run the production version with `./build/prod/sdl/physix_sdl` after building `prod-sdl`.
Older builds are stored under `build/archive/`.

## Build configurations

| Features | Release preset | Release directory | Production preset | Production directory |
| --- | --- | --- | --- | --- |
| Simulation library only | `release-none` | `build/release/none` | `prod-none` | `build/prod/none` |
| Plotting | `release-plot` | `build/release/plot` | `prod-plot` | `build/prod/plot` |
| SDL workspace and renderer | `release-sdl` | `build/release/sdl` | `prod-sdl` | `build/prod/sdl` |
| Plotting and SDL | `release-both` | `build/release/both` | `prod-both` | `build/prod/both` |

All presets use CMake's optimized `Release` configuration. The `release-*` presets include tests. The `prod-*` presets build with tests disabled.

```sh
cmake --list-presets
```

## Release builds

Choose a preset from the table. Use the same preset for configure, build, and test. For example, this builds and tests the simulation library without GUI targets.

```sh
cmake --preset release-none && \
  cmake --build --preset release-none --parallel 6 && \
  ctest --preset release-none
```

## Production builds

This builds and runs the production SDL workspace.

```sh
cmake --preset prod-sdl && \
  cmake --build --preset prod-sdl --target physix_sdl --parallel 6 && \
  ./build/prod/sdl/physix_sdl
```

## Plots only

Build and run the plotting demo with ImPlot3D.

```sh
cmake --preset release-plot && \
  cmake --build --preset release-plot --target initial_positions_2D --parallel 6 && \
  ./build/release/plot/initial_positions_2D
```

## Common targets

Pass the target name to `cmake --build --preset <preset> --target <target>`. Run the executable from that preset's directory.

| Preset features | Target | Purpose |
| --- | --- | --- |
| SDL or both | `physix_sdl` | Main SDL app with scene presets |
| SDL or both | `two_body_window`, `two_body_app` | Custom two-body system in the standalone renderer or full app |
| Plot or both | `initial_positions_2D`, `initial_positions_3D` | Solar system plots |
| Plot or both | `two_body_plot` | Two-body orbit plot |
| Plot or both | `adaptive_integrator_comparison` | Adaptive integrator comparison |
| Plot or both | `asteroid_belt`, `debris_playback` | Belt and debris playback |

## ImPlot3D

The plot and combined presets use ImPlot3D from `$HOME/gh-clones/implot3d`.
To also enable Matplot++, add `-DPHYSIX_ENABLE_MATPLOT=ON` when configuring and install Matplot++ and Gnuplot.

## Dependencies

Use CMake 3.27 or newer and a C++20 compiler. The GUI presets require SDL3 and use Dear ImGui from `build/_tools/imgui-1.92.6`. The SDL renderer also uses `build/_tools/SDL3_shadercross/bin/shadercross`.

For tools installed elsewhere, pass the matching cache settings on the configure command.

| Setting | Value |
| --- | --- |
| `-DCMAKE_PREFIX_PATH` | SDL3 or Matplot++ installation prefix |
| `-DPHYSIX_IMGUI_SOURCE_DIR` | Dear ImGui source directory |
| `-DPHYSIX_IMPLOT3D_SOURCE_DIR` | ImPlot3D source directory |
| `-DPHYSIX_SHADERCROSS` | Shadercross executable path |
