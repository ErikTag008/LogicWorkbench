#pragma once
#include "Component.h"
#include <memory>

enum class ComponentType
{
	Switch, LED, AND, NOT, OR, XOR, NAND
};

std::unique_ptr<Component> CreateComponent(ComponentType type, size_t gate_input_count = 2);
