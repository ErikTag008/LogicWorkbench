# LogicWorkbench

A tool for learning digital logic: build circuits from gates, simulate them, and check them against a required truth table.

**Status:** early development. The simulation core, the visual editor and the challenges work.

## Roadmap

- [x] Simulation core: gates, inputs, outputs, wires
- [x] Truth table checker that reports which input fails
- [x] Visual editor (SDL + Dear ImGui) with undo/redo
- [x] Challenges, from NOT out of NAND up to a 2-bit adder, scored by gate count
- [x] UI design: menus, buttons and standard gate symbols
- [ ] 4-bit adder challenge
- [ ] Solved circuits become reusable components
- [x] Save/load: circuits and stars are saved automatically, and sandbox circuits can be saved to any file
- [ ] Verilog export

## Build

Requires CMake 3.24+ and a C++20 compiler. The first configure downloads SDL3, Dear ImGui and nlohmann/json, so it needs internet access.

    cmake -B build
    cmake --build build --config Debug
    ctest --test-dir build -C Debug --output-on-failure

In Visual Studio, use **File > Open > Folder**; it detects the CMake project.

## Layout

- `src/core`: simulation logic, independent of any UI
- `src/app`: the application
- `tests`: unit tests
