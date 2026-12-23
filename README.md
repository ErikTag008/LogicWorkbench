# LogicWorkbench

A tool for learning digital logic: build circuits from gates, simulate them, and check them against a required truth table.

**Status:** early development. Only the project setup exists so far.

## Roadmap

- [ ] Simulation core: gates, inputs, outputs, wires
- [ ] Truth table checker that reports which input fails
- [ ] Visual editor (SDL + Dear ImGui) with undo/redo
- [ ] Challenges, from XOR out of NANDs up to a 4-bit adder, scored by gate count
- [ ] Solved circuits become reusable components
- [ ] Save/load
- [ ] Verilog export

## Build

Requires CMake 3.24+ and a C++20 compiler.

    cmake -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

In Visual Studio, use **File > Open > Folder**; it detects the CMake project.

## Layout

- `src/core`: simulation logic, independent of any UI
- `src/app`: the application
- `tests`: unit tests
