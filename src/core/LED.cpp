#include "LED.h"

void LED::Eval()
{
	//Nothing to Compute for LED
}


bool LED::IsLit() const
{
	return m_inputs.at(0);
}

