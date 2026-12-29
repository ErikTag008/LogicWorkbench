#pragma once
#include "core/Circuit.h"

// The circuit editor: a palette on the left and a canvas on the right.
// Owns the circuit, plus everything only the UI cares about (positions, selection...).
class Editor
{
private:
	Circuit m_circuit;

	void DrawPalette();
	void DrawCanvas();
public:
	void Draw();  // call once per frame, between ImGui::NewFrame and ImGui::Render
};
