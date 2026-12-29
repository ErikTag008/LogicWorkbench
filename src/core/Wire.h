#pragma once
#include <cstddef>
struct Wire
{
	size_t from_component_index = 0;
	size_t from_component_pin_index = 0;
	size_t to_component_index = 0;
	size_t to_component_pin_index = 0;

	// Two wires are equal when all four numbers match.
	bool operator==(const Wire&) const = default;
};