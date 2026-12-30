#pragma once
#include "core/ComponentType.h"
#include <imgui.h>
#include <string>

struct Node
{
	ComponentType type;
	ImVec2 position;
	std::string label;
	bool isFixed = false;
};
