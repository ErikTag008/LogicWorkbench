#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include "app/SaveData.h"
#include "core/Challenge.h"
#include "core/Circuit.h"
#include "core/CircuitCommands.h"
#include "core/Command.h"
#include "core/Gates.h"
#include "core/LED.h"
#include "core/Switch.h"
#include "core/TruthTable.h"
#include "core/VerilogExport.h"

int failedCount = 0;

void check(const std::string& name, bool passed) {
    if (passed) {
        std::cout << "PASS  " << name << '\n';
    } else {
        std::cout << "FAIL  " << name << '\n';
        failedCount++;
    }
}

void checkGate(const std::string& name, Component& gate,
    const std::vector<bool>& inputs, bool expected)
{
    for (size_t i = 0; i < inputs.size(); ++i)
    {
        gate.SetInput(i, inputs[i]);
    }
    gate.Eval();
    check(name, gate.GetOutput(0) == expected);
}

void testAndGate()
{
    AndGate and2;
    checkGate("AND 0 0 gives 0", and2, { false, false }, false);
    checkGate("AND 0 1 gives 0", and2, { false, true }, false);
    checkGate("AND 1 0 gives 0", and2, { true, false }, false);
    checkGate("AND 1 1 gives 1", and2, { true, true }, true);

    AndGate and3(3);
    checkGate("AND 1 1 0 gives 0", and3, { true, true, false }, false);
    checkGate("AND 0 1 1 gives 0", and3, { false, true, true }, false);
    checkGate("AND 1 1 1 gives 1", and3, { true, true, true }, true);
}

void testOrGate()
{
    OrGate or2;
    checkGate("OR 0 0 gives 0", or2, { false, false }, false);
    checkGate("OR 0 1 gives 1", or2, { false, true }, true);
    checkGate("OR 1 0 gives 1", or2, { true, false }, true);
    checkGate("OR 1 1 gives 1", or2, { true, true }, true);

    OrGate or3(3);
    checkGate("OR 0 0 0 gives 0", or3, { false, false, false }, false);
    checkGate("OR 1 0 0 gives 1", or3, { true, false, false }, true);
    checkGate("OR 0 0 1 gives 1", or3, { false, false, true }, true);
}

void testXorGate()
{
    XorGate xor2;
    checkGate("XOR 0 0 gives 0", xor2, { false, false }, false);
    checkGate("XOR 0 1 gives 1", xor2, { false, true }, true);
    checkGate("XOR 1 0 gives 1", xor2, { true, false }, true);
    checkGate("XOR 1 1 gives 0", xor2, { true, true }, false);

    XorGate xor3(3);
    checkGate("XOR 1 1 0 gives 0", xor3, { true, true, false }, false);
    checkGate("XOR 0 0 1 gives 1", xor3, { false, false, true }, true);
    checkGate("XOR 1 1 1 gives 1", xor3, { true, true, true }, true);
}

void testNandGate()
{
    NandGate nand2;
    checkGate("NAND 0 0 gives 1", nand2, { false, false }, true);
    checkGate("NAND 0 1 gives 1", nand2, { false, true }, true);
    checkGate("NAND 1 0 gives 1", nand2, { true, false }, true);
    checkGate("NAND 1 1 gives 0", nand2, { true, true }, false);

    NandGate nand3(3);
    checkGate("NAND 0 0 0 gives 1", nand3, { false, false, false }, true);
    checkGate("NAND 0 0 1 gives 1", nand3, { false, false, true }, true);
    checkGate("NAND 1 1 0 gives 1", nand3, { true, true, false }, true);
    checkGate("NAND 1 1 1 gives 0", nand3, { true, true, true }, false);
}

void testNotGate()
{
    NotGate notGate;
    checkGate("NOT 0 gives 1", notGate, { false }, true);
    checkGate("NOT 1 gives 0", notGate, { true }, false);
}

void testSwitch()
{
    Switch sw;
    sw.Eval();
    check("Switch starts at 0", sw.GetOutput(0) == false);

    sw.Set(true);
    check("Switch output waits for Eval", sw.GetOutput(0) == false);
    sw.Eval();
    check("Switch Set 1 gives 1", sw.GetOutput(0) == true);

    sw.Toggle();
    sw.Eval();
    check("Switch Toggle from 1 gives 0", sw.GetOutput(0) == false);

    sw.Toggle();
    sw.Eval();
    check("Switch Toggle from 0 gives 1", sw.GetOutput(0) == true);
}

void testLED()
{
    LED led;
    check("LED starts unlit", led.IsLit() == false);

    led.SetInput(0, true);
    led.Eval();
    check("LED input 1 is lit", led.IsLit() == true);

    led.SetInput(0, false);
    led.Eval();
    check("LED input 0 is unlit", led.IsLit() == false);
}


void testHandWiredAnd()
{
    Switch a;
    Switch b;
    AndGate gate;
    LED led;

    a.Set(true);
    b.Set(true);

    a.Eval();
    b.Eval();
    gate.SetInput(0, a.GetOutput());
    gate.SetInput(1, b.GetOutput());
    gate.Eval();
    led.SetInput(0, gate.GetOutput());
    led.Eval();
    check("Circuit 1 AND 1 lights the LED", led.IsLit() == true);

    b.Set(false);

    a.Eval();
    b.Eval();
    gate.SetInput(0, a.GetOutput(0));
    gate.SetInput(1, b.GetOutput(0));
    gate.Eval();
    led.SetInput(0, gate.GetOutput(0));
    led.Eval();
    check("Circuit 1 AND 0 leaves the LED unlit", led.IsLit() == false);
}

void testCircuitComponents()
{
    Circuit circuit;

    auto sw = std::make_unique<Switch>();
    Component* swPtr = sw.get();  

    size_t swIndex = circuit.AddComponent(std::move(sw));
    size_t gateIndex = circuit.AddComponent(std::make_unique<AndGate>());
    check("Circuit first component gets index 0", swIndex == 0);
    check("Circuit second component gets index 1", gateIndex == 1);
    check("Circuit GetComponent returns the added object", &circuit.GetComponent(swIndex) == swPtr);

    bool threw = false;
    try
    {
        circuit.AddComponent(nullptr);
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    check("Circuit rejects a null component", threw);
}

void testCircuitConnect()
{
    Circuit circuit;
    size_t a = circuit.AddComponent(std::make_unique<Switch>());
    size_t b = circuit.AddComponent(std::make_unique<Switch>());
    size_t gate = circuit.AddComponent(std::make_unique<AndGate>());
    size_t led = circuit.AddComponent(std::make_unique<LED>());

    check("Connect rejects a missing source", !circuit.Connect(Wire{ 99, 0, gate, 0 }));
    check("Connect rejects a missing target", !circuit.Connect(Wire{ a, 0, 99, 0 }));
    check("Connect rejects a bad output pin", !circuit.Connect(Wire{ a, 1, gate, 0 }));
    check("Connect rejects a bad input pin", !circuit.Connect(Wire{ a, 0, gate, 2 }));
    check("Connect rejects an LED as source", !circuit.Connect(Wire{ led, 0, gate, 0 }));

    check("Connect accepts a valid wire", circuit.Connect(Wire{ a, 0, gate, 0 }));
    check("Connect rejects a second wire into the same input", !circuit.Connect(Wire{ b, 0, gate, 0 }));
    check("Connect lets one output feed both inputs of a gate", circuit.Connect(Wire{ a, 0, gate, 1 }));
    check("Connect lets one output feed another component", circuit.Connect(Wire{ a, 0, led, 0 }));
}

void testCircuitEvalOrder()
{
    Circuit circuit;
    auto ledOwner = std::make_unique<LED>();
    auto aOwner = std::make_unique<Switch>();
    auto bOwner = std::make_unique<Switch>();
    LED* ledPtr = ledOwner.get();  
    Switch* aPtr = aOwner.get();
    Switch* bPtr = bOwner.get();

    size_t led = circuit.AddComponent(std::move(ledOwner));
    size_t gate = circuit.AddComponent(std::make_unique<AndGate>());
    size_t a = circuit.AddComponent(std::move(aOwner));
    size_t b = circuit.AddComponent(std::move(bOwner));

    circuit.Connect(Wire{ gate, 0, led, 0 });
    circuit.Connect(Wire{ a, 0, gate, 0 });
    circuit.Connect(Wire{ b, 0, gate, 1 });

    aPtr->Set(true);
    bPtr->Set(true);
    circuit.Eval();
    check("Circuit Eval 1 AND 1 lights the LED", ledPtr->IsLit() == true);

    bPtr->Set(false);
    circuit.Eval();
    check("Circuit Eval 1 AND 0 turns the LED off", ledPtr->IsLit() == false);
}

void testCircuitXorFromNands()
{
    Circuit circuit;
    auto aOwner = std::make_unique<Switch>();
    auto bOwner = std::make_unique<Switch>();
    auto ledOwner = std::make_unique<LED>();
    Switch* aPtr = aOwner.get();
    Switch* bPtr = bOwner.get();
    LED* ledPtr = ledOwner.get();

    size_t a = circuit.AddComponent(std::move(aOwner));
    size_t b = circuit.AddComponent(std::move(bOwner));
    size_t first = circuit.AddComponent(std::make_unique<NandGate>());
    size_t top = circuit.AddComponent(std::make_unique<NandGate>());
    size_t bottom = circuit.AddComponent(std::make_unique<NandGate>());
    size_t last = circuit.AddComponent(std::make_unique<NandGate>());
    size_t led = circuit.AddComponent(std::move(ledOwner));

    circuit.Connect(Wire{ a, 0, first, 0 });
    circuit.Connect(Wire{ b, 0, first, 1 });
    circuit.Connect(Wire{ a, 0, top, 0 });
    circuit.Connect(Wire{ first, 0, top, 1 });
    circuit.Connect(Wire{ first, 0, bottom, 0 });
    circuit.Connect(Wire{ b, 0, bottom, 1 });
    circuit.Connect(Wire{ top, 0, last, 0 });
    circuit.Connect(Wire{ bottom, 0, last, 1 });
    circuit.Connect(Wire{ last, 0, led, 0 });

    for (bool aValue : { false, true })
    {
        for (bool bValue : { false, true })
        {
            aPtr->Set(aValue);
            bPtr->Set(bValue);
            circuit.Eval();

            std::string name = "XOR from NANDs " + std::to_string(aValue) + " " + std::to_string(bValue);
            check(name, ledPtr->IsLit() == (aValue != bValue));
        }
    }
}

void testCircuitRejectsLoops()
{
    Circuit circuit;
    auto swOwner = std::make_unique<Switch>();
    Switch* swPtr = swOwner.get();

    size_t first = circuit.AddComponent(std::make_unique<NotGate>());
    size_t second = circuit.AddComponent(std::make_unique<NotGate>());
    size_t sw = circuit.AddComponent(std::move(swOwner));

    check("Connect rejects a gate wired to itself", !circuit.Connect(Wire{ first, 0, first, 0 }));

    check("Connect accepts the first half of a loop", circuit.Connect(Wire{ first, 0, second, 0 }));
    check("Connect rejects the wire that closes a loop", !circuit.Connect(Wire{ second, 0, first, 0 }));

    check("Connect can reuse the input after a rejected loop", circuit.Connect(Wire{ sw, 0, first, 0 }));

    swPtr->Set(true);
    circuit.Eval();
    check("Circuit still works after a rejected loop", circuit.GetComponent(second).GetOutput() == true);
}

void testCircuitDisconnect()
{
    Circuit circuit;
    size_t sw = circuit.AddComponent(std::make_unique<Switch>());
    size_t first = circuit.AddComponent(std::make_unique<NotGate>());
    size_t second = circuit.AddComponent(std::make_unique<NotGate>());
    Wire swToFirst{ sw, 0, first, 0 };
    Wire firstToSecond{ first, 0, second, 0 };
    circuit.Connect(swToFirst);
    circuit.Connect(firstToSecond);

    circuit.Eval();
    check("Second NOT gives 0 while wired", circuit.GetComponent(second).GetOutput() == false);

    check("Disconnect removes a wire", circuit.Disconnect(firstToSecond));
    check("Disconnect rejects a wire that is not there", !circuit.Disconnect(firstToSecond));
    check("Disconnect keeps the other wire", circuit.GetWires() == std::vector<Wire>{ swToFirst });

    circuit.Eval();
    check("Disconnect resets the input to 0", circuit.GetComponent(second).GetOutput() == true);
    check("Connect can reuse a disconnected input", circuit.Connect(firstToSecond));
}

void testCircuitRemoveAndRestore()
{
    Circuit circuit;
    auto swOwner = std::make_unique<Switch>();
    auto ledOwner = std::make_unique<LED>();
    Switch* swPtr = swOwner.get();
    LED* ledPtr = ledOwner.get();
    size_t sw = circuit.AddComponent(std::move(swOwner));
    size_t first = circuit.AddComponent(std::make_unique<NotGate>());
    size_t second = circuit.AddComponent(std::make_unique<NotGate>());
    size_t led = circuit.AddComponent(std::move(ledOwner));
    circuit.Connect(Wire{ sw, 0, first, 0 });
    circuit.Connect(Wire{ first, 0, second, 0 });
    circuit.Connect(Wire{ second, 0, led, 0 });

    swPtr->Set(true);
    circuit.Eval();
    check("Two NOTs pass 1 through", ledPtr->IsLit() == true);
    swPtr->Set(false);
    circuit.Eval();

    RemovedComponent removed = circuit.RemoveComponent(first);
    check("Remove empties the slot", !circuit.HasComponent(first));
    check("Remove lowers the component count", circuit.GetComponentCount() == 3);
    check("Remove keeps the slot count", circuit.GetSlotCount() == 4);
    check("Remove takes only the touching wires",
        removed.wires.size() == 2 && circuit.GetWires() == std::vector<Wire>{ Wire{ second, 0, led, 0 } });
    check("Remove keeps other indices", &circuit.GetComponent(led) == ledPtr);
    check("Connect rejects an empty slot", !circuit.Connect(Wire{ sw, 0, first, 0 }));

    circuit.Eval();
    check("Circuit works around an empty slot", ledPtr->IsLit() == true);
    check("Connect still works next to an empty slot", circuit.Connect(Wire{ sw, 0, second, 0 }));
    circuit.Disconnect(Wire{ sw, 0, second, 0 });

    size_t added = circuit.AddComponent(std::make_unique<AndGate>());
    check("Add does not reuse the empty slot", added == 4);

    circuit.RestoreComponent(std::move(removed));
    check("Restore puts the component back in its slot", circuit.HasComponent(first));
    check("Restore puts the wires back", circuit.GetWires().size() == 3);
    circuit.Eval();
    check("Restored circuit gives 0 for 0", ledPtr->IsLit() == false);
    swPtr->Set(true);
    circuit.Eval();
    check("Restored circuit gives 1 for 1", ledPtr->IsLit() == true);
}

void testCircuitBadRemoves()
{
    Circuit circuit;
    size_t gate = circuit.AddComponent(std::make_unique<NotGate>());
    RemovedComponent removed = circuit.RemoveComponent(gate);

    int throwCount = 0;
    try { circuit.RemoveComponent(gate); }
    catch (const std::invalid_argument&) { ++throwCount; }
    try { circuit.RemoveComponent(99); }
    catch (const std::invalid_argument&) { ++throwCount; }
    try { circuit.GetComponent(gate); }
    catch (const std::invalid_argument&) { ++throwCount; }
    check("Remove and GetComponent reject empty and missing slots", throwCount == 3);

    circuit.RestoreComponent(std::move(removed));
    RemovedComponent duplicate;
    duplicate.index = gate;
    duplicate.component = std::make_unique<NotGate>();
    bool threw = false;
    try { circuit.RestoreComponent(std::move(duplicate)); }
    catch (const std::invalid_argument&) { threw = true; }
    check("Restore rejects a slot that is in use", threw);
}

void testCircuitChangeInputs()
{
    Circuit circuit;
    size_t a = circuit.AddComponent(std::make_unique<Switch>());
    size_t b = circuit.AddComponent(std::make_unique<Switch>());
    size_t c = circuit.AddComponent(std::make_unique<Switch>());
    size_t gate = circuit.AddComponent(std::make_unique<AndGate>());
    circuit.Connect(Wire{ a, 0, gate, 0 });
    circuit.Connect(Wire{ b, 0, gate, 1 });

    check("AddInput adds an input", circuit.AddInput(gate) && circuit.GetComponent(gate).GetInputCount() == 3);
    check("AddInput keeps the wires",
        circuit.GetWires() == std::vector<Wire>{ Wire{ a, 0, gate, 0 }, Wire{ b, 0, gate, 1 } });
    check("The new input can be wired", circuit.Connect(Wire{ c, 0, gate, 2 }));

    check("RemoveInput removes a middle input",
        circuit.RemoveInput(gate, 1) && circuit.GetComponent(gate).GetInputCount() == 2);
    check("RemoveInput keeps the other wires on their inputs",
        circuit.GetWires() == std::vector<Wire>{ Wire{ a, 0, gate, 0 }, Wire{ c, 0, gate, 1 } });

    dynamic_cast<Switch&>(circuit.GetComponent(a)).Set(true);
    dynamic_cast<Switch&>(circuit.GetComponent(c)).Set(true);
    circuit.Eval();
    check("Gate works after RemoveInput", circuit.GetComponent(gate).GetOutput() == true);

    check("RemoveInput stops at the minimum", !circuit.RemoveInput(gate, 0) && circuit.GetWires().size() == 2);
    while (circuit.AddInput(gate)) {}
    check("AddInput stops at the maximum",
        circuit.GetComponent(gate).GetInputCount() == MultiInputGate::MaxInputs);
    check("RemoveInput rejects a missing input", !circuit.RemoveInput(gate, 99));

    size_t notGate = circuit.AddComponent(std::make_unique<NotGate>());
    check("NOT keeps its one input", !circuit.AddInput(notGate) && !circuit.RemoveInput(notGate, 0));
    check("Input changes reject a missing component", !circuit.AddInput(99) && !circuit.RemoveInput(99, 0));
}

void testCommandHistory()
{
    Circuit circuit;
    CommandHistory history;
    check("Nothing to undo or redo at first", !history.Undo() && !history.Redo());

    history.Run(std::make_unique<AddComponentCommand>(circuit, std::make_unique<Switch>()));
    history.Run(std::make_unique<AddComponentCommand>(circuit, std::make_unique<NotGate>()));
    Wire wire{ 0, 0, 1, 0 };
    history.Run(std::make_unique<ConnectCommand>(circuit, wire));
    check("A rejected wire is not added to the history",
        !history.Run(std::make_unique<ConnectCommand>(circuit, wire)));

    history.Undo();
    check("Undo removes the wire", circuit.GetWires().empty() && circuit.GetComponentCount() == 2);
    history.Undo();
    history.Undo();
    check("Undo removes added components", circuit.GetComponentCount() == 0 && !history.CanUndo());

    while (history.Redo()) {}
    check("Redo brings everything back to the same slots",
        circuit.HasComponent(0) && circuit.HasComponent(1) && circuit.GetWires() == std::vector<Wire>{ wire });

    history.Run(std::make_unique<DisconnectCommand>(circuit, wire));
    history.Undo();
    check("Undo restores a removed wire", circuit.GetWires() == std::vector<Wire>{ wire });
    check("The removal can be redone", history.CanRedo());
    history.Run(std::make_unique<AddComponentCommand>(circuit, std::make_unique<LED>()));
    check("A new command clears the redo list", !history.CanRedo());
}

void testCommandRemoveInput()
{
    Circuit circuit;
    CommandHistory history;
    size_t a = circuit.AddComponent(std::make_unique<Switch>());
    size_t b = circuit.AddComponent(std::make_unique<Switch>());
    size_t gate = circuit.AddComponent(std::make_unique<OrGate>(4));
    circuit.Connect(Wire{ a, 0, gate, 1 });
    circuit.Connect(Wire{ b, 0, gate, 2 });
    dynamic_cast<Switch&>(circuit.GetComponent(b)).Set(true);
    circuit.Eval();

    history.Run(std::make_unique<RemoveInputCommand>(circuit, gate, 1));
    check("RemoveInputCommand moves the later wire", circuit.GetWires() == std::vector<Wire>{ Wire{ b, 0, gate, 1 } });
    history.Undo();
    check("Undo puts the input and both wires back", circuit.GetComponent(gate).GetInputCount() == 4 &&
        circuit.GetWires() == std::vector<Wire>{ Wire{ b, 0, gate, 2 }, Wire{ a, 0, gate, 1 } });

    dynamic_cast<Switch&>(circuit.GetComponent(b)).Set(false);
    circuit.Eval();
    check("Undo leaves no old value on an input", circuit.GetComponent(gate).GetOutput() == false);

    history.Run(std::make_unique<AddInputCommand>(circuit, gate));
    history.Undo();
    check("Undo removes an added input", circuit.GetComponent(gate).GetInputCount() == 4 && circuit.GetWires().size() == 2);
}

void testCommandGroup()
{
    Circuit circuit;
    CommandHistory history;
    size_t sw = circuit.AddComponent(std::make_unique<Switch>());
    size_t first = circuit.AddComponent(std::make_unique<NotGate>());
    size_t second = circuit.AddComponent(std::make_unique<NotGate>());
    circuit.Connect(Wire{ sw, 0, first, 0 });
    circuit.Connect(Wire{ first, 0, second, 0 });

    auto group = std::make_unique<CommandGroup>();
    group->Add(std::make_unique<RemoveComponentCommand>(circuit, first));
    group->Add(std::make_unique<RemoveComponentCommand>(circuit, second));
    history.Run(std::move(group));
    check("Group removes both components", circuit.GetComponentCount() == 1 && circuit.GetWires().empty());
    history.Undo();
    check("One undo restores the group and its wires",
        circuit.GetComponentCount() == 3 && circuit.GetWires().size() == 2 && !history.CanUndo());
    history.Redo();
    check("One redo removes the group again", circuit.GetComponentCount() == 1);
    history.Undo();

    auto failing = std::make_unique<CommandGroup>();
    failing->Add(std::make_unique<RemoveComponentCommand>(circuit, first));
    failing->Add(std::make_unique<RemoveComponentCommand>(circuit, 99));
    check("A group with a failing command changes nothing", !history.Run(std::move(failing)) &&
        circuit.GetComponentCount() == 3 && circuit.GetWires().size() == 2);
    check("An empty group is not added to the history",
        !history.Run(std::make_unique<CommandGroup>()) && !history.CanUndo());
}

void checkMismatch(const std::string& name, const std::optional<Mismatch>& mismatch,
    size_t row, size_t output)
{
    check(name, mismatch.has_value() && mismatch->row == row && mismatch->output == output);
}

void testTruthTableXor()
{
    Circuit circuit;
    auto aOwner = std::make_unique<Switch>();
    auto bOwner = std::make_unique<Switch>();
    auto ledOwner = std::make_unique<LED>();
    Switch* aPtr = aOwner.get();
    Switch* bPtr = bOwner.get();
    LED* ledPtr = ledOwner.get();

    size_t a = circuit.AddComponent(std::move(aOwner));
    size_t b = circuit.AddComponent(std::move(bOwner));
    size_t gate = circuit.AddComponent(std::make_unique<XorGate>());
    size_t led = circuit.AddComponent(std::move(ledOwner));

    circuit.Connect(Wire{ a, 0, gate, 0 });
    circuit.Connect(Wire{ b, 0, gate, 1 });
    circuit.Connect(Wire{ gate, 0, led, 0 });

    check("Truth table XOR circuit matches XOR",
        CheckTruthTable(circuit, { aPtr, bPtr }, { ledPtr }, { { false }, { true }, { true }, { false } }) == std::nullopt);
    checkMismatch("Truth table reports the first wrong row",
        CheckTruthTable(circuit, { aPtr, bPtr }, { ledPtr }, { { false }, { false }, { false }, { true } }), 1, 0);
    checkMismatch("Truth table notices when only the last row is wrong",
        CheckTruthTable(circuit, { aPtr, bPtr }, { ledPtr }, { { false }, { true }, { true }, { true } }), 3, 0);
}

void testTruthTableOrder()
{
    Circuit circuit;
    auto aOwner = std::make_unique<Switch>();
    auto bOwner = std::make_unique<Switch>();
    auto firstOwner = std::make_unique<LED>();
    auto secondOwner = std::make_unique<LED>();
    Switch* aPtr = aOwner.get();
    Switch* bPtr = bOwner.get();
    LED* firstPtr = firstOwner.get();
    LED* secondPtr = secondOwner.get();

    size_t a = circuit.AddComponent(std::move(aOwner));
    size_t b = circuit.AddComponent(std::move(bOwner));
    size_t notGate = circuit.AddComponent(std::make_unique<NotGate>());
    size_t andGate = circuit.AddComponent(std::make_unique<AndGate>());
    size_t first = circuit.AddComponent(std::move(firstOwner));
    size_t second = circuit.AddComponent(std::move(secondOwner));

    circuit.Connect(Wire{ b, 0, notGate, 0 });
    circuit.Connect(Wire{ a, 0, andGate, 0 });
    circuit.Connect(Wire{ notGate, 0, andGate, 1 });
    circuit.Connect(Wire{ andGate, 0, first, 0 });
    circuit.Connect(Wire{ a, 0, second, 0 });

    check("Truth table uses the first switch as the leftmost bit",
        CheckTruthTable(circuit, { aPtr, bPtr }, { firstPtr, secondPtr },
            { { false, false }, { false, false }, { true, true }, { false, true } }) == std::nullopt);
    checkMismatch("Truth table reports which LED is wrong",
        CheckTruthTable(circuit, { aPtr, bPtr }, { firstPtr, secondPtr },
            { { false, false }, { false, false }, { true, true }, { false, false } }), 3, 1);
}

void checkTableRejected(const std::string& name, const std::vector<std::vector<bool>>& expected)
{
    Circuit circuit;
    auto swOwner = std::make_unique<Switch>();
    auto ledOwner = std::make_unique<LED>();
    Switch* swPtr = swOwner.get();
    LED* ledPtr = ledOwner.get();
    size_t sw = circuit.AddComponent(std::move(swOwner));
    size_t led = circuit.AddComponent(std::move(ledOwner));
    circuit.Connect(Wire{ sw, 0, led, 0 });

    bool threw = false;
    try
    {
        CheckTruthTable(circuit, { swPtr }, { ledPtr }, expected);
    }
    catch (const std::invalid_argument&)
    {
        threw = true;
    }
    check(name, threw);
}

void testTruthTableBadTables()
{
    checkTableRejected("Truth table rejects an empty table", {});
    checkTableRejected("Truth table rejects a missing row", { { false } });
    checkTableRejected("Truth table rejects a row with a missing output", { { false }, {} });
}

struct GateStep
{
    ComponentType type;
    std::vector<size_t> from;
};

// Signals are numbered: first the challenge's inputs, then each gate in order.
ChallengeResult solveChallenge(const Challenge& challenge, const std::vector<GateStep>& gates,
    const std::vector<size_t>& outputSignals)
{
    Circuit circuit;
    std::vector<Switch*> switches;
    std::vector<LED*> leds;

    for (size_t i = 0; i < challenge.inputs.size(); ++i)
    {
        auto sw = std::make_unique<Switch>();
        switches.push_back(sw.get());
        circuit.AddComponent(std::move(sw));
    }
    for (const GateStep& step : gates)
    {
        size_t gate = circuit.AddComponent(CreateComponent(step.type, step.from.size()));
        for (size_t i = 0; i < step.from.size(); ++i) circuit.Connect(Wire{ step.from.at(i), 0, gate, i });
    }
    for (size_t signal : outputSignals)
    {
        auto led = std::make_unique<LED>();
        leds.push_back(led.get());
        size_t index = circuit.AddComponent(std::move(led));
        circuit.Connect(Wire{ signal, 0, index, 0 });
    }
    return CheckChallenge(challenge, circuit, switches, leds);
}

void testChallengesAreValid()
{
    for (const Challenge& challenge : GetChallenges())
    {
        bool rightSize = challenge.expected.size() == size_t{ 1 } << challenge.inputs.size();
        for (const auto& row : challenge.expected)
        {
            if (row.size() != challenge.outputs.size()) rightSize = false;
        }
        check(challenge.name + ": table has the right size", rightSize);
        check(challenge.name + ": star limits are in order",
            challenge.three_star_gates > 0 && challenge.three_star_gates < challenge.two_star_gates);
        check(challenge.name + ": some gates are allowed", !challenge.allowed_gates.empty());
    }
}

void testChallengeSolutions()
{
    using enum ComponentType;
    struct Solution
    {
        std::vector<GateStep> gates;
        std::vector<size_t> outputs;
    };
    const std::vector<Solution> solutions
    {
        { { { NAND, { 0, 0 } } }, { 1 } },
        { { { NAND, { 0, 1 } }, { NAND, { 2, 2 } } }, { 3 } },
        { { { NAND, { 0, 0 } }, { NAND, { 1, 1 } }, { NAND, { 2, 3 } } }, { 4 } },
        { { { NAND, { 0, 1 } }, { NAND, { 0, 2 } }, { NAND, { 1, 2 } }, { NAND, { 3, 4 } } }, { 5 } },
        { { { AND, { 0, 1 } }, { XOR, { 0, 1 } } }, { 2, 3 } },
        { { { NOT, { 0 } }, { AND, { 3, 1 } }, { AND, { 0, 2 } }, { OR, { 4, 5 } } }, { 6 } },
        { { { XOR, { 0, 1, 2 } }, { AND, { 0, 1 } }, { AND, { 3, 2 } }, { XOR, { 4, 5, 2 } } }, { 6, 3 } },
        { { { XOR, { 1, 3 } }, { AND, { 1, 3 } }, { XOR, { 0, 2, 5 } }, { AND, { 0, 2 } }, { AND, { 6, 5 } },
            { XOR, { 7, 8, 5 } } }, { 9, 6, 4 } },
    };

    const std::vector<Challenge>& challenges = GetChallenges();
    check("Every challenge has a test solution", solutions.size() == challenges.size());
    for (size_t i = 0; i < solutions.size() && i < challenges.size(); ++i)
    {
        const Challenge& challenge = challenges.at(i);
        for (const GateStep& step : solutions.at(i).gates)
        {
            bool allowed = false;
            for (ComponentType type : challenge.allowed_gates) allowed = allowed || type == step.type;
            if (!allowed) check(challenge.name + ": solution uses only allowed gates", false);
        }
        const ChallengeResult result = solveChallenge(challenge, solutions.at(i).gates, solutions.at(i).outputs);
        check(challenge.name + ": 3 stars are reachable", !result.mismatch && result.stars == 3);
    }
}

void testChallengeStars()
{
    using enum ComponentType;
    const Challenge challenge{ "Copy", "", { "A" }, { "Out" }, { { 0 }, { 1 } }, { NOT }, 2, 4 };
    const GateStep unused{ NOT, { 0 } };

    check("2 gates give 3 stars", solveChallenge(challenge, { unused, unused }, { 0 }).stars == 3);
    check("3 gates give 2 stars", solveChallenge(challenge, { unused, unused, unused }, { 0 }).stars == 2);
    check("4 gates give 2 stars", solveChallenge(challenge, { unused, unused, unused, unused }, { 0 }).stars == 2);
    check("5 gates give 1 star",
        solveChallenge(challenge, { unused, unused, unused, unused, unused }, { 0 }).stars == 1);

    const ChallengeResult wrong = solveChallenge(challenge, { unused }, { 1 });
    checkMismatch("A wrong circuit reports the mismatch", wrong.mismatch, 0, 0);
    check("A wrong circuit gets no stars", wrong.stars == 0);
}

void testCountGates()
{
    Circuit circuit;
    circuit.AddComponent(std::make_unique<Switch>());
    circuit.AddComponent(std::make_unique<LED>());
    check("Switches and LEDs are not gates", CountGates(circuit) == 0);

    size_t gate = circuit.AddComponent(std::make_unique<AndGate>());
    circuit.AddComponent(std::make_unique<NotGate>());
    check("Gates are counted", CountGates(circuit) == 2);

    circuit.RemoveComponent(gate);
    check("Removed gates are not counted", CountGates(circuit) == 1);
}

void testChangeCount()
{
    Circuit circuit;
    CommandHistory history;
    history.Undo();
    history.Run(std::make_unique<RemoveComponentCommand>(circuit, 0));
    check("Failed actions are not changes", history.GetChangeCount() == 0);

    history.Run(std::make_unique<AddComponentCommand>(circuit, std::make_unique<Switch>()));
    history.Undo();
    history.Redo();
    check("Run, undo and redo each count as a change", history.GetChangeCount() == 3);
}

SavedCircuit makeSavedCircuit()
{
    SavedCircuit saved;
    saved.components = {
        { ComponentType::Switch, 0, 10.0f, 20.0f, true },
        { ComponentType::NAND, 3, 100.5f, 20.0f, false },
        { ComponentType::LED, 1, 200.0f, 20.0f, false }
    };
    saved.wires = { { 0, 0, 1, 2 }, { 1, 0, 2, 0 } };
    return saved;
}

bool failsToBuild(const SavedCircuit& saved)
{
    try { BuildCircuit(saved); }
    catch (const std::exception&) { return true; }
    return false;
}

bool failsToParse(const std::string& text)
{
    try { ParseSave(text); }
    catch (const std::exception&) { return true; }
    return false;
}

void testSaveRoundTrip()
{
    SaveData data;
    data.sandbox = makeSavedCircuit();
    data.levels = { { "Half adder", 2, makeSavedCircuit() }, { "Full adder", 1, std::nullopt } };
    const SaveData loaded = ParseSave(WriteSave(data));

    check("Save keeps the components", loaded.sandbox.components.size() == 3);
    const SavedComponent& gate = loaded.sandbox.components.at(1);
    check("Save keeps type and input count", gate.type == ComponentType::NAND && gate.inputCount == 3);
    check("Save keeps positions", gate.x == 100.5f && gate.y == 20.0f);
    check("Save keeps wires", loaded.sandbox.wires == data.sandbox.wires);
    check("Save keeps levels", loaded.levels.size() == 2 && loaded.levels.at(0).name == "Half adder"
        && loaded.levels.at(0).stars == 2 && loaded.levels.at(0).circuit.has_value());
    check("Save keeps levels without a circuit", !loaded.levels.at(1).circuit.has_value());

    const Circuit circuit = BuildCircuit(loaded.sandbox);
    check("Loaded switch is still on", circuit.GetComponent(0).GetOutput());
    check("Loaded circuit works", circuit.GetComponent(1).GetOutput());
}

void testSaveSkipsEmptySlots()
{
    Circuit circuit;
    const size_t removed = circuit.AddComponent(std::make_unique<Switch>());
    const size_t input = circuit.AddComponent(std::make_unique<Switch>());
    const size_t output = circuit.AddComponent(std::make_unique<LED>());
    circuit.Connect({ input, 0, output, 0 });
    circuit.RemoveComponent(removed);

    const std::vector<Wire> wires = GetRenumberedWires(circuit);
    check("Saved wires skip empty slots", wires.size() == 1 && wires.at(0) == Wire{ 0, 0, 1, 0 });
}

void testSaveRejectsBadData()
{
    check("The valid circuit builds", !failsToBuild(makeSavedCircuit()));

    SavedCircuit saved = makeSavedCircuit();
    saved.wires.push_back({ 0, 0, 9, 0 });
    check("Wire to a missing component is rejected", failsToBuild(saved));

    saved = makeSavedCircuit();
    saved.wires.push_back({ 1, 0, 1, 0 });
    check("Saved loop is rejected", failsToBuild(saved));

    saved = makeSavedCircuit();
    saved.components.at(1).inputCount = 1000000000;
    check("Too many inputs are rejected", failsToBuild(saved));
    saved.components.at(1).inputCount = 1;
    saved.wires.clear();
    check("Too few inputs are rejected", failsToBuild(saved));

    SaveData data;
    data.sandbox = makeSavedCircuit();
    const std::string text = WriteSave(data);
    check("Cut off file is rejected", failsToParse(text.substr(0, text.size() / 2)));
    check("Empty file is rejected", failsToParse(""));
    std::string unknown = text;
    unknown.replace(unknown.find("nand"), 4, "what");
    check("Unknown component type is rejected", failsToParse(unknown));
}

void testSaveFile()
{
    const std::filesystem::path path = std::filesystem::temp_directory_path() / "logic_workbench_test.json";
    SaveData data;
    check("Save file is written", WriteSaveFile(path, data));
    data.sandbox = makeSavedCircuit();
    check("Save file is replaced", WriteSaveFile(path, data));
    check("Save file is read back", ReadSaveFile(path).sandbox.components.size() == 3);

    check("Circuit file is written", WriteCircuitFile(path, makeSavedCircuit()));
    const SavedCircuit circuit = ReadCircuitFile(path);
    check("Circuit file is read back", circuit.components.size() == 3 && circuit.wires == makeSavedCircuit().wires);

    WriteSaveFile(path, data);
    bool failed = false;
    try { ReadCircuitFile(path); }
    catch (const std::exception&) { failed = true; }
    check("The autosave file is not a circuit file", failed);
    std::filesystem::remove(path);
}

bool contains(const std::string& text, const std::string& part)
{
    return text.find(part) != std::string::npos;
}

void testVerilogHalfAdder()
{
    Circuit circuit;
    const size_t a = circuit.AddComponent(std::make_unique<Switch>());
    const size_t b = circuit.AddComponent(std::make_unique<Switch>());
    const size_t sum = circuit.AddComponent(std::make_unique<XorGate>());
    const size_t carry = circuit.AddComponent(std::make_unique<AndGate>());
    const size_t sumLed = circuit.AddComponent(std::make_unique<LED>());
    const size_t carryLed = circuit.AddComponent(std::make_unique<LED>());
    circuit.Connect({ a, 0, sum, 0 });
    circuit.Connect({ b, 0, sum, 1 });
    circuit.Connect({ a, 0, carry, 0 });
    circuit.Connect({ b, 0, carry, 1 });
    circuit.Connect({ sum, 0, sumLed, 0 });
    circuit.Connect({ carry, 0, carryLed, 0 });

    const std::string expected =
        "module half_adder(\n"
        "\tinput in0,\n"
        "\tinput in1,\n"
        "\toutput out4,\n"
        "\toutput out5\n"
        ");\n"
        "\twire w2;\n"
        "\twire w3;\n"
        "\tassign w2 = in0 ^ in1;\n"
        "\tassign w3 = in0 & in1;\n"
        "\tassign out4 = w2;\n"
        "\tassign out5 = w3;\n"
        "endmodule\n";
    check("Verilog half adder", ConvertToVerilog(circuit, "half_adder") == expected);
}

void testVerilogGates()
{
    Circuit circuit;
    for (int i = 0; i < 3; ++i) circuit.AddComponent(std::make_unique<Switch>());
    const size_t orGate = circuit.AddComponent(std::make_unique<OrGate>(3));
    const size_t nandGate = circuit.AddComponent(std::make_unique<NandGate>());
    const size_t notGate = circuit.AddComponent(std::make_unique<NotGate>());
    for (size_t i = 0; i < 3; ++i) circuit.Connect({ i, 0, orGate, i });
    circuit.Connect({ 1, 0, nandGate, 0 });
    circuit.Connect({ 0, 0, nandGate, 1 });
    circuit.Connect({ nandGate, 0, notGate, 0 });

    const std::string code = ConvertToVerilog(circuit, "gates");
    check("Verilog OR with 3 inputs", contains(code, "assign w3 = in0 | in1 | in2;"));
    check("Verilog NAND inverts the whole expression", contains(code, "assign w4 = ~(in1 & in0);"));
    check("Verilog NOT", contains(code, "assign w5 = ~(w4);"));
}

void testVerilogUnusualWiring()
{
    Circuit circuit;
    const size_t input = circuit.AddComponent(std::make_unique<Switch>());
    const size_t removed = circuit.AddComponent(std::make_unique<AndGate>());
    const size_t gate = circuit.AddComponent(std::make_unique<AndGate>());
    const size_t wiredLed = circuit.AddComponent(std::make_unique<LED>());
    circuit.AddComponent(std::make_unique<LED>());
    circuit.Connect({ input, 0, gate, 1 });
    circuit.Connect({ input, 0, wiredLed, 0 });
    circuit.RemoveComponent(removed);

    const std::string code = ConvertToVerilog(circuit, "unusual");
    check("Verilog unconnected input is 0", contains(code, "assign w2 = 1'b0 & in0;"));
    check("Verilog LED wired to a switch", contains(code, "assign out3 = in0;"));
    check("Verilog unconnected LED after an empty slot", contains(code, "assign out4 = 1'b0;"));
    check("Verilog skips empty slots", !contains(code, "w1"));
}

void testVerilogEmptyCircuit()
{
    check("Verilog empty circuit", ConvertToVerilog(Circuit{}, "empty") == "module empty(\n);\nendmodule\n");
}

int main()
{
    testAndGate();
    testOrGate();
    testXorGate();
    testNandGate();
    testNotGate();
    testSwitch();
    testLED();
    testHandWiredAnd();
    testCircuitComponents();
    testCircuitConnect();
    testCircuitEvalOrder();
    testCircuitXorFromNands();
    testCircuitRejectsLoops();
    testCircuitDisconnect();
    testCircuitRemoveAndRestore();
    testCircuitBadRemoves();
    testCircuitChangeInputs();
    testCommandHistory();
    testCommandRemoveInput();
    testCommandGroup();
    testTruthTableXor();
    testTruthTableOrder();
    testTruthTableBadTables();
    testChallengesAreValid();
    testChallengeSolutions();
    testChallengeStars();
    testCountGates();
    testChangeCount();
    testSaveRoundTrip();
    testSaveSkipsEmptySlots();
    testSaveRejectsBadData();
    testSaveFile();
    testVerilogHalfAdder();
    testVerilogGates();
    testVerilogUnusualWiring();
    testVerilogEmptyCircuit();

    std::cout << failedCount << " failed\n";

    return failedCount == 0 ? 0 : 1;
}
