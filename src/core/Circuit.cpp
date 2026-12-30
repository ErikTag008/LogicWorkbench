#include "Circuit.h"
#include <algorithm>
#include <queue>
#include <stdexcept>
#include <utility>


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
		if (HasComponent(i) && waiting.at(i) == 0) ready.push(i);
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

	return order.size() == GetComponentCount();
}

size_t Circuit::AddComponent(std::unique_ptr<Component> component)
{
	if (component == nullptr) throw std::invalid_argument("AddComponent: Component was null");
	m_components.push_back(std::move(component));
	return m_components.size() - 1;
}

RemovedComponent Circuit::RemoveComponent(size_t index)
{
	if (!HasComponent(index)) throw std::invalid_argument("RemoveComponent: No component at this index");

	RemovedComponent removed;
	removed.index = index;
	for (const auto& wire : m_wires)
	{
		if (wire.from_component_index == index || wire.to_component_index == index)
			removed.wires.push_back(wire);
	}
	for (const auto& wire : removed.wires)
	{
		Disconnect(wire);
	}

	removed.component = std::move(m_components.at(index));
	return removed;
}

void Circuit::RestoreComponent(RemovedComponent removed)
{
	if (removed.component == nullptr) throw std::invalid_argument("RestoreComponent: Component was null");
	if (removed.index >= m_components.size() || HasComponent(removed.index))
		throw std::invalid_argument("RestoreComponent: Slot is not empty");

	m_components.at(removed.index) = std::move(removed.component);
	for (const auto& wire : removed.wires)
	{
		if (!Connect(wire)) throw std::logic_error("RestoreComponent: A wire no longer fits");
	}
}

bool Circuit::Connect(const Wire& wire)
{
	if (!HasComponent(wire.from_component_index) || !HasComponent(wire.to_component_index))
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

bool Circuit::Disconnect(const Wire& wire)
{
	auto found = std::find(m_wires.begin(), m_wires.end(), wire);
	if (found == m_wires.end()) return false;

	m_components.at(wire.to_component_index)->SetInput(wire.to_component_pin_index, false);
	m_wires.erase(found);
	return true;
}

bool Circuit::AddInput(size_t index)
{
	return HasComponent(index) && m_components.at(index)->AddInput();
}

bool Circuit::InsertInput(size_t index, size_t pin_index)
{
	if (!HasComponent(index)) return false;
	Component& component = *m_components.at(index);
	if (pin_index > component.GetInputCount() || !component.AddInput()) return false;

	for (auto& wire : m_wires)
	{
		if (wire.to_component_index == index && wire.to_component_pin_index >= pin_index)
			++wire.to_component_pin_index;
	}
	// The old values are on the wrong inputs now. Eval sets the wired ones again.
	for (size_t i = 0; i < component.GetInputCount(); ++i) component.SetInput(i, false);
	return true;
}

bool Circuit::RemoveInput(size_t index, size_t pin_index)
{
	if (!HasComponent(index) || !m_components.at(index)->RemoveInput(pin_index)) return false;

	std::erase_if(m_wires, [&](const Wire& wire)
	{
		return wire.to_component_index == index && wire.to_component_pin_index == pin_index;
	});
	for (auto& wire : m_wires)
	{
		if (wire.to_component_index == index && wire.to_component_pin_index > pin_index)
			--wire.to_component_pin_index;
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
	if (!HasComponent(index)) throw std::invalid_argument("GetComponent: No component at this index");
	return *m_components.at(index);
}

const Component& Circuit::GetComponent(size_t index) const
{
	if (!HasComponent(index)) throw std::invalid_argument("GetComponent: No component at this index");
	return *m_components.at(index);
}

bool Circuit::HasComponent(size_t index) const
{
	return index < m_components.size() && m_components.at(index) != nullptr;
}

size_t Circuit::GetComponentCount() const
{
	size_t count = 0;
	for (const auto& component : m_components)
	{
		if (component != nullptr) ++count;
	}
	return count;
}

size_t Circuit::GetSlotCount() const
{
	return m_components.size();
}

const std::vector<Wire>& Circuit::GetWires() const
{
	return m_wires;
}
