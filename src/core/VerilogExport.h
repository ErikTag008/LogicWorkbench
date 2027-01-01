#pragma once
#include <string>
#include "Circuit.h"

std::string ConvertToVerilog(const Circuit& circuit, const std::string& moduleName);