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
#include <utility>
namespace
{
	constexpr float PaletteWidth = 180.0f;
	constexpr ImU32 CanvasColor = IM_COL32(40, 42, 48, 255);

	constexpr float NodeWidth = 90.0f;
	constexpr float NodeHeight = 50.0f;
	constexpr float NodeRounding = 4.0f;
	constexpr float NodePadding = 8.0f;  // space between the box's edge and its name
	constexpr ImU32 NodeColor = IM_COL32(70, 90, 130, 255);
	constexpr ImU32 NodeTextColor = IM_COL32(255, 255, 255, 255);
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
	std::unique_ptr<Component> newComponent;
	switch (type)
	{
	case ComponentType::Switch: newComponent = std::make_unique<Switch>(); break;
	case ComponentType::LED:	newComponent = std::make_unique<LED>(); break;
	case ComponentType::NOT:	newComponent = std::make_unique<NotGate>(); break;
	case ComponentType::AND:	newComponent = std::make_unique<AndGate>(); break;
	case ComponentType::NAND:	newComponent = std::make_unique<NandGate>(); break;
	case ComponentType::OR:		newComponent = std::make_unique<OrGate>(); break;
	case ComponentType::XOR:	newComponent = std::make_unique<XorGate>(); break;
	default: throw std::invalid_argument("The Component Type was not found."); break;
	}
	// Place new boxes in a staircase so they don't cover each other.
	const float offset = 20.0f * static_cast<float>(m_nodes.size() % 10);
	Node componentNode{ type, ImVec2{ offset, offset } };
	const size_t index = m_circuit.AddComponent(std::move(newComponent));
	m_nodes.push_back(componentNode);
	assert(index == m_nodes.size() - 1);
}

std::optional<size_t> Editor::FindNodeAt(ImVec2 canvasPosition) const
{
	// Go backwards: later boxes are drawn on top, so they should be found first.
	for (size_t i = m_nodes.size(); i-- > 0; )
	{
		if (!m_circuit.HasComponent(i)) continue;

		const ImVec2 topLeft = m_nodes.at(i).position;
		if (canvasPosition.x >= topLeft.x && canvasPosition.x < topLeft.x + NodeWidth &&
			canvasPosition.y >= topLeft.y && canvasPosition.y < topLeft.y + NodeHeight)
			return i;
	}
	return std::nullopt;
}

// Must be called right after the canvas's InvisibleButton: IsItem...() asks about the last item.
void Editor::HandleDragging(ImVec2 origin, ImVec2 size)
{
	const ImVec2 mouseOnScreen = ImGui::GetMousePos();
	const ImVec2 mouse(mouseOnScreen.x - origin.x, mouseOnScreen.y - origin.y);

	if (ImGui::IsItemActivated())  // the mouse button was pressed this frame
	{
		m_draggedNode = FindNodeAt(mouse);
		if (m_draggedNode)
		{
			const ImVec2 position = m_nodes.at(*m_draggedNode).position;
			m_grabOffset = ImVec2(mouse.x - position.x, mouse.y - position.y);
		}
	}

	if (!ImGui::IsItemActive()) m_draggedNode.reset();  // the mouse button was released

	if (m_draggedNode)
	{
		// Keep the whole box inside the canvas, so it can't get lost.
		const float maxX = std::max(0.0f, size.x - NodeWidth);
		const float maxY = std::max(0.0f, size.y - NodeHeight);
		ImVec2& position = m_nodes.at(*m_draggedNode).position;
		position.x = std::clamp(mouse.x - m_grabOffset.x, 0.0f, maxX);
		position.y = std::clamp(mouse.y - m_grabOffset.y, 0.0f, maxY);
	}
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
		HandleDragging(origin, size);

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), CanvasColor);
		// Components are drawn here.
		for (size_t i = 0; i < m_circuit.GetSlotCount(); ++i)
		{
			if (!m_circuit.HasComponent(i)) continue;

			const ImVec2 position = m_nodes.at(i).position;
			const ImVec2 topLeft(origin.x + position.x, origin.y + position.y);
			const ImVec2 bottomRight(topLeft.x + NodeWidth, topLeft.y + NodeHeight);
			drawList->AddRectFilled(topLeft, bottomRight, NodeColor, NodeRounding);

			const std::string name = m_circuit.GetComponent(i).GetName();
			const ImVec2 textPosition(topLeft.x + NodePadding, topLeft.y + NodePadding);
			drawList->AddText(textPosition, NodeTextColor, name.c_str());
		}
	}

	ImGui::EndChild();
}
