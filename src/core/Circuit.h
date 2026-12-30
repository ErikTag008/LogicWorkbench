#pragma once
#include <memory>
#include <vector>
#include "Component.h"
#include "Wire.h"

// Everything needed to put a removed component back (for undo).
struct RemovedComponent
{
	size_t index = 0;
	std::unique_ptr<Component> component;
	std::vector<Wire> wires;
};

class Circuit
{
private:
	std::vector<std::unique_ptr<Component>> m_components;
	std::vector<Wire> m_wires;
	bool FindEvalOrder(std::vector<size_t>& order) const;
public:
	size_t AddComponent(std::unique_ptr<Component> component);
	RemovedComponent RemoveComponent(size_t index);
	void RestoreComponent(RemovedComponent removed);
	bool Connect(const Wire& wire);
	bool Disconnect(const Wire& wire);
	// Both return false if the component can't have more or fewer inputs.
	bool AddInput(size_t index);
	bool RemoveInput(size_t index, size_t pin_index);  // also removes the wire on that input
	void Eval();
	Component& GetComponent(size_t index);
	const Component& GetComponent(size_t index) const;
	bool HasComponent(size_t index) const;
	size_t GetComponentCount() const;  
	size_t GetSlotCount() const;       
	const std::vector<Wire>& GetWires() const;
};
