#pragma once
#include "Circuit.h"
#include "Command.h"
#include <memory>
#include <optional>

// These keep a reference to the circuit, so the circuit must outlive them.

class AddComponentCommand : public Command
{
private:
	Circuit& m_circuit;
	std::unique_ptr<Component> m_component;
	RemovedComponent m_removed;
	size_t m_index = 0;
public:
	AddComponentCommand(Circuit& circuit, std::unique_ptr<Component> component);
	bool Execute() override;
	void Undo() override;
};

class RemoveComponentCommand : public Command
{
private:
	Circuit& m_circuit;
	size_t m_index;
	RemovedComponent m_removed;
public:
	RemoveComponentCommand(Circuit& circuit, size_t index);
	bool Execute() override;
	void Undo() override;
};

class ConnectCommand : public Command
{
private:
	Circuit& m_circuit;
	Wire m_wire;
public:
	ConnectCommand(Circuit& circuit, const Wire& wire);
	bool Execute() override;
	void Undo() override;
};

class DisconnectCommand : public Command
{
private:
	Circuit& m_circuit;
	Wire m_wire;
public:
	DisconnectCommand(Circuit& circuit, const Wire& wire);
	bool Execute() override;
	void Undo() override;
};

class AddInputCommand : public Command
{
private:
	Circuit& m_circuit;
	size_t m_index;
public:
	AddInputCommand(Circuit& circuit, size_t index);
	bool Execute() override;
	void Undo() override;
};

class RemoveInputCommand : public Command
{
private:
	Circuit& m_circuit;
	size_t m_index;
	size_t m_pin;
	std::optional<Wire> m_removedWire;
public:
	RemoveInputCommand(Circuit& circuit, size_t index, size_t pin);
	bool Execute() override;
	void Undo() override;
};
