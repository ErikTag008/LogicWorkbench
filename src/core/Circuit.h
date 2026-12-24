#pragma once
#include <memory>
#include <vector>
#include "Component.h"
#include "Wire.h"

class Circuit
{
private:
	std::vector<std::unique_ptr<Component>> m_components;
	std::vector<Wire> m_wires;
	bool FindEvalOrder(std::vector<size_t>& order) const;
public:
	size_t AddComponent(std::unique_ptr<Component> component);
	bool Connect(const Wire& wire);
	void Eval();
	Component& GetComponent(size_t index);
	size_t GetComponentCount() const;
};
