# Commands

Build and test the C++ library from the repository root.

```sh
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```
