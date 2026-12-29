#pragma once
#include "Circuit.h"
#include "Component.h"
#include "Switch.h"
#include "LED.h"
#include <vector>
#include <optional>

struct Mismatch
{
	size_t row = 0;
	size_t output = 0;  // which LED was wrong
};

std::optional<Mismatch> CheckTruthTable(Circuit& circuit, const std::vector<Switch*>& inputs, const std::vector<LED*>& outputs,
	const std::vector<std::vector<bool>>& expected);