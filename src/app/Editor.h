#pragma once
#include "MoveCommand.h"
#include "Node.h"
#include "SaveData.h"
#include "core/Challenge.h"
#include "core/Circuit.h"
#include "core/Command.h"
#include <imgui.h>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class Editor
{
private:
	struct Pin
	{
		size_t node = 0;
		size_t index = 0;
		bool isOutput = false;
	};
	Circuit m_circuit;
	std::vector<Node> m_nodes;
	CommandHistory m_history;
	std::vector<ComponentType> m_palette;
	std::vector<Switch*> m_challengeInputs;
	std::vector<LED*> m_challengeOutputs;

	ImVec2 m_mouseStart;
	std::vector<NodePosition> m_dragStart;
	std::optional<size_t> m_pressedNode;
	bool m_isBoxSelecting = false;
	std::set<size_t> m_selectionBeforeBox;
	std::optional<Pin> m_wireStart;
	std::set<size_t> m_selectedNodes;
	std::optional<Wire> m_selectedWire;
	ImVec2 m_canvasSize;
	std::optional<Pin> m_menuPin;
	std::optional<size_t> m_menuNode;
	std::optional<Wire> m_menuWire;
	int m_gateInputCount = 2;
	std::optional<ComponentType> m_paletteDrag;

	void AddComponent(ComponentType type, ImVec2 position);
	void SpawnComponent(ComponentType type);
	void DropComponent(ComponentType type, ImVec2 mouse);
	void AddFixedNode(std::unique_ptr<Component> component, const Node& node);

	ImVec2 GetNodeSize(size_t node) const;
	ImVec2 GetPinPosition(const Pin& pin) const;
	bool IsOnNode(size_t node, ImVec2 position) const;
	bool IsOnToggle(size_t node, ImVec2 position) const;
	std::optional<size_t> FindNodeAt(ImVec2 position) const;
	std::optional<Pin> FindPinAt(ImVec2 position) const;
	std::optional<Wire> FindWireAt(ImVec2 position) const;
	std::vector<Wire> FindWiresOn(const Pin& pin) const;

	void HandleMouse(ImVec2 mouse);
	void StartMouseAction(ImVec2 mouse);
	void FinishMouseAction(ImVec2 mouse);
	void PressNode(size_t node, ImVec2 mouse, bool isAdding);
	void PressEmptyCanvas(ImVec2 mouse, bool isAdding);
	void StartDragging(ImVec2 mouse);
	void DragNodes(ImVec2 mouse);
	void FinishDragging();
	void UpdateBoxSelection(ImVec2 mouse);
	void KeepInsideCanvas(size_t node);
	void ConnectPins(const Pin& a, const Pin& b);

	void SelectNode(size_t node);
	void SelectWire(const Wire& wire);
	void ClearSelection();
	void DeleteSelection();
	void DeleteWires(const std::vector<Wire>& wires);
	void Undo();
	void Redo();
	void HandleKeys();

	size_t CountWiredInputs(size_t node) const;
	void SetInputCount(size_t node, size_t count);
	void ShowInputCountSelector(size_t node);

	void HandleMenu(ImVec2 mouse);
	void ShowPinMenu(const Pin& pin);
	void ShowNodeMenu(size_t node);

	void DrawWires(ImDrawList* drawList, ImVec2 origin) const;
	void DrawWireBeingMade(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const;
	void DrawNode(ImDrawList* drawList, ImVec2 origin, size_t node) const;
	void DrawPins(ImDrawList* drawList, ImVec2 origin, size_t node) const;
	void DrawSelectionBox(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const;
	std::vector<bool> GetInputValues(size_t node) const;
	bool ShowPaletteItem(ComponentType type);
	size_t GetNewInputCount(ComponentType type) const;
	void HandlePaletteDrag(ImVec2 mouse);
	void DrawPalette();
	void DrawCanvas();
public:
	Editor();
	explicit Editor(const Challenge& challenge);

	// The commands in the history refer to this editor's circuit and nodes.
	Editor(const Editor&) = delete;
	Editor& operator=(const Editor&) = delete;

	void Draw();
	SavedCircuit Save() const;
	std::string ExportVerilog(const std::string& moduleName) const;
	void Load(const SavedCircuit& saved);
	ChallengeResult Check(const Challenge& challenge);
	bool IsEmpty() const;
	size_t GetGateCount() const;
	size_t GetChangeCount() const;
};
