#pragma once
#include "Component.h"

class AndGate : public Component
{
public: 
	explicit AndGate(size_t input_count = 2) : Component(input_count, 1) {}
	void Eval() override;
};