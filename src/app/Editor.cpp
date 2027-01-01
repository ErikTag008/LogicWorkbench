#include "Editor.h"
#include "Drawing.h"
#include "Theme.h"
#include <algorithm>
#include <memory>
#include "core/Switch.h"
#include "core/LED.h"
#include "core/CircuitCommands.h"
#include "core/VerilogExport.h"
#include "core/Component.h"
#include "core/Gates.h"
#include <cassert>
#include <cfloat>
#include <cmath>
#include <stdexcept>
#include <string>
#include <utility>

namespace
{
	constexpr float PaletteWidth = 200.0f;
	constexpr float PaletteItemHeight = 38.0f;

	constexpr float NodeWidth = 90.0f;
	constexpr float NodeMinHeight = 50.0f;
	constexpr float SelectionThickness = 2.0f;

	constexpr float PinSpacing = 20.0f;
	constexpr float PinRadius = 4.5f;
	constexpr float PinClickRadius = 9.0f;

	constexpr float WireThickness = 3.0f;
	constexpr float SelectedWireThickness = 6.0f;
	constexpr float WireClickDistance = 7.0f;

	constexpr float ToggleWidth = 44.0f;
	constexpr float ToggleHeight = 24.0f;
	constexpr float LedRadius = 15.0f;

	constexpr float NewNodeX = 160.0f;
	constexpr float NewNodeY = 20.0f;
	constexpr float FixedInputX = 30.0f;
	constexpr float FixedOutputX = 640.0f;
	constexpr float FixedNodeTop = 60.0f;
	constexpr float FixedNodeSpacing = 90.0f;
	constexpr float LabelHeight = 20.0f;

	ImVec2 GetSizeForPins(size_t pinCount)
	{
		return ImVec2(NodeWidth, std::max(NodeMinHeight, PinSpacing * static_cast<float>(pinCount + 1)));
	}

	void DrawPart(ImDrawList* drawList, ComponentType type, ImVec2 topLeft, ImVec2 size,
		const std::vector<bool>& inputs, bool output)
	{
		const ImVec2 center = Add(topLeft, ImVec2(size.x * 0.5f, size.y * 0.5f));
		if (type == ComponentType::Switch)
		{
			drawList->AddLine(center, ImVec2(topLeft.x + size.x, center.y), output ? Theme::On : Theme::Off, WireThickness);
			DrawToggle(drawList, center, ImVec2(ToggleWidth, ToggleHeight), output);
		}
		else if (type == ComponentType::LED)
		{
			const bool isOn = inputs.at(0);
			drawList->AddLine(ImVec2(topLeft.x, center.y), center, isOn ? Theme::On : Theme::Off, WireThickness);
			DrawLed(drawList, center, LedRadius, isOn);
		}
		else DrawGate(drawList, type, topLeft, size, inputs, output);
	}

	float DistanceSquared(ImVec2 a, ImVec2 b)
	{
		const ImVec2 d = Subtract(a, b);
		return d.x * d.x + d.y * d.y;
	}

	ImVec2 GetWirePoint(ImVec2 from, ImVec2 to, float t)
	{
		const float bend = GetWireBend(from, to);
		const float u = 1.0f - t;
		const float a = u * u * u;
		const float b = 3.0f * u * u * t;
		const float c = 3.0f * u * t * t;
		const float d = t * t * t;
		return ImVec2(a * from.x + b * (from.x + bend) + c * (to.x - bend) + d * to.x,
			(a + b) * from.y + (c + d) * to.y);
	}

	float DistanceSquaredToSegment(ImVec2 point, ImVec2 start, ImVec2 end)
	{
		const ImVec2 line = Subtract(end, start);
		const ImVec2 toPoint = Subtract(point, start);
		const float lengthSquared = line.x * line.x + line.y * line.y;
		if (lengthSquared == 0.0f) return DistanceSquared(point, start);

		const float t = std::clamp((toPoint.x * line.x + toPoint.y * line.y) / lengthSquared, 0.0f, 1.0f);
		return DistanceSquared(point, ImVec2(start.x + line.x * t, start.y + line.y * t));
	}

	bool IsOnWireCurve(ImVec2 position, ImVec2 from, ImVec2 to)
	{
		constexpr int segmentCount = 32;
		ImVec2 previous = from;
		for (int i = 1; i <= segmentCount; ++i)
		{
			const ImVec2 current = GetWirePoint(from, to, static_cast<float>(i) / segmentCount);
			if (DistanceSquaredToSegment(position, previous, current) <= WireClickDistance * WireClickDistance)
				return true;
			previous = current;
		}
		return false;
	}
}

Editor::Editor()
	: m_palette{ ComponentType::Switch, ComponentType::LED, ComponentType::AND, ComponentType::OR,
		ComponentType::NOT, ComponentType::XOR, ComponentType::NAND } {}

Editor::Editor(const Challenge& challenge) : m_palette(challenge.allowed_gates)
{
	for (size_t i = 0; i < challenge.inputs.size(); ++i)
	{
		auto input = std::make_unique<Switch>();
		m_challengeInputs.push_back(input.get());
		const ImVec2 position(FixedInputX, FixedNodeTop + FixedNodeSpacing * static_cast<float>(i));
		AddFixedNode(std::move(input), Node{ ComponentType::Switch, position, challenge.inputs.at(i), true });
	}
	for (size_t i = 0; i < challenge.outputs.size(); ++i)
	{
		auto output = std::make_unique<LED>();
		m_challengeOutputs.push_back(output.get());
		const ImVec2 position(FixedOutputX, FixedNodeTop + FixedNodeSpacing * static_cast<float>(i));
		AddFixedNode(std::move(output), Node{ ComponentType::LED, position, challenge.outputs.at(i), true });
	}
}

void Editor::Draw()
{
	DrawPalette();
	ImGui::SameLine();
	DrawCanvas();
}

SavedCircuit Editor::Save() const
{
	SavedCircuit saved;
	for (size_t i = 0; i < m_nodes.size(); ++i)
	{
		if (!m_circuit.HasComponent(i)) continue;

		const Component& component = m_circuit.GetComponent(i);
		const Node& node = m_nodes.at(i);
		const bool isOn = node.type == ComponentType::Switch && component.GetOutput();
		saved.components.push_back({ node.type, component.GetInputCount(), node.position.x, node.position.y, isOn });
	}
	saved.wires = GetRenumberedWires(m_circuit);
	return saved;
}

// Everything that can fail comes first, so a bad save leaves the editor unchanged.
void Editor::Load(const SavedCircuit& saved)
{
	Circuit circuit = BuildCircuit(saved);

	// Fixed nodes are added first and can't be deleted, so they are always the first ones in a save.
	const size_t fixedCount = m_challengeInputs.size() + m_challengeOutputs.size();
	if (saved.components.size() < fixedCount) throw std::runtime_error("Save: challenge inputs or outputs are missing");

	std::vector<Node> nodes;
	for (size_t i = 0; i < saved.components.size(); ++i)
	{
		const SavedComponent& component = saved.components.at(i);
		Node node{ component.type, ImVec2(component.x, component.y), "" };
		if (i < fixedCount)
		{
			if (component.type != m_nodes.at(i).type) throw std::runtime_error("Save: challenge inputs or outputs don't match");
			node.label = m_nodes.at(i).label;
			node.isFixed = true;
		}
		else if (std::find(m_palette.begin(), m_palette.end(), component.type) == m_palette.end())
			throw std::runtime_error("Save: this component is not allowed here");
		nodes.push_back(node);
	}

	m_circuit = std::move(circuit);
	m_nodes = std::move(nodes);
	m_history = CommandHistory();
	ClearSelection();
	for (size_t i = 0; i < m_challengeInputs.size(); ++i)
		m_challengeInputs.at(i) = dynamic_cast<Switch*>(&m_circuit.GetComponent(i));
	for (size_t i = 0; i < m_challengeOutputs.size(); ++i)
		m_challengeOutputs.at(i) = dynamic_cast<LED*>(&m_circuit.GetComponent(m_challengeInputs.size() + i));
}

ChallengeResult Editor::Check(const Challenge& challenge)
{
	return CheckChallenge(challenge, m_circuit, m_challengeInputs, m_challengeOutputs);
}

std::string Editor::ExportVerilog(const std::string& moduleName) const
{
	return ConvertToVerilog(m_circuit, moduleName);
}

size_t Editor::GetGateCount() const
{
	return CountGates(m_circuit);
}

bool Editor::IsEmpty() const
{
	return m_circuit.GetComponentCount() == 0;
}

size_t Editor::GetChangeCount() const
{
	return m_history.GetChangeCount();
}

void Editor::AddFixedNode(std::unique_ptr<Component> component, const Node& node)
{
	m_circuit.AddComponent(std::move(component));
	m_nodes.push_back(node);
}

void Editor::SpawnComponent(ComponentType type)
{
	const float offset = 20.0f * static_cast<float>(m_nodes.size() % 10);
	AddComponent(type, ImVec2(NewNodeX + offset, NewNodeY + offset));
}

void Editor::DropComponent(ComponentType type, ImVec2 mouse)
{
	const ImVec2 size = GetSizeForPins(GetNewInputCount(type));
	AddComponent(type, Subtract(mouse, ImVec2(size.x * 0.5f, size.y * 0.5f)));
	KeepInsideCanvas(m_nodes.size() - 1);
}

void Editor::AddComponent(ComponentType type, ImVec2 position)
{
	Node componentNode{ type, position, "" };
	const size_t index = m_circuit.GetSlotCount();
	m_history.Run(std::make_unique<AddComponentCommand>(m_circuit,
		CreateComponent(type, static_cast<size_t>(m_gateInputCount))));
	m_nodes.push_back(componentNode);
	assert(m_nodes.size() == m_circuit.GetSlotCount());
	SelectNode(index);
}

ImVec2 Editor::GetNodeSize(size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	const size_t pinCount = std::max(component.GetInputCount(), component.GetOutputCount());
	return GetSizeForPins(pinCount);
}

ImVec2 Editor::GetPinPosition(const Pin& pin) const
{
	const Component& component = m_circuit.GetComponent(pin.node);
	const size_t pinCount = pin.isOutput ? component.GetOutputCount() : component.GetInputCount();
	const ImVec2 topLeft = m_nodes.at(pin.node).position;
	const ImVec2 size = GetNodeSize(pin.node);

	const float gap = size.y / static_cast<float>(pinCount + 1);
	const float x = pin.isOutput ? topLeft.x + size.x : topLeft.x;
	return ImVec2(x, topLeft.y + gap * static_cast<float>(pin.index + 1));
}

bool Editor::IsOnNode(size_t node, ImVec2 position) const
{
	const ImVec2 topLeft = m_nodes.at(node).position;
	const ImVec2 bottomRight = Add(topLeft, GetNodeSize(node));
	return position.x >= topLeft.x && position.x < bottomRight.x &&
		position.y >= topLeft.y && position.y < bottomRight.y;
}

bool Editor::IsOnToggle(size_t node, ImVec2 position) const
{
	const ImVec2 size = GetNodeSize(node);
	const ImVec2 center = Add(m_nodes.at(node).position, ImVec2(size.x * 0.5f, size.y * 0.5f));
	return std::abs(position.x - center.x) <= ToggleWidth * 0.5f &&
		std::abs(position.y - center.y) <= ToggleHeight * 0.5f;
}

std::optional<size_t> Editor::FindNodeAt(ImVec2 position) const
{
	for (size_t i = m_nodes.size(); i-- > 0; )
	{
		if (m_circuit.HasComponent(i) && IsOnNode(i, position)) return i;
	}
	return std::nullopt;
}

std::optional<Editor::Pin> Editor::FindPinAt(ImVec2 position) const
{
	for (size_t i = m_nodes.size(); i-- > 0; )
	{
		if (!m_circuit.HasComponent(i)) continue;

		const Component& component = m_circuit.GetComponent(i);
		for (const bool isOutput : { false, true })
		{
			const size_t pinCount = isOutput ? component.GetOutputCount() : component.GetInputCount();
			for (size_t p = 0; p < pinCount; ++p)
			{
				const Pin pin{ i, p, isOutput };
				if (DistanceSquared(position, GetPinPosition(pin)) <= PinClickRadius * PinClickRadius)
					return pin;
			}
		}
		if (IsOnNode(i, position)) return std::nullopt;
	}
	return std::nullopt;
}

std::optional<Wire> Editor::FindWireAt(ImVec2 position) const
{
	const std::vector<Wire>& wires = m_circuit.GetWires();
	for (size_t i = wires.size(); i-- > 0; )
	{
		const Wire& wire = wires.at(i);
		const ImVec2 from = GetPinPosition(Pin{ wire.from_component_index, wire.from_component_pin_index, true });
		const ImVec2 to = GetPinPosition(Pin{ wire.to_component_index, wire.to_component_pin_index, false });
		if (IsOnWireCurve(position, from, to)) return wire;
	}
	return std::nullopt;
}

std::vector<Wire> Editor::FindWiresOn(const Pin& pin) const
{
	std::vector<Wire> found;
	for (const Wire& wire : m_circuit.GetWires())
	{
		const size_t node = pin.isOutput ? wire.from_component_index : wire.to_component_index;
		const size_t index = pin.isOutput ? wire.from_component_pin_index : wire.to_component_pin_index;
		if (node == pin.node && index == pin.index) found.push_back(wire);
	}
	return found;
}

// Must be called right after the canvas's InvisibleButton: IsItem...() asks about the last item.
void Editor::HandleMouse(ImVec2 mouse)
{
	if (ImGui::IsItemActivated()) StartMouseAction(mouse);

	if (ImGui::IsItemActive())
	{
		if (!m_dragStart.empty()) DragNodes(mouse);
		if (m_isBoxSelecting) UpdateBoxSelection(mouse);
	}
	else FinishMouseAction(mouse);
}

void Editor::StartMouseAction(ImVec2 mouse)
{
	m_wireStart = FindPinAt(mouse);
	if (m_wireStart) return;

	const bool isAdding = ImGui::GetIO().KeyCtrl || ImGui::GetIO().KeyShift;
	if (const std::optional<size_t> node = FindNodeAt(mouse)) PressNode(*node, mouse, isAdding);
	else PressEmptyCanvas(mouse, isAdding);
}

void Editor::PressNode(size_t node, ImVec2 mouse, bool isAdding)
{
	if (isAdding)
	{
		m_selectedWire.reset();
		if (m_selectedNodes.erase(node) > 0) return;
		m_selectedNodes.insert(node);
	}
	else
	{
		Switch* clickedSwitch = dynamic_cast<Switch*>(&m_circuit.GetComponent(node));
		if (clickedSwitch != nullptr && IsOnToggle(node, mouse))
		{
			SelectNode(node);
			clickedSwitch->Toggle();
			return;
		}
		if (!m_selectedNodes.contains(node)) SelectNode(node);
		m_pressedNode = node;
	}
	StartDragging(mouse);
}

void Editor::PressEmptyCanvas(ImVec2 mouse, bool isAdding)
{
	if (const std::optional<Wire> wire = FindWireAt(mouse))
	{
		SelectWire(*wire);
		return;
	}
	m_selectedWire.reset();
	if (!isAdding) m_selectedNodes.clear();

	m_isBoxSelecting = true;
	m_mouseStart = mouse;
	m_selectionBeforeBox = m_selectedNodes;
}

void Editor::FinishMouseAction(ImVec2 mouse)
{
	if (m_wireStart)
	{
		if (const std::optional<Pin> end = FindPinAt(mouse)) ConnectPins(*m_wireStart, *end);
	}
	if (!m_dragStart.empty()) FinishDragging();

	m_wireStart.reset();
	m_dragStart.clear();
	m_pressedNode.reset();
	m_isBoxSelecting = false;
}

void Editor::StartDragging(ImVec2 mouse)
{
	m_mouseStart = mouse;
	m_dragStart.clear();
	for (const size_t node : m_selectedNodes) m_dragStart.push_back({ node, m_nodes.at(node).position });
}

void Editor::DragNodes(ImVec2 mouse)
{
	ImVec2 topLeft = m_dragStart.front().position;
	ImVec2 bottomRight = topLeft;
	for (const NodePosition& start : m_dragStart)
	{
		const ImVec2 corner = Add(start.position, GetNodeSize(start.node));
		topLeft = ImVec2(std::min(topLeft.x, start.position.x), std::min(topLeft.y, start.position.y));
		bottomRight = ImVec2(std::max(bottomRight.x, corner.x), std::max(bottomRight.y, corner.y));
	}

	ImVec2 offset = Subtract(mouse, m_mouseStart);
	offset.x = std::clamp(offset.x, -topLeft.x, std::max(-topLeft.x, m_canvasSize.x - bottomRight.x));
	offset.y = std::clamp(offset.y, -topLeft.y, std::max(-topLeft.y, m_canvasSize.y - bottomRight.y));
	for (const NodePosition& start : m_dragStart) m_nodes.at(start.node).position = Add(start.position, offset);
}

void Editor::FinishDragging()
{
	std::vector<NodePosition> dragEnd;
	for (const NodePosition& start : m_dragStart) dragEnd.push_back({ start.node, m_nodes.at(start.node).position });

	const bool moved = m_history.Run(std::make_unique<MoveCommand>(m_nodes, m_dragStart, dragEnd));
	if (!moved && m_pressedNode) SelectNode(*m_pressedNode);
}

void Editor::UpdateBoxSelection(ImVec2 mouse)
{
	const ImVec2 boxMin(std::min(mouse.x, m_mouseStart.x), std::min(mouse.y, m_mouseStart.y));
	const ImVec2 boxMax(std::max(mouse.x, m_mouseStart.x), std::max(mouse.y, m_mouseStart.y));

	m_selectedNodes = m_selectionBeforeBox;
	for (size_t i = 0; i < m_nodes.size(); ++i)
	{
		if (!m_circuit.HasComponent(i)) continue;

		const ImVec2 topLeft = m_nodes.at(i).position;
		const ImVec2 bottomRight = Add(topLeft, GetNodeSize(i));
		if (topLeft.x <= boxMax.x && bottomRight.x >= boxMin.x && topLeft.y <= boxMax.y && bottomRight.y >= boxMin.y)
			m_selectedNodes.insert(i);
	}
}

void Editor::KeepInsideCanvas(size_t node)
{
	const ImVec2 nodeSize = GetNodeSize(node);
	ImVec2& position = m_nodes.at(node).position;
	position.x = std::clamp(position.x, 0.0f, std::max(0.0f, m_canvasSize.x - nodeSize.x));
	position.y = std::clamp(position.y, 0.0f, std::max(0.0f, m_canvasSize.y - nodeSize.y));
}

void Editor::ConnectPins(const Pin& a, const Pin& b)
{
	if (a.isOutput == b.isOutput) return;

	const Pin& from = a.isOutput ? a : b;
	const Pin& to = a.isOutput ? b : a;
	const Wire wire{ from.node, from.index, to.node, to.index };
	m_history.Run(std::make_unique<ConnectCommand>(m_circuit, wire));
}

void Editor::SelectNode(size_t node)
{
	ClearSelection();
	m_selectedNodes.insert(node);
}

void Editor::SelectWire(const Wire& wire)
{
	ClearSelection();
	m_selectedWire = wire;
}

void Editor::ClearSelection()
{
	m_selectedNodes.clear();
	m_selectedWire.reset();
}

void Editor::DeleteSelection()
{
	if (m_selectedWire) DeleteWires({ *m_selectedWire });

	// The slots stay empty, so m_nodes still matches the circuit's indices.
	auto group = std::make_unique<CommandGroup>();
	for (const size_t node : m_selectedNodes)
	{
		if (!m_nodes.at(node).isFixed) group->Add(std::make_unique<RemoveComponentCommand>(m_circuit, node));
	}
	m_history.Run(std::move(group));
	ClearSelection();
}

void Editor::DeleteWires(const std::vector<Wire>& wires)
{
	auto group = std::make_unique<CommandGroup>();
	for (const Wire& wire : wires) group->Add(std::make_unique<DisconnectCommand>(m_circuit, wire));
	m_history.Run(std::move(group));
	m_selectedWire.reset();
}

void Editor::Undo()
{
	if (m_history.Undo()) ClearSelection();
}

void Editor::Redo()
{
	if (m_history.Redo()) ClearSelection();
}

void Editor::HandleKeys()
{
	if (ImGui::IsAnyItemActive() || ImGui::IsPopupOpen(nullptr, ImGuiPopupFlags_AnyPopup)) return;

	if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
		DeleteSelection();
	else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) Undo();
	else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Y) ||
		ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z)) Redo();
	else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_A))
	{
		ClearSelection();
		for (size_t i = 0; i < m_nodes.size(); ++i)
		{
			if (m_circuit.HasComponent(i)) m_selectedNodes.insert(i);
		}
	}
}

size_t Editor::CountWiredInputs(size_t node) const
{
	size_t count = 0;
	for (const Wire& wire : m_circuit.GetWires())
	{
		if (wire.to_component_index == node) ++count;
	}
	return count;
}

void Editor::SetInputCount(size_t node, size_t count)
{
	const size_t currentCount = m_circuit.GetComponent(node).GetInputCount();
	auto group = std::make_unique<CommandGroup>();
	for (size_t i = currentCount; i < count; ++i) group->Add(std::make_unique<AddInputCommand>(m_circuit, node));

	// Go from the last input to the first, so removing one doesn't change the index of the next.
	size_t removeCount = currentCount > count ? currentCount - count : 0;
	for (size_t i = currentCount; i-- > 0 && removeCount > 0; )
	{
		if (!FindWiresOn(Pin{ node, i, false }).empty()) continue;
		group->Add(std::make_unique<RemoveInputCommand>(m_circuit, node, i));
		--removeCount;
	}

	m_history.Run(std::move(group));
	m_selectedWire.reset();
	KeepInsideCanvas(node);
}

void Editor::ShowInputCountSelector(size_t node)
{
	constexpr float buttonSize = 21.0f;
	constexpr float buttonGap = 4.0f;
	const size_t currentCount = m_circuit.GetComponent(node).GetInputCount();
	const size_t wiredCount = CountWiredInputs(node);

	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, ImGui::GetStyle().FramePadding.y));
	for (size_t count = MultiInputGate::MinInputs; count <= MultiInputGate::MaxInputs; ++count)
	{
		if (count > MultiInputGate::MinInputs) ImGui::SameLine(0.0f, buttonGap);

		ImGui::PushStyleColor(ImGuiCol_Button, count == currentCount ? Theme::Button : Theme::Card);
		ImGui::BeginDisabled(count < wiredCount);
		if (ImGui::Button(std::to_string(count).c_str(), ImVec2(buttonSize, 0))) SetInputCount(node, count);
		ImGui::EndDisabled();
		ImGui::PopStyleColor();
	}
	ImGui::PopStyleVar();
}

void Editor::HandleMenu(ImVec2 mouse)
{
	const bool isBusy = ImGui::IsItemActive();
	if (!isBusy && ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
	{
		m_menuPin = FindPinAt(mouse);
		m_menuNode = m_menuPin ? std::nullopt : FindNodeAt(mouse);
		m_menuWire = (m_menuPin || m_menuNode) ? std::nullopt : FindWireAt(mouse);
		if (m_menuNode && !m_selectedNodes.contains(*m_menuNode)) SelectNode(*m_menuNode);
		if (m_menuWire) SelectWire(*m_menuWire);
		if (m_menuPin || m_menuNode || m_menuWire) ImGui::OpenPopup("CanvasMenu");
	}

	if (ImGui::BeginPopup("CanvasMenu"))
	{
		if (m_menuPin) ShowPinMenu(*m_menuPin);
		else if (m_menuNode) ShowNodeMenu(*m_menuNode);
		else if (m_menuWire && ImGui::MenuItem("Remove wire")) DeleteSelection();
		ImGui::EndPopup();
	}
	else
	{
		m_menuPin.reset();
		m_menuNode.reset();
		m_menuWire.reset();
	}
}

void Editor::ShowPinMenu(const Pin& pin)
{
	const std::vector<Wire> wires = FindWiresOn(pin);
	const char* label = wires.size() > 1 ? "Remove all wires" : "Remove wire";
	if (ImGui::MenuItem(label, nullptr, false, !wires.empty()))
		DeleteWires(wires);

	const Component& component = m_circuit.GetComponent(pin.node);
	if (!pin.isOutput && dynamic_cast<const MultiInputGate*>(&component) != nullptr)
	{
		const bool canRemove = component.GetInputCount() > MultiInputGate::MinInputs;
		if (ImGui::MenuItem("Remove this input", nullptr, false, canRemove))
		{
			m_history.Run(std::make_unique<RemoveInputCommand>(m_circuit, pin.node, pin.index));
			m_selectedWire.reset();
		}
	}
}

void Editor::ShowNodeMenu(size_t node)
{
	if (m_selectedNodes.size() > 1)
	{
		const auto count = std::count_if(m_selectedNodes.begin(), m_selectedNodes.end(),
			[&](size_t selected) { return !m_nodes.at(selected).isFixed; });
		const std::string label = "Delete " + std::to_string(count) + (count == 1 ? " component" : " components");
		if (ImGui::MenuItem(label.c_str(), "Del", false, count > 0)) DeleteSelection();
		return;
	}

	const Component& component = m_circuit.GetComponent(node);
	if (dynamic_cast<const MultiInputGate*>(&component) != nullptr)
	{
		ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);

		if (ImGui::MenuItem("Add input", nullptr, false, component.GetInputCount() < MultiInputGate::MaxInputs))
			SetInputCount(node, component.GetInputCount() + 1);

		const bool canRemove = CountWiredInputs(node) < component.GetInputCount() && component.GetInputCount() > MultiInputGate::MinInputs;
		if (ImGui::MenuItem("Remove unused input", nullptr, false, canRemove))
			SetInputCount(node, component.GetInputCount() - 1);

		ImGui::PopItemFlag();
		ShowInputCountSelector(node);
		ImGui::Separator();
	}

	if (ImGui::MenuItem("Delete", "Del", false, !m_nodes.at(node).isFixed)) DeleteSelection();
}

void Editor::DrawWires(ImDrawList* drawList, ImVec2 origin) const
{
	for (const Wire& wire : m_circuit.GetWires())
	{
		const Pin from{ wire.from_component_index, wire.from_component_pin_index, true };
		const Pin to{ wire.to_component_index, wire.to_component_pin_index, false };
		const bool isOn = m_circuit.GetComponent(from.node).GetOutput(from.index);
		const bool isSelected = m_selectedWire == wire;
		DrawWireCurve(drawList, Add(origin, GetPinPosition(from)), Add(origin, GetPinPosition(to)),
			isOn ? Theme::On : Theme::Off, isSelected ? SelectedWireThickness : WireThickness, isOn || isSelected);
	}
}

void Editor::DrawWireBeingMade(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const
{
	if (!m_wireStart) return;

	const ImVec2 pin = Add(origin, GetPinPosition(*m_wireStart));
	const ImVec2 end = Add(origin, mouse);
	if (m_wireStart->isOutput) DrawWireCurve(drawList, pin, end, Theme::Accent, WireThickness, true);
	else DrawWireCurve(drawList, end, pin, Theme::Accent, WireThickness, true);
}

void Editor::DrawNode(ImDrawList* drawList, ImVec2 origin, size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	const ImVec2 size = GetNodeSize(node);
	const ImVec2 topLeft = Add(origin, m_nodes.at(node).position);
	const ImVec2 bottomRight = Add(topLeft, size);

	if (m_selectedNodes.contains(node))
	{
		drawList->AddRectFilled(topLeft, bottomRight, Theme::WithAlpha(Theme::Selection, 25), Theme::Rounding);
		drawList->AddRect(topLeft, bottomRight, Theme::Selection, Theme::Rounding, SelectionThickness);
	}

	const bool output = component.GetOutputCount() > 0 && component.GetOutput();
	DrawPart(drawList, m_nodes.at(node).type, topLeft, size, GetInputValues(node), output);

	const std::string& label = m_nodes.at(node).label;
	const float labelWidth = ImGui::CalcTextSize(label.c_str()).x;
	drawList->AddText(ImVec2(topLeft.x + (size.x - labelWidth) * 0.5f, topLeft.y - LabelHeight), Theme::Text, label.c_str());

	DrawPins(drawList, origin, node);
}

std::vector<bool> Editor::GetInputValues(size_t node) const
{
	std::vector<bool> values(m_circuit.GetComponent(node).GetInputCount());
	for (const Wire& wire : m_circuit.GetWires())
	{
		if (wire.to_component_index != node) continue;
		values.at(wire.to_component_pin_index) =
			m_circuit.GetComponent(wire.from_component_index).GetOutput(wire.from_component_pin_index);
	}
	return values;
}

void Editor::DrawPins(ImDrawList* drawList, ImVec2 origin, size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	const std::vector<bool> inputs = GetInputValues(node);
	for (size_t i = 0; i < inputs.size(); ++i)
		drawList->AddCircleFilled(Add(origin, GetPinPosition(Pin{ node, i, false })), PinRadius,
			inputs.at(i) ? Theme::On : Theme::PartOutline);
	for (size_t i = 0; i < component.GetOutputCount(); ++i)
		drawList->AddCircleFilled(Add(origin, GetPinPosition(Pin{ node, i, true })), PinRadius,
			component.GetOutput(i) ? Theme::On : Theme::PartOutline);
}

void Editor::DrawSelectionBox(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const
{
	if (!m_isBoxSelecting) return;

	const ImVec2 start = Add(origin, m_mouseStart);
	const ImVec2 end = Add(origin, mouse);
	const ImVec2 topLeft(std::min(start.x, end.x), std::min(start.y, end.y));
	const ImVec2 bottomRight(std::max(start.x, end.x), std::max(start.y, end.y));
	drawList->AddRectFilled(topLeft, bottomRight, Theme::WithAlpha(Theme::Selection, 35));
	drawList->AddRect(topLeft, bottomRight, Theme::Selection);
}

size_t Editor::GetNewInputCount(ComponentType type) const
{
	switch (type)
	{
	case ComponentType::Switch: return 0;
	case ComponentType::LED:
	case ComponentType::NOT:	return 1;
	default:					return static_cast<size_t>(m_gateInputCount);
	}
}

void Editor::HandlePaletteDrag(ImVec2 mouse)
{
	if (!m_paletteDrag) return;

	if (ImGui::IsMouseDown(ImGuiMouseButton_Left))
	{
		const size_t inputCount = GetNewInputCount(*m_paletteDrag);
		const ImVec2 size = GetSizeForPins(inputCount);
		const ImVec2 topLeft = Subtract(ImGui::GetMousePos(), ImVec2(size.x * 0.5f, size.y * 0.5f));
		DrawPart(ImGui::GetForegroundDrawList(), *m_paletteDrag, topLeft, size, std::vector<bool>(inputCount), false);
		return;
	}

	const bool isOnCanvas = mouse.x >= 0.0f && mouse.y >= 0.0f && mouse.x < m_canvasSize.x && mouse.y < m_canvasSize.y;
	if (isOnCanvas) DropComponent(*m_paletteDrag, mouse);
	m_paletteDrag.reset();
}

bool Editor::ShowPaletteItem(ComponentType type)
{
	const char* label = GetTypeLabel(type);
	const ImVec2 topLeft = ImGui::GetCursorScreenPos();

	ImGui::PushStyleColor(ImGuiCol_Button, Theme::Card);
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Theme::CardHovered);
	ImGui::PushID(label);
	const bool isClicked = ImGui::Button("##Item", ImVec2(-FLT_MIN, PaletteItemHeight));
	ImGui::PopID();
	ImGui::PopStyleColor(2);

	// Letting go on the button itself is a click, so it only becomes a drag outside it.
	if (ImGui::IsItemActive())
	{
		if (ImGui::IsItemHovered()) m_paletteDrag.reset();
		else m_paletteDrag = type;
	}

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	DrawComponentIcon(drawList, type, Add(topLeft, ImVec2(10.0f, 6.0f)), ImVec2(46.0f, PaletteItemHeight - 12.0f));
	const float textY = (PaletteItemHeight - ImGui::GetFontSize()) * 0.5f;
	drawList->AddText(Add(topLeft, ImVec2(70.0f, textY)), Theme::Text, label);
	return isClicked;
}

void Editor::DrawPalette()
{
	ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::Panel);
	ImGui::BeginChild("Palette", ImVec2(PaletteWidth, 0), ImGuiChildFlags_Borders);
	ImGui::PopStyleColor();

	ImGui::SeparatorText("Components");
	for (const ComponentType type : m_palette)
	{
		if (ShowPaletteItem(type)) SpawnComponent(type);
	}

	ImGui::SeparatorText("New gate inputs");
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::SliderInt("##GateInputs", &m_gateInputCount, static_cast<int>(MultiInputGate::MinInputs),
		static_cast<int>(MultiInputGate::MaxInputs), "%d", ImGuiSliderFlags_AlwaysClamp);

	ImGui::SeparatorText("Edit");
	const float halfWidth = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
	ImGui::BeginDisabled(!m_history.CanUndo());
	if (ImGui::Button("Undo", ImVec2(halfWidth, 0))) Undo();
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::BeginDisabled(!m_history.CanRedo());
	if (ImGui::Button("Redo", ImVec2(halfWidth, 0))) Redo();
	ImGui::EndDisabled();

	if (m_selectedNodes.size() == 1)
	{
		const size_t node = *m_selectedNodes.begin();
		if (dynamic_cast<const MultiInputGate*>(&m_circuit.GetComponent(node)) != nullptr)
		{
			ImGui::SeparatorText("Selected gate inputs");
			ShowInputCountSelector(node);
		}
	}

	ImGui::EndChild();
}

void Editor::DrawCanvas()
{
	ImGui::BeginChild("Canvas", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 size = ImGui::GetContentRegionAvail();

	if (size.x > 0 && size.y > 0)
	{
		ImGui::InvisibleButton("CanvasInput", size);
		const ImVec2 mouse = Subtract(ImGui::GetMousePos(), origin);
		m_canvasSize = size;
		HandleMouse(mouse);
		HandleKeys();
		HandleMenu(mouse);
		HandlePaletteDrag(mouse);

		m_circuit.Eval();

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(origin, Add(origin, size), Theme::Canvas, Theme::Rounding);
		DrawDotGrid(drawList, origin, size);
		DrawWires(drawList, origin);
		for (size_t i = 0; i < m_circuit.GetSlotCount(); ++i)
		{
			if (m_circuit.HasComponent(i)) DrawNode(drawList, origin, i);
		}
		DrawWireBeingMade(drawList, origin, mouse);
		DrawSelectionBox(drawList, origin, mouse);
	}

	ImGui::EndChild();
}
