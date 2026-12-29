# LogicWorkbench

A tool for learning digital logic: build circuits from gates, simulate them, and check them against a required truth table.

**Status:** early development. The simulation core works and is tested. The visual editor is just starting: the app opens an empty window.

## Roadmap

- [x] Simulation core: gates, inputs, outputs, wires
- [ ] Truth table checker that reports which input fails
- [ ] Visual editor (SDL + Dear ImGui) with undo/redo
- [ ] Challenges, from XOR out of NANDs up to a 4-bit adder, scored by gate count
- [ ] Solved circuits become reusable components
- [ ] Save/load
- [ ] Verilog export

## Build

Requires CMake 3.24+ and a C++20 compiler. The first configure downloads SDL3 and Dear ImGui, so it needs internet access.

    cmake -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

In Visual Studio, use **File > Open > Folder**; it detects the CMake project.

## Layout

- `src/core`: simulation logic, independent of any UI
- `src/app`: the application
- `tests`: unit tests
