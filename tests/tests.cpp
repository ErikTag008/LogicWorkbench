// A small program that checks the code in src/core.
// Run it after a change: it prints PASS or FAIL for each check.

#include <iostream>
#include <string>
#include "core/Gates.h"
int failedCount = 0;

void check(const std::string& name, bool passed) {
    if (passed) {
        std::cout << "PASS  " << name << '\n';
    } else {
        std::cout << "FAIL  " << name << '\n';
        failedCount++;
    }
}

int main() {
    // Placeholder. Replace it with real checks once the first gate exists,
    // for example that an AND gate with inputs 1 and 0 outputs 0.
    AndGate gate;
    gate.SetInput(0, true);
    gate.SetInput(1, false);
    gate.Eval();

    check("AND 1 0 gives 0", gate.GetOutput(0) == false);


    std::cout << failedCount << " failed\n";

    // Returning anything except 0 tells Visual Studio and GitHub that the tests failed.
    return failedCount == 0 ? 0 : 1;
}
