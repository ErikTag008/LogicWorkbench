#include "Editor.h"
#include <algorithm>
#include <memory>
#include "core/Switch.h"
#include "core/LED.h"
#include "core/Component.h"
#include "core/Gates.h"
#include <stdexcept>
#include <cassert>
#include <cfloat>
#include <cmath>
#include <string>
#include <utility>

namespace
{
	constexpr float PaletteWidth = 180.0f;
	constexpr ImU32 CanvasColor = IM_COL32(40, 42, 48, 255);

	constexpr float NodeWidth = 90.0f;
	constexpr float NodeMinHeight = 50.0f;  // components with many pins are taller
	constexpr float NodeRounding = 4.0f;
	constexpr float NodePadding = 8.0f;  // space between the box's edge and its name
	constexpr ImU32 NodeColor = IM_COL32(70, 90, 130, 255);
	constexpr ImU32 SelectionColor = IM_COL32(255, 200, 80, 255);
	constexpr float SelectionThickness = 2.0f;
	constexpr ImU32 NodeTextColor = IM_COL32(255, 255, 255, 255);

	constexpr float PinSpacing = 20.0f;
	constexpr float PinRadius = 5.0f;
	constexpr float PinClickRadius = 9.0f;  // bigger than the pin, so it's easy to hit
	constexpr ImU32 PinColor = IM_COL32(200, 200, 205, 255);

	constexpr float WireThickness = 3.0f;
	constexpr float SelectedWireThickness = 6.0f;
	constexpr float WireClickDistance = 7.0f;
	constexpr ImU32 OnColor = IM_COL32(90, 220, 110, 255);
	constexpr ImU32 OffColor = IM_COL32(120, 125, 135, 255);

	// The part of a switch that toggles it. The rest of its box is for dragging.
	constexpr float ToggleWidth = 40.0f;
	constexpr float ToggleHeight = 22.0f;
	constexpr float LedRadius = 14.0f;

	ImVec2 Add(ImVec2 a, ImVec2 b)
	{
		return ImVec2(a.x + b.x, a.y + b.y);
	}

	ImVec2 Subtract(ImVec2 a, ImVec2 b)
	{
		return ImVec2(a.x - b.x, a.y - b.y);
	}

	float DistanceSquared(ImVec2 a, ImVec2 b)
	{
		const ImVec2 d = Subtract(a, b);
		return d.x * d.x + d.y * d.y;
	}

	// How far a wire's control points are from its ends. A wire leaves the output pin
	// going right and arrives at the input pin from the left.
	float GetWireBend(ImVec2 from, ImVec2 to)
	{
		return std::max(30.0f, std::abs(to.x - from.x) * 0.5f);
	}

	void DrawWireCurve(ImDrawList* drawList, ImVec2 from, ImVec2 to, ImU32 color, float thickness = WireThickness)
	{
		const float bend = GetWireBend(from, to);
		drawList->AddBezierCubic(from, ImVec2(from.x + bend, from.y), ImVec2(to.x - bend, to.y), to,
			color, thickness);
	}

	// A point on the same curve that DrawWireCurve draws. t goes from 0 (from) to 1 (to).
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

	// Checks the curve as a chain of short straight lines.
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

void Editor::Draw()
{
	// One ImGui window that always fills the whole SDL window.
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);

	ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
		| ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
	ImGui::Begin("Editor", nullptr, flags);

	DrawPalette();
	ImGui::SameLine();  // put the canvas beside the palette, not below it
	DrawCanvas();

	ImGui::End();
}

void Editor::AddComponent(ComponentType type)
{
	const size_t inputCount = static_cast<size_t>(m_gateInputCount);
	std::unique_ptr<Component> newComponent;
	switch (type)
	{
	case ComponentType::Switch: newComponent = std::make_unique<Switch>(); break;
	case ComponentType::LED:	newComponent = std::make_unique<LED>(); break;
	case ComponentType::NOT:	newComponent = std::make_unique<NotGate>(); break;
	case ComponentType::AND:	newComponent = std::make_unique<AndGate>(inputCount); break;
	case ComponentType::NAND:	newComponent = std::make_unique<NandGate>(inputCount); break;
	case ComponentType::OR:		newComponent = std::make_unique<OrGate>(inputCount); break;
	case ComponentType::XOR:	newComponent = std::make_unique<XorGate>(inputCount); break;
	default: throw std::invalid_argument("The Component Type was not found."); break;
	}
	// Place new boxes in a staircase so they don't cover each other.
	const float offset = 20.0f * static_cast<float>(m_nodes.size() % 10);
	Node componentNode{ type, ImVec2{ offset, offset } };
	const size_t index = m_circuit.AddComponent(std::move(newComponent));
	m_nodes.push_back(componentNode);
	assert(index == m_nodes.size() - 1);
	SelectNode(index);
}

ImVec2 Editor::GetNodeSize(size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	const size_t pinCount = std::max(component.GetInputCount(), component.GetOutputCount());
	return ImVec2(NodeWidth, std::max(NodeMinHeight, PinSpacing * static_cast<float>(pinCount + 1)));
}

ImVec2 Editor::GetPinPosition(const Pin& pin) const
{
	const Component& component = m_circuit.GetComponent(pin.node);
	const size_t pinCount = pin.isOutput ? component.GetOutputCount() : component.GetInputCount();
	const ImVec2 topLeft = m_nodes.at(pin.node).position;
	const ImVec2 size = GetNodeSize(pin.node);

	// n pins split the edge into n + 1 equal gaps.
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
	// Go backwards: later boxes are drawn on top, so they should be found first.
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
		if (IsOnNode(i, position)) return std::nullopt;  // this box covers any pins below it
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

std::optional<size_t> Editor::FindFreeInput(size_t node) const
{
	for (size_t i = m_circuit.GetComponent(node).GetInputCount(); i-- > 0; )
	{
		if (FindWiresOn(Pin{ node, i, false }).empty()) return i;
	}
	return std::nullopt;
}

// Must be called right after the canvas's InvisibleButton: IsItem...() asks about the last item.
void Editor::HandleMouse(ImVec2 mouse)
{
	if (ImGui::IsItemActivated()) StartMouseAction(mouse);  // the button was pressed this frame

	if (ImGui::IsItemActive())
	{
		if (m_draggedNode) DragNode(mouse);
	}
	else  // the button is up
	{
		if (m_wireStart)
		{
			if (const std::optional<Pin> end = FindPinAt(mouse)) ConnectPins(*m_wireStart, *end);
		}
		m_draggedNode.reset();
		m_wireStart.reset();
	}
}

// What a press does depends on what is under the mouse: a pin, a switch's toggle, a box, or a wire.
void Editor::StartMouseAction(ImVec2 mouse)
{
	m_wireStart = FindPinAt(mouse);
	if (m_wireStart) return;

	ClearSelection();
	const std::optional<size_t> node = FindNodeAt(mouse);
	if (!node)
	{
		if (const std::optional<Wire> wire = FindWireAt(mouse)) SelectWire(*wire);
		return;
	}
	SelectNode(*node);

	Switch* clickedSwitch = dynamic_cast<Switch*>(&m_circuit.GetComponent(*node));
	if (clickedSwitch != nullptr && IsOnToggle(*node, mouse))
	{
		clickedSwitch->Toggle();
		return;
	}

	m_draggedNode = node;
	m_grabOffset = Subtract(mouse, m_nodes.at(*node).position);
}

void Editor::DragNode(ImVec2 mouse)
{
	m_nodes.at(*m_draggedNode).position = Subtract(mouse, m_grabOffset);
	KeepInsideCanvas(*m_draggedNode);
}

// Keeps the whole box visible, so it can't get lost.
void Editor::KeepInsideCanvas(size_t node)
{
	const ImVec2 nodeSize = GetNodeSize(node);
	ImVec2& position = m_nodes.at(node).position;
	position.x = std::clamp(position.x, 0.0f, std::max(0.0f, m_canvasSize.x - nodeSize.x));
	position.y = std::clamp(position.y, 0.0f, std::max(0.0f, m_canvasSize.y - nodeSize.y));
}

// A wire can be drawn in either direction, so find out which pin is the output.
void Editor::ConnectPins(const Pin& a, const Pin& b)
{
	if (a.isOutput == b.isOutput) return;

	const Pin& from = a.isOutput ? a : b;
	const Pin& to = a.isOutput ? b : a;
	// Returns false for a loop or an input that already has a wire. Then nothing changes.
	m_circuit.Connect(Wire{ from.node, from.index, to.node, to.index });
}

void Editor::SelectNode(size_t node)
{
	ClearSelection();
	m_selectedNode = node;
}

void Editor::SelectWire(const Wire& wire)
{
	ClearSelection();
	m_selectedWire = wire;
}

void Editor::ClearSelection()
{
	m_selectedNode.reset();
	m_selectedWire.reset();
}

void Editor::DeleteNode(size_t node)
{
	// The slot stays empty, so m_nodes still matches the circuit's indices.
	m_circuit.RemoveComponent(node);
	ClearSelection();  // the selected thing may be gone: this box or one of its wires
}

void Editor::DeleteWire(const Wire& wire)
{
	m_circuit.Disconnect(wire);
	if (m_selectedWire == wire) m_selectedWire.reset();
}

void Editor::HandleDeleteKey()
{
	// Ignore the key while something is being dragged, a number is being typed, or the menu is open.
	if (ImGui::IsAnyItemActive() || ImGui::IsPopupOpen("CanvasMenu")) return;
	if (!ImGui::IsKeyPressed(ImGuiKey_Delete, false) && !ImGui::IsKeyPressed(ImGuiKey_Backspace, false)) return;

	if (m_selectedNode) DeleteNode(*m_selectedNode);
	else if (m_selectedWire) DeleteWire(Wire(*m_selectedWire));  // a copy, because DeleteWire clears the original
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
	const Component& component = m_circuit.GetComponent(node);
	while (component.GetInputCount() < count)
	{
		if (!m_circuit.AddInput(node)) break;
	}
	while (component.GetInputCount() > count)
	{
		const std::optional<size_t> freeInput = FindFreeInput(node);
		if (!freeInput || !m_circuit.RemoveInput(node, *freeInput)) break;
	}
	m_selectedWire.reset();  // its input's index may have changed
	KeepInsideCanvas(node);  // the box may have become taller
}

// One button for each possible input count, so any count is one click away.
void Editor::ShowInputCountSelector(size_t node)
{
	constexpr float buttonSize = 20.0f;
	constexpr float buttonGap = 4.0f;
	const size_t currentCount = m_circuit.GetComponent(node).GetInputCount();
	const size_t wiredCount = CountWiredInputs(node);

	for (size_t count = MultiInputGate::MinInputs; count <= MultiInputGate::MaxInputs; ++count)
	{
		if (count > MultiInputGate::MinInputs) ImGui::SameLine(0.0f, buttonGap);

		const ImGuiCol color = count == currentCount ? ImGuiCol_ButtonActive : ImGuiCol_Button;
		ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(color));
		ImGui::BeginDisabled(count < wiredCount);  // it would have to remove a wire
		if (ImGui::Button(std::to_string(count).c_str(), ImVec2(buttonSize, 0))) SetInputCount(node, count);
		ImGui::EndDisabled();
		ImGui::PopStyleColor();
	}
}

// The right-click menu. Like HandleMouse, it must come after the InvisibleButton with no other item between.
void Editor::HandleMenu(ImVec2 mouse)
{
	const bool isBusy = ImGui::IsItemActive();  // the left button is dragging something
	if (!isBusy && ImGui::IsItemHovered() && ImGui::IsMouseReleased(ImGuiMouseButton_Right))
	{
		// Same order as they are drawn, from top to bottom.
		m_menuPin = FindPinAt(mouse);
		m_menuNode = m_menuPin ? std::nullopt : FindNodeAt(mouse);
		m_menuWire = (m_menuPin || m_menuNode) ? std::nullopt : FindWireAt(mouse);
		if (m_menuNode) SelectNode(*m_menuNode);
		if (m_menuWire) SelectWire(*m_menuWire);
		if (m_menuPin || m_menuNode || m_menuWire) ImGui::OpenPopup("CanvasMenu");
	}

	if (ImGui::BeginPopup("CanvasMenu"))
	{
		if (m_menuPin) ShowPinMenu(*m_menuPin);
		else if (m_menuNode) ShowNodeMenu(*m_menuNode);
		else if (m_menuWire && ImGui::MenuItem("Remove wire")) DeleteWire(*m_menuWire);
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
	{
		for (const Wire& wire : wires) DeleteWire(wire);
	}

	const Component& component = m_circuit.GetComponent(pin.node);
	if (!pin.isOutput && dynamic_cast<const MultiInputGate*>(&component) != nullptr)
	{
		const bool canRemove = component.GetInputCount() > MultiInputGate::MinInputs;
		if (ImGui::MenuItem("Remove this input", nullptr, false, canRemove))
		{
			m_circuit.RemoveInput(pin.node, pin.index);
			m_selectedWire.reset();  // its input's index may have changed
		}
	}
}

void Editor::ShowNodeMenu(size_t node)
{
	const Component& component = m_circuit.GetComponent(node);
	if (dynamic_cast<const MultiInputGate*>(&component) != nullptr)
	{
		// Keep the menu open, so several inputs can be added or removed in a row.
		ImGui::PushItemFlag(ImGuiItemFlags_AutoClosePopups, false);

		if (ImGui::MenuItem("Add input", nullptr, false, component.GetInputCount() < MultiInputGate::MaxInputs))
			SetInputCount(node, component.GetInputCount() + 1);

		// Only removes an input without a wire, so nothing gets disconnected by accident.
		const bool canRemove = FindFreeInput(node) && component.GetInputCount() > MultiInputGate::MinInputs;
		if (ImGui::MenuItem("Remove unused input", nullptr, false, canRemove))
			SetInputCount(node, component.GetInputCount() - 1);

		ImGui::PopItemFlag();
		ShowInputCountSelector(node);
		ImGui::Separator();
	}

	if (ImGui::MenuItem("Delete", "Del")) DeleteNode(node);
}

void Editor::DrawWires(ImDrawList* drawList, ImVec2 origin) const
{
	for (const Wire& wire : m_circuit.GetWires())
	{
		const Pin from{ wire.from_component_index, wire.from_component_pin_index, true };
		const Pin to{ wire.to_component_index, wire.to_component_pin_index, false };
		const bool isOn = m_circuit.GetComponent(from.node).GetOutput(from.index);
		DrawWireCurve(drawList, Add(origin, GetPinPosition(from)), Add(origin, GetPinPosition(to)),
			isOn ? OnColor : OffColor, m_selectedWire == wire ? SelectedWireThickness : WireThickness);
	}
}

void Editor::DrawWireBeingMade(ImDrawList* drawList, ImVec2 origin, ImVec2 mouse) const
{
	if (!m_wireStart) return;

	const ImVec2 pin = Add(origin, GetPinPosition(*m_wireStart));
	const ImVec2 end = Add(origin, mouse);
	if (m_wireStart->isOutput) DrawWireCurve(drawList, pin, end, PinColor);
	else DrawWireCurve(drawList, end, pin, PinColor);
}

void Editor::DrawNode(ImDrawList* drawList, ImVec2 origin, size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	const ImVec2 size = GetNodeSize(node);
	const ImVec2 topLeft = Add(origin, m_nodes.at(node).position);
	const ImVec2 center = Add(topLeft, ImVec2(size.x * 0.5f, size.y * 0.5f));
	drawList->AddRectFilled(topLeft, Add(topLeft, size), NodeColor, NodeRounding);
	if (m_selectedNode == node)
		drawList->AddRect(topLeft, Add(topLeft, size), SelectionColor, NodeRounding, SelectionThickness);

	if (dynamic_cast<const Switch*>(&component) != nullptr)
	{
		const bool isOn = component.GetOutput(0);
		const ImVec2 half(ToggleWidth * 0.5f, ToggleHeight * 0.5f);
		drawList->AddRectFilled(Subtract(center, half), Add(center, half), isOn ? OnColor : OffColor, half.y);
		const float knobOffset = half.x - half.y;
		const ImVec2 knob(center.x + (isOn ? knobOffset : -knobOffset), center.y);
		drawList->AddCircleFilled(knob, half.y - 3.0f, NodeTextColor);
	}
	else if (const LED* led = dynamic_cast<const LED*>(&component))
	{
		drawList->AddCircleFilled(center, LedRadius, led->IsLit() ? OnColor : OffColor);
	}
	else
	{
		const std::string name = component.GetName();
		drawList->AddText(Add(topLeft, ImVec2(NodePadding, NodePadding)), NodeTextColor, name.c_str());
	}

	DrawPins(drawList, origin, node);
}

void Editor::DrawPins(ImDrawList* drawList, ImVec2 origin, size_t node) const
{
	const Component& component = m_circuit.GetComponent(node);
	for (size_t i = 0; i < component.GetInputCount(); ++i)
		drawList->AddCircleFilled(Add(origin, GetPinPosition(Pin{ node, i, false })), PinRadius, PinColor);
	for (size_t i = 0; i < component.GetOutputCount(); ++i)
		drawList->AddCircleFilled(Add(origin, GetPinPosition(Pin{ node, i, true })), PinRadius, PinColor);
}

void Editor::DrawPalette()
{
	struct PaletteItem
	{
		const char* label;  // also the button's ImGui ID, so it must be unique
		ComponentType type;
	};
	static constexpr PaletteItem items[] = {
		{ "Switch", ComponentType::Switch },
		{ "LED",    ComponentType::LED },
		{ "And",    ComponentType::AND },
		{ "Or",     ComponentType::OR },
		{ "Not",    ComponentType::NOT },
		{ "Xor",    ComponentType::XOR },
		{ "Nand",   ComponentType::NAND },
	};

	// A height of 0 means "use all the space that is left".
	ImGui::BeginChild("Palette", ImVec2(PaletteWidth, 0), ImGuiChildFlags_Borders);

	ImGui::SeparatorText("Components");
	for (const PaletteItem& item : items)
	{
		// A width of -FLT_MIN means "stretch to the right edge".
		if (ImGui::Button(item.label, ImVec2(-FLT_MIN, 0)))
			AddComponent(item.type);
	}

	ImGui::SeparatorText("New gate inputs");
	ImGui::SetNextItemWidth(-FLT_MIN);
	// AlwaysClamp also limits numbers typed in with Ctrl+click.
	ImGui::SliderInt("##GateInputs", &m_gateInputCount, static_cast<int>(MultiInputGate::MinInputs),
		static_cast<int>(MultiInputGate::MaxInputs), "%d", ImGuiSliderFlags_AlwaysClamp);

	if (m_selectedNode && dynamic_cast<const MultiInputGate*>(&m_circuit.GetComponent(*m_selectedNode)) != nullptr)
	{
		ImGui::SeparatorText("Selected gate inputs");
		ShowInputCountSelector(*m_selectedNode);
	}

	ImGui::EndChild();
}

void Editor::DrawCanvas()
{
	ImGui::BeginChild("Canvas", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

	// Top-left corner of the canvas on the screen.
	// Draw lists use screen coordinates: screen position = origin + canvas position.
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 size = ImGui::GetContentRegionAvail();

	if (size.x > 0 && size.y > 0)  // InvisibleButton doesn't allow a size of 0
	{
		// One button over the whole canvas receives all of its mouse input.
		ImGui::InvisibleButton("CanvasInput", size);
		const ImVec2 mouse = Subtract(ImGui::GetMousePos(), origin);
		m_canvasSize = size;
		HandleMouse(mouse);
		HandleDeleteKey();
		HandleMenu(mouse);

		// Update the whole circuit after any changes, so this frame shows the current values.
		m_circuit.Eval();

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(origin, Add(origin, size), CanvasColor);
		DrawWires(drawList, origin);
		for (size_t i = 0; i < m_circuit.GetSlotCount(); ++i)
		{
			if (m_circuit.HasComponent(i)) DrawNode(drawList, origin, i);
		}
		DrawWireBeingMade(drawList, origin, mouse);
	}

	ImGui::EndChild();
}
