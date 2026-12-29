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
	// A removed component leaves an empty (null) slot, so the other indices never change.
	std::vector<std::unique_ptr<Component>> m_components;
	std::vector<Wire> m_wires;
	bool FindEvalOrder(std::vector<size_t>& order) const;
public:
	size_t AddComponent(std::unique_ptr<Component> component);
	RemovedComponent RemoveComponent(size_t index);
	void RestoreComponent(RemovedComponent removed);
	bool Connect(const Wire& wire);
	bool Disconnect(const Wire& wire);
	void Eval();
	Component& GetComponent(size_t index);
	bool HasComponent(size_t index) const;
	size_t GetComponentCount() const;  // components that exist
	size_t GetSlotCount() const;       // including empty slots, use this to loop over indices
	const std::vector<Wire>& GetWires() const;
};
