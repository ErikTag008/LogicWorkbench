#pragma once
#include "core/Circuit.h"
#include <imgui.h>
#include <optional>
#include <vector>





// The circuit editor: a palette on the left and a canvas on the right.
// Owns the circuit, plus everything only the UI cares about (positions, selection...).
class Editor
{
private:
	enum class ComponentType
	{
		Switch, LED, AND, NOT, OR, XOR, NAND
	};
	struct Node
	{
		ComponentType type;
		ImVec2 position;
	};
	Circuit m_circuit;
	std::vector<Node> m_nodes;
	std::optional<size_t> m_draggedNode;  // empty when nothing is being dragged
	ImVec2 m_grabOffset;                  // from the dragged box's corner to the mouse
	void AddComponent(ComponentType type);
	std::optional<size_t> FindNodeAt(ImVec2 canvasPosition) const;
	void HandleDragging(ImVec2 origin, ImVec2 size);
	void DrawPalette();
	void DrawCanvas();
public:
	void Draw();  // call once per frame, between ImGui::NewFrame and ImGui::Render
};
