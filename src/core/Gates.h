#pragma once
#include "Component.h"

// A gate whose input count can change after it is created.
class MultiInputGate : public Component
{
public:
	static constexpr size_t MinInputs = 2;
	static constexpr size_t MaxInputs = 8;

	explicit MultiInputGate(size_t input_count) : Component(input_count, 1) {}
	bool AddInput() override;
	bool RemoveInput(size_t input_index) override;
};

class AndGate : public MultiInputGate
{
public: 
	explicit AndGate(size_t input_count = 2) : MultiInputGate(input_count) {}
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

class OrGate : public MultiInputGate
{
public:
	explicit OrGate(size_t input_count = 2) : MultiInputGate(input_count) {}
	void Eval() override;
	std::string GetName() const override { return "Or"; }

};

class XorGate : public MultiInputGate
{
public:
	explicit XorGate(size_t input_count = 2) : MultiInputGate(input_count) {}
	void Eval() override;
	std::string GetName() const override { return "Xor"; }

};

class NandGate : public MultiInputGate
{
public:
	explicit NandGate(size_t input_count = 2) : MultiInputGate(input_count) {}
	void Eval() override;
	std::string GetName() const override { return "Nand"; }

};