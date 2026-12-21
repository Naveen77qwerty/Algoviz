# Algorithm-Visualizer-Sandbox-
A Sandbox for experimenting and visualizing algorithms in an interactive way 


## Build and run

Needs CMake 3.28+, Ninja, a C++20 compiler and GoogleTest.

```sh
cmake --preset release
cmake --build --preset release
./build/release/algoviz
```

Tests with sanitizers: `cmake --preset debug && cmake --build --preset debug && ctest --preset debug`

The app opens on a home screen with every program from my DSA repo in the side list.
`●` has an animation, `○` shows the source only. `↑↓` choose, `enter` opens,
`c` switches between animation, C and C++. Press `?` for all keys.
