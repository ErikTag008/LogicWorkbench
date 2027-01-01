# LogicWorkbench

[![CI](https://github.com/ErikTag008/LogicWorkbench/actions/workflows/ci.yml/badge.svg)](https://github.com/ErikTag008/LogicWorkbench/actions/workflows/ci.yml)

A digital logic game and editor written in C++20. Build circuits from gates, watch them run live, solve challenges with as few gates as possible, and export your circuits as Verilog.

## Features

- **Live simulation:** flip a switch and the wires, gates and LEDs update immediately.
- **Eight challenges:** from a NOT built out of NAND up to a 2-bit adder. If a circuit is wrong, the checker finds the first input row that fails.
- **Stars for fewer gates:** three stars means using the minimum possible number of gates.
- **Full editor:** drag and drop, multi-select, gates with 2 to 8 inputs, and undo/redo.
- **Saving:** progress is saved automatically, and sandbox circuits can be saved as JSON files.
- **Verilog export:** sandbox circuits become Verilog modules, and the full adder example is checked in ModelSim.

## Controls

| Action | How |
|---|---|
| Add a component | Click it in the palette, or drag it onto the canvas |
| Connect two pins | Drag from one pin to the other |
| Flip a switch | Click its toggle |
| Select several components | Drag a box around them, or Ctrl/Shift + click |
| Select everything | Ctrl + A |
| Delete the selection | Delete or Backspace |
| Undo / redo | Ctrl + Z / Ctrl + Y |
| More options, such as the number of inputs | Right-click a component, pin or wire |

## Verilog export

For example, two of the gates in the [full adder example](examples/full_adder) become:

```verilog
assign w3 = in0 ^ in1;
assign w5 = ~(in0 & in1);
```

The example includes a testbench that tries all 8 input combinations and compares the outputs with `a + b + cin`, so it doesn't repeat the circuit's own logic. This is the exported circuit running in ModelSim:

![ModelSim waveform of the exported full adder](docs/full_adder_waveform.png)

| Signal | Meaning |
|---|---|
| `in0`, `in1`, `in2` | A, B and carry in |
| `out11` | Sum |
| `out12` | Carry out |
| `out13` | On when every input is 0 |
| `out14` | On when every input is 1 |

## Architecture

The simulation in `src/core` knows nothing about the UI. The app in `src/app` draws it with SDL3 and Dear ImGui.

```mermaid
classDiagram
    class Component {
        <<abstract>>
        +SetInput(index, value)
        +GetOutput(index) bool
        +Eval()*
    }
    class MultiInputGate {
        <<abstract>>
        +AddInput() bool
        +RemoveInput(index) bool
    }
    class Circuit {
        +AddComponent(component) size_t
        +RemoveComponent(index) RemovedComponent
        +Connect(wire) bool
        +Eval()
    }
    class Command {
        <<abstract>>
        +Execute()* bool
        +Undo()*
    }
    class CommandHistory {
        +Run(command) bool
        +Undo() bool
        +Redo() bool
    }

    Component <|-- Switch
    Component <|-- LED
    Component <|-- NotGate
    Component <|-- MultiInputGate
    MultiInputGate <|-- AndGate
    MultiInputGate <|-- OrGate
    MultiInputGate <|-- XorGate
    MultiInputGate <|-- NandGate

    Circuit *-- "many" Component
    Circuit *-- "many" Wire

    Command <|-- AddComponentCommand
    Command <|-- ConnectCommand
    Command <|-- MoveCommand
    Command <|-- CommandGroup
    CommandGroup *-- "many" Command
    CommandHistory *-- "many" Command

    Game *-- Editor
    Editor *-- Circuit
    Editor *-- CommandHistory
```

The remove, disconnect and add/remove input commands are left out to keep the diagram small.

### Design decisions

- **The core is independent of the UI.** The test program doesn't link SDL or ImGui, so a UI dependency in `src/core` would break the build.
- **Components share one base class.** `Circuit` only calls the `Component` interface, so adding a gate doesn't change the simulation code.
- **Circuits are evaluated in topological order.** Each component runs once, after everything that feeds it. The same sort detects feedback loops, so a wire that would create one is rejected when it is connected.
- **Edits are Commands.** Each edit knows how to undo itself. A `CommandGroup` turns several edits into one undo step, and rolls back if one of them fails.
- **Removed components leave an empty slot.** Wires and commands refer to components by index, so the other indices must not shift. Undo puts the component back in its old slot.
- **Saves are written to a temporary file first.** It then replaces the old save, so a crash halfway through writing doesn't destroy it.

### Current limits

Circuits are combinational and digital only: every signal is 0 or 1, and there are no clocks or flip-flops yet.

## Build

Requires CMake 3.24+ and a C++20 compiler. The first configure downloads SDL3, Dear ImGui and nlohmann/json, so it needs internet access. On Linux, SDL also needs the packages listed in the [CI workflow](.github/workflows/ci.yml).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure

With Visual Studio's generator the app is `build/Release/logic_workbench.exe`. With Makefiles or Ninja it is `build/logic_workbench`.

In Visual Studio you can also use **File > Open > Folder**; it detects the CMake project.

CI builds the project and runs the tests on Windows and Linux.

## Layout

- `src/core`: simulation, challenges, commands and Verilog export
- `src/app`: editor, menus, drawing and save files
- `tests`: unit tests
- `examples`: circuits to open in the sandbox

## Roadmap

- [ ] Solved circuits become reusable components
- [ ] 4-bit adder challenge
- [ ] Clocks and flip-flops
