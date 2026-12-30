#include "Gates.h"
#include <cstddef>

bool MultiInputGate::AddInput()
{
	if (m_inputs.size() >= MaxInputs) return false;
	m_inputs.push_back(false);
	return true;
}

bool MultiInputGate::RemoveInput(size_t input_index)
{
	if (m_inputs.size() <= MinInputs || input_index >= m_inputs.size()) return false;
	m_inputs.erase(m_inputs.begin() + static_cast<std::ptrdiff_t>(input_index));
	return true;
}

void AndGate::Eval() 
{
	bool output = m_inputs.at(0);
	for (size_t i = 1; i < m_inputs.size(); ++i)
	{
		output = output && m_inputs.at(i);
	}

	m_outputs.at(0) = output;
}

void NotGate::Eval()
{
	m_outputs.at(0) = !m_inputs.at(0);
}

void OrGate::Eval()
{
	bool output = m_inputs.at(0);
	for (size_t i = 1; i < m_inputs.size(); ++i)
	{
		output = output || m_inputs.at(i);
	}

	m_outputs.at(0) = output;
}

void XorGate::Eval()
{
	bool output = m_inputs.at(0);
	for (size_t i = 1; i < m_inputs.size(); ++i)
	{
		output = output ^ m_inputs.at(i);
	}

	m_outputs.at(0) = output;
}

void NandGate::Eval()
{
	bool output = m_inputs.at(0);
	for (size_t i = 1; i < m_inputs.size(); ++i)
	{
		output = output && m_inputs.at(i);
	}

	m_outputs.at(0) = !output;
}





