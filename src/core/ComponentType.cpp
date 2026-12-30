#include "ComponentType.h"
#include "Gates.h"
#include "LED.h"
#include "Switch.h"
#include <stdexcept>

std::unique_ptr<Component> CreateComponent(ComponentType type, size_t gate_input_count)
{
	switch (type)
	{
	case ComponentType::Switch: return std::make_unique<Switch>();
	case ComponentType::LED:	return std::make_unique<LED>();
	case ComponentType::NOT:	return std::make_unique<NotGate>();
	case ComponentType::AND:	return std::make_unique<AndGate>(gate_input_count);
	case ComponentType::NAND:	return std::make_unique<NandGate>(gate_input_count);
	case ComponentType::OR:		return std::make_unique<OrGate>(gate_input_count);
	case ComponentType::XOR:	return std::make_unique<XorGate>(gate_input_count);
	}
	throw std::invalid_argument("CreateComponent: Unknown component type");
}
