#include "Switch.h"

void Switch::Eval()
{
	m_outputs.at(0) = m_state;
}

void Switch::Set(bool state)
{
	m_state = state;
}

void Switch::Toggle()
{
	m_state = !m_state;
}