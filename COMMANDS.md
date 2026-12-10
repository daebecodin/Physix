# Commands

Build and test the C++ library from the repository root.

```sh
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

## Sun–Earth orbit demos

After configuring the build above, build and run either demo from the repository root.

### 2D orbit

```sh
cmake --build build --target initial_positions_2D -j 4
./build/initial_positions_2D
```

### 3D orbit

```sh
cmake --build build --target initial_positions_3D -j 4
./build/initial_positions_3D
```
