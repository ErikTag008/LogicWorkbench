#pragma once
#include <vector>
#include <string>

class Component
{
protected:
	std::vector<bool> m_inputs;
	std::vector<bool> m_outputs;
public:
	Component(size_t input_count, size_t output_count);
	void SetInput(size_t input_index, bool value);
	bool GetOutput(size_t output_index = 0) const;
	size_t GetInputCount() const;
	size_t GetOutputCount() const;
	virtual void Eval() = 0;
	virtual ~Component() = default;
	virtual std::string GetName() const = 0;

	// Most components have a fixed number of inputs, so by default these do nothing and return false.
	// For a component in a circuit, use the Circuit functions instead: they also update the wires.
	virtual bool AddInput() { return false; }
	virtual bool RemoveInput(size_t) { return false; }
};