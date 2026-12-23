#include "Component.h"

Component::Component(size_t input_count, size_t output_count) : m_inputs(input_count, false), m_outputs(output_count, false) {}

void Component::SetInput(size_t input_index, bool value)
{
	m_inputs.at(input_index) = value;
}

bool Component::GetOutput(size_t output_index ) const
{
	return m_outputs.at(output_index);
}

