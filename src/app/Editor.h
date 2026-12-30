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
	// One connection point on a component. Wires go from an output pin to an input pin.
	struct Pin
	{
		size_t node = 0;
		size_t index = 0;
		bool isOutput = false;
	};
	Circuit m_circuit;
	std::vector<Node> m_nodes;
	std::optional<size_t> m_draggedNode;  // empty when nothing is being dragged
	ImVec2 m_grabOffset;                  // from the dragged box's corner to the mouse
	std::optional<Pin> m_wireStart;       // empty when no wire is being drawn
	// At most one of these is set. Selected things are highlighted, and the Delete key removes them.
	std::optional<size_t> m_selectedNode;
	std::optional<Wire> m_selectedWire;
	ImVec2 m_canvasSize;
	// What was right-clicked. At most one is set, and only while the menu is open.
	std::optional<Pin> m_menuPin;
	std::optional<size_t> m_menuNode;
	std::optional<Wire> m_menuWire;
	int m_gateInputCount = 2;             // for new And/Or/Xor/Nand gates; an int because ImGui's slider needs one

	void AddComponent(ComponentType type);

	// Positions here are canvas positions: (0, 0) is the canvas's top-left corner.
	ImVec2 GetNodeSize(size_t node) const;
	ImVec2 GetPinPosition(const Pin& pin) const;
	bool IsOnNode(size_t node, ImVec2 position) const;
	bool IsOnToggle(size_t node, ImVec2 position) const;
	std::optional<size_t> FindNodeAt(ImVec2 position) const;
	std::optional<Pin> FindPinAt(ImVec2 position) const;
	std::optional<Wire> FindWireAt(ImVec2 position) const;
	std::vector<Wire> FindWiresOn(const Pin& pin) const;
	std::optional<size_t> FindFreeInput(size_t node) const;  // the last input without a wire

	void HandleMouse(ImVec2 mouse);
	void StartMouseAction(ImVec2 mouse);
	void DragNode(ImVec2 mouse);
	void KeepInsideCanvas(size_t node);
	void ConnectPins(const Pin& a, const Pin& b);

	void SelectNode(size_t node);
	void SelectWire(const Wire& wire);
	void ClearSelection();
	void DeleteNode(size_t node);
	void DeleteWire(const Wire& wire);
	void HandleDeleteKey();

	size_t CountWiredInputs(size_t node) const;
	void SetInputCount(size_t node, size_t count);  // never removes an input that has a wire
	void ShowInputCountSelector(size_t node);

	void HandleMenu(ImVec2 mouse);
	void ShowPinMenu(const Pin& pin);
	void ShowNodeMenu(size_t node);

	void DrawWires(ImDrawList* drawList, ImVec2 origin) const;
	void DrawWireBeingMade(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const;
	void DrawNode(ImDrawList* drawList, ImVec2 origin, size_t node) const;
	void DrawPins(ImDrawList* drawList, ImVec2 origin, size_t node) const;
	void DrawPalette();
	void DrawCanvas();
public:
	void Draw();  // call once per frame, between ImGui::NewFrame and ImGui::Render
};
