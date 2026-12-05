# Tower-Defense

## Prerequisites
- CMake 3.22+
- A C++20-compatible compiler (GCC, Clang, or MSVC)
- Git (used by CMake `FetchContent` to download Raylib, Dear ImGui, and rlImGui on first configure)

## Build
```bash
cmake -S . -B build
cmake --build build
```

Run the game:
```bash
./build/TowerDefense
```

## Testing
Build and run all tests with CTest:
```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

You can also run individual test binaries directly:
```bash
./build/VectorTests
./build/SparseSetTests
```

## Credits & Licenses

- **Fonts:** [Noto Sans](https://fonts.google.com/noto/specimen/Noto+Sans) and [Noto Sans JP](https://fonts.google.com/noto/specimen/Noto+Sans+JP) by Google, licensed under the [SIL Open Font License 1.1](https://openfontlicense.org/).
