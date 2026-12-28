#pragma once
#include "Circuit.h"
#include "Component.h"
#include "Switch.h"
#include "LED.h"
#include <vector>

bool CheckTruthTable(Circuit& circuit, const std::vector<Switch*>& inputs, const std::vector<LED*>& outputs,
	const std::vector<std::vector<bool>>& expected);