#pragma once
#include "Component.h"

class AndGate : public Component
{
public: 
	explicit AndGate(size_t input_count = 2) : Component(input_count, 1) {}
	void Eval() override;
	std::string GetName() const override { return "And"; }

};

class NotGate : public Component
{
public:
	explicit NotGate() : Component(1, 1) {}
	void Eval() override;
	std::string GetName() const override { return "Not"; }

};

class OrGate : public Component
{
public:
	explicit OrGate(size_t input_count = 2) : Component(input_count, 1) {}
	void Eval() override;
	std::string GetName() const override { return "Or"; }

};

class XorGate : public Component
{
public:
	explicit XorGate(size_t input_count = 2) : Component(input_count, 1) {}
	void Eval() override;
	std::string GetName() const override { return "Xor"; }

};

class NandGate : public Component
{
public:
	explicit NandGate(size_t input_count = 2) : Component(input_count, 1) {}
	void Eval() override;
	std::string GetName() const override { return "Nand"; }

};