#pragma once
#include "Component.h"

class Switch : public Component
{
private:
	bool m_state = false;
public:
	Switch() : Component(0, 1) {}
	void Eval() override;
	std::string GetName() const override { return "Switch"; }
	void Set(bool state);
	void Toggle();
};