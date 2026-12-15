# Commands

Run these commands from the repository root. The examples use a CMake generator
such as Unix Makefiles or Ninja.

## Regular build

Configure and build the project in `build/`.

```sh
cmake -S . -B build
cmake --build build --parallel 4
```

Run a demo.

```sh
./build/initial_positions_2D
./build/initial_positions_3D
./build/fixed_step_comparison
./build/integrator_comparison
./build/adaptive_integrator_comparison
```

Run the tests from the regular build.

```sh
ctest --test-dir build --output-on-failure
```

## Release build

Configure and build with optimizations in `build/release/`. Use Release for
integrator timing comparisons.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
```

Run a Release demo.

```sh
./build/release/initial_positions_2D
./build/release/initial_positions_3D
./build/release/fixed_step_comparison
./build/release/integrator_comparison
./build/release/adaptive_integrator_comparison
```

With a multi-config generator such as Xcode or Visual Studio, select Release
with `cmake --build build/release --config Release --parallel 4`. The executable
is typically in `build/release/Release/`.

## Rebuild after changing code

CMake saves the configuration in each build directory. Rerun the matching
`cmake --build` command after editing source files. To rebuild and run just the
adaptive integrator comparison, use the command for your build mode.

```sh
# Regular
cmake --build build --target adaptive_integrator_comparison --parallel 4 && ./build/adaptive_integrator_comparison

# Release
cmake --build build/release --target adaptive_integrator_comparison --parallel 4 && ./build/release/adaptive_integrator_comparison
```

For another demo, use its executable name in both parts of the command. To
launch an existing executable again, run it directly.
