#pragma once
#include "Component.h"

class LED : public Component
{
public:
	LED() : Component(1, 0) {}
	void Eval() override;
	std::string GetName() const override { return "LED"; }
	bool IsLit() const;
};