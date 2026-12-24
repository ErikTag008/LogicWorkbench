#include "Circuit.h"
#include <stdexcept>
bool Circuit::FindEvalOrder(std::vector<size_t>& order) const
{
	return false;
}

size_t Circuit::AddComponent(std::unique_ptr<Component> component)
{
	if (component == nullptr) throw std::invalid_argument("AddComponent: Component was null");
	m_components.push_back(std::move(component));
	return m_components.size() - 1;
}

bool Circuit::Connect(const Wire& wire)
{
	size_t component_count = GetComponentCount();
	if (wire.from_component_index >= component_count || wire.to_component_index >= component_count)
		return false;
	if (wire.from_component_pin_index >= m_components.at(wire.from_component_index)->GetOutputCount() ||
		wire.to_component_pin_index >= m_components.at(wire.to_component_index)->GetInputCount())
		return false;
	for (const auto& w : m_wires)
	{
		if (w.to_component_index == wire.to_component_index && w.to_component_pin_index == wire.to_component_pin_index)
			return false;
	}
	m_wires.push_back(wire);
	return true;

}

void Circuit::Eval()
{
	//if(FindEvalOrder())
}

Component& Circuit::GetComponent(size_t index)
{
	return *m_components.at(index);
}

size_t Circuit::GetComponentCount() const
{
	return m_components.size();
}
