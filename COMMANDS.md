# Commands

Run these commands from the repository root. The examples use a CMake generator
such as Unix Makefiles or Ninja.

## Build configurations

Use a separate build directory for each configuration so CMake caches its
options independently.

### Prerequisites

- All builds use CMake 3.27 or newer and a C++20 compiler.
- The default plot backend needs SDL3, Dear ImGui, and an ImPlot3D v0.5 or
  newer checkout. Matplot++ and Gnuplot are needed when using that backend.
- SDL builds need the SDL3 CMake package, the
  [SDL_shadercross CLI](https://github.com/libsdl-org/SDL_shadercross), and
  [Dear ImGui](https://github.com/ocornut/imgui) sources. The SDL recipes below
  point to this checkout's existing local tool copies in `build/_tools/`.

Check the local tool paths before configuring an SDL build.

```sh
test -x build/_tools/SDL3_shadercross/bin/shadercross && \
  test -f build/_tools/imgui-1.92.6/imgui.cpp
```

If you removed `build/_tools/` or are using another checkout, substitute the
paths to your Shadercross executable and Dear ImGui source folder. With
`shadercross` on `PATH`, you can omit `PHYSIX_SHADERCROSS`. If you omit
`PHYSIX_IMGUI_SOURCE_DIR`, CMake uses `vendored/imgui` when present or downloads
the pinned release. If CMake cannot find SDL3 or Matplot++, add
`-DCMAKE_PREFIX_PATH=/path/to/install-prefix` to the configure command.

### Plots only

```sh
cmake -S . -B build/plots -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=ON -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=OFF \
  -DPHYSIX_IMPLOT3D_SOURCE_DIR="$HOME/gh-clones/implot3d" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/plots --parallel 6 && \
ctest --test-dir build/plots --output-on-failure && \
./build/plots/initial_positions_2D
```

### SDL only

```sh
cmake -S . -B build/sdl -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=OFF -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=ON \
  -DPHYSIX_SHADERCROSS="$PWD/build/_tools/SDL3_shadercross/bin/shadercross" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/sdl --parallel 6 && \
ctest --test-dir build/sdl --output-on-failure && \
./build/sdl/physix_sdl
```

### Plots and SDL

```sh
cmake -S . -B build/full -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=ON -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=ON \
  -DPHYSIX_IMPLOT3D_SOURCE_DIR="$HOME/gh-clones/implot3d" \
  -DPHYSIX_SHADERCROSS="$PWD/build/_tools/SDL3_shadercross/bin/shadercross" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/full --parallel 6 && \
ctest --test-dir build/full --output-on-failure && \
./build/full/physix_sdl
```

Run a plot from the same build with `./build/full/initial_positions_2D`.

### Headless

Build the simulation library and tests without the plotting and SDL targets.

```sh
cmake -S . -B build/headless -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=OFF -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=OFF && \
cmake --build build/headless --parallel 6 && \
ctest --test-dir build/headless --output-on-failure
```

### ImPlot3D

ImPlot3D is the default backend when enabled. For a standalone Release plot
build, see [Release plots only](#release-plots-only). Adjust the source paths
for your checkouts.

Add `-DPHYSIX_ENABLE_MATPLOT=ON` to make both backends available in the same
build. For a Matplot++-only build, set `PHYSIX_ENABLE_IMPLOT3D=OFF` and
`PHYSIX_ENABLE_MATPLOT=ON`. Select an installed backend in
`Physix::Plot::Options`.

## Physix SDL app and renderer demo

After configuring an [SDL build](#sdl-only), you can rebuild and run just the
main app. CMake compiles the HLSL in `render/shaders/` to MSL, SPIR-V, and DXIL
in the build directory.

```sh
cmake --build build/sdl --target physix_sdl --parallel 4 && \
./build/sdl/physix_sdl
```

Use **Presets** to load a scene into the current workspace or open another
window. Each workspace has the same **Create**, **Inspect**, and **Options**
controls. Press `C` to arm placement and drag back from the spawn point to set
launch velocity. The white arrow shows the direction the body will travel.
Outside placement mode, click-drag the canvas to pan and click a body to inspect
it. The **Inspect** dropdown switches the highlighted body. Right-click deletes
a body, and Space pauses the scene. Drag the **Inspect** or stats panel by its
title bar to move it. Toggle the background grid in **Options → Show grid**. Press `H` to
open the keymaps and pause the scene until the panel closes.

While you aim, live stepping pauses in that workspace. The preview advances a
copy of the current bodies and the launch candidate using the chosen integrator.
Prediction speed changes the work per frame. Preview integration omits the
Moon-disk preset's accretion rules.

If SDL was installed into a custom prefix such as `~/SDL`, add
`-DCMAKE_PREFIX_PATH="$HOME/SDL"`. To use a local SDL source checkout at
`vendored/SDL`, add `-DPHYSIX_USE_VENDORED_SDL=ON`. Set `PHYSIX_SDL_SOURCE_DIR`
to use another checkout. See [SDL's CMake guide](https://github.com/libsdl-org/SDL/blob/main/docs/README-cmake.md).

The separate `renderer_demo` target opens one window on a live post-impact debris disk with 512 parcels
orbiting an Earth-like primary. It starts without a moonlet. Softened gravity
and inelastic mergers grow clumps, and the surface renderer draws the debris
as smooth shapes. The title shows the largest bound clump's mass relative to
one starting parcel. The simulation uses dimensionless units and a simplified
collision model. WASD pans, `+` / `-` and scroll zoom, `F` fits the view,
Space pauses the simulation, and Escape closes the window.

Create your system before the app so it outlives its view.
`open_window` returns a window ID you can pass to `close_window`.

```cpp
Physix::Render::RenderApp app;
app.open_window("Binary stars", binary, {.width = 700, .height = 500});
app.run(); // Static view. Pass an update callback to advance the system.
```

## Release builds

Use Release for integrator timing comparisons. These commands keep the four
optimized builds separate from the regular builds.

### Release plots only

```sh
cmake -S . -B build/plots-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=ON -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=OFF \
  -DPHYSIX_IMPLOT3D_SOURCE_DIR="$HOME/gh-clones/implot3d" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/plots-release --parallel 6 && \
ctest --test-dir build/plots-release --output-on-failure && \
./build/plots-release/initial_positions_2D
```

### Release SDL only

```sh
cmake -S . -B build/sdl-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=OFF -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=ON \
  -DPHYSIX_SHADERCROSS="$PWD/build/_tools/SDL3_shadercross/bin/shadercross" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/sdl-release --parallel 6 && \
ctest --test-dir build/sdl-release --output-on-failure && \
./build/sdl-release/physix_sdl
```

### Release plots and SDL

```sh
cmake -S . -B build/full-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=ON -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=ON \
  -DPHYSIX_IMPLOT3D_SOURCE_DIR="$HOME/gh-clones/implot3d" \
  -DPHYSIX_SHADERCROSS="$PWD/build/_tools/SDL3_shadercross/bin/shadercross" \
  -DPHYSIX_IMGUI_SOURCE_DIR="$PWD/build/_tools/imgui-1.92.6" && \
cmake --build build/full-release --parallel 6 && \
ctest --test-dir build/full-release --output-on-failure && \
./build/full-release/physix_sdl
```

Run a plot from the same build with `./build/full-release/initial_positions_2D`.

### Release headless

```sh
cmake -S . -B build/headless-release -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON \
  -DPHYSIX_ENABLE_IMPLOT3D=OFF -DPHYSIX_ENABLE_MATPLOT=OFF -DPHYSIX_ENABLE_SDL_GPU=OFF && \
cmake --build build/headless-release --parallel 6 && \
ctest --test-dir build/headless-release --output-on-failure
```

With a multi-config generator such as Xcode or Visual Studio, select Release
with `--config Release` on the build command and `-C Release` on the test
command. For example, the plots executables are typically in
`build/plots-release/Release/`.

## Rebuild after changing code

CMake saves the configuration in each build directory. Rerun the matching
`cmake --build` command after editing source files. To rebuild and run just the
adaptive integrator comparison, use the command for your build mode.

```sh
# Regular plots build
cmake --build build/plots --target adaptive_integrator_comparison --parallel 4 && ./build/plots/adaptive_integrator_comparison

# Release plots build
cmake --build build/plots-release --target adaptive_integrator_comparison --parallel 4 && ./build/plots-release/adaptive_integrator_comparison
```

For another demo, use its executable name in both parts of the command. To
launch an existing executable again, run it directly.
