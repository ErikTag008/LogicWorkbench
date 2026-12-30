#include "CircuitCommands.h"
#include <utility>

AddComponentCommand::AddComponentCommand(Circuit& circuit, std::unique_ptr<Component> component)
	: m_circuit(circuit), m_component(std::move(component)) {}

bool AddComponentCommand::Execute()
{
	if (m_component != nullptr) m_index = m_circuit.AddComponent(std::move(m_component));
	else m_circuit.RestoreComponent(std::move(m_removed));
	return true;
}

void AddComponentCommand::Undo()
{
	m_removed = m_circuit.RemoveComponent(m_index);
}

RemoveComponentCommand::RemoveComponentCommand(Circuit& circuit, size_t index)
	: m_circuit(circuit), m_index(index) {}

bool RemoveComponentCommand::Execute()
{
	if (!m_circuit.HasComponent(m_index)) return false;
	m_removed = m_circuit.RemoveComponent(m_index);
	return true;
}

void RemoveComponentCommand::Undo()
{
	m_circuit.RestoreComponent(std::move(m_removed));
}

ConnectCommand::ConnectCommand(Circuit& circuit, const Wire& wire) : m_circuit(circuit), m_wire(wire) {}

bool ConnectCommand::Execute()
{
	return m_circuit.Connect(m_wire);
}

void ConnectCommand::Undo()
{
	m_circuit.Disconnect(m_wire);
}

DisconnectCommand::DisconnectCommand(Circuit& circuit, const Wire& wire) : m_circuit(circuit), m_wire(wire) {}

bool DisconnectCommand::Execute()
{
	return m_circuit.Disconnect(m_wire);
}

void DisconnectCommand::Undo()
{
	m_circuit.Connect(m_wire);
}

AddInputCommand::AddInputCommand(Circuit& circuit, size_t index) : m_circuit(circuit), m_index(index) {}

bool AddInputCommand::Execute()
{
	return m_circuit.AddInput(m_index);
}

void AddInputCommand::Undo()
{
	m_circuit.RemoveInput(m_index, m_circuit.GetComponent(m_index).GetInputCount() - 1);
}

RemoveInputCommand::RemoveInputCommand(Circuit& circuit, size_t index, size_t pin)
	: m_circuit(circuit), m_index(index), m_pin(pin) {}

bool RemoveInputCommand::Execute()
{
	m_removedWire.reset();
	for (const Wire& wire : m_circuit.GetWires())
	{
		if (wire.to_component_index == m_index && wire.to_component_pin_index == m_pin) m_removedWire = wire;
	}
	return m_circuit.RemoveInput(m_index, m_pin);
}

void RemoveInputCommand::Undo()
{
	m_circuit.InsertInput(m_index, m_pin);
	if (m_removedWire) m_circuit.Connect(*m_removedWire);
}
