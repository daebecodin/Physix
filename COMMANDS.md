# Commands

Run these commands from the repository root. The examples use a CMake generator
such as Unix Makefiles or Ninja.

## Regular build

Configure and build the project in `build/`.

```sh
cmake -S . -B build
cmake --build build --parallel 4
```

Run either demo.

```sh
./build/initial_positions_2D
./build/initial_positions_3D
```

Run the tests from the regular build.

```sh
ctest --test-dir build --output-on-failure
```

## Release build

Configure and build with optimizations in `build/release/`.

```sh
cmake -S . -B build/release -DCMAKE_BUILD_TYPE=Release
cmake --build build/release --parallel 4
```

Run either Release demo.

```sh
./build/release/initial_positions_2D
./build/release/initial_positions_3D
```

With a multi-config generator such as Xcode or Visual Studio, select Release
with `cmake --build build/release --config Release --parallel 4`. The executable
is typically in `build/release/Release/`.

## Rebuild after changing code

CMake saves the configuration in each build directory. Rerun the matching
`cmake --build` command after editing source files. To rebuild and run just the
2D demo, use the command for your build mode.

```sh
# Regular
cmake --build build --target initial_positions_2D --parallel 4 && ./build/initial_positions_2D

# Release
cmake --build build/release --target initial_positions_2D --parallel 4 && ./build/release/initial_positions_2D
```

For the 3D demo, replace `initial_positions_2D` with `initial_positions_3D` in
both parts of the command. To launch an existing executable again, run it directly.
