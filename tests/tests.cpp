#include <iostream>
#include <string>
#include <vector>
#include "core/Gates.h"
#include "core/LED.h"
#include "core/Switch.h"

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

// Two switches -> AND -> LED, wired by hand.
// Each SetInput(..., GetOutput(...)) line is a wire.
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

    std::cout << failedCount << " failed\n";

    // Returning anything except 0 tells Visual Studio and GitHub that the tests failed.
    return failedCount == 0 ? 0 : 1;
}
