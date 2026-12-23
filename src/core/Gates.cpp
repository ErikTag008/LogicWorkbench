#include "Gates.h"

void AndGate::Eval() 
{
	bool output = m_inputs.at(0);
	for (size_t i = 1; i < m_inputs.size(); ++i)
	{
		output = output && m_inputs.at(i);
	}

	m_outputs.at(0) = output;
}



