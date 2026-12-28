#include "Circuit.h"
#include <queue>
#include <stdexcept>


bool Circuit::FindEvalOrder(std::vector<size_t>& order) const
{
	order.clear();

	std::vector<size_t> waiting(m_components.size(), 0);
	for (const auto& wire : m_wires)
	{
		++waiting.at(wire.to_component_index);
	}

	std::queue<size_t> ready;
	for (size_t i = 0; i < waiting.size(); ++i)
	{
		if (waiting.at(i) == 0) ready.push(i);
	}

	while (!ready.empty())
	{
		size_t current = ready.front();
		ready.pop();
		order.push_back(current);

		for (const auto& wire : m_wires)
		{
			if (wire.from_component_index != current) continue;

			size_t target = wire.to_component_index;
			--waiting.at(target);
			if (waiting.at(target) == 0) ready.push(target);
		}
	}

	return order.size() == m_components.size();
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
	if(std::vector<size_t> order; !FindEvalOrder(order))
	{
		m_wires.pop_back();
		return false;
	}
	return true;

}

void Circuit::Eval()
{

	if (std::vector<size_t> order; FindEvalOrder(order))
	{
		for (size_t index : order)
		{
			m_components.at(index)->Eval();
			for (const auto& wire : m_wires)
			{
				if (wire.from_component_index != index) continue;
				auto output = m_components.at(wire.from_component_index)->GetOutput(wire.from_component_pin_index);
				m_components.at(wire.to_component_index)->SetInput(wire.to_component_pin_index, output);
			}
			
		}
	}
	else
	{
		throw std::logic_error("Eval: circuit has a loop");
	}
}

Component& Circuit::GetComponent(size_t index)
{
	return *m_components.at(index);
}

size_t Circuit::GetComponentCount() const
{
	return m_components.size();
}
