#include "Editor.h"
#include <imgui.h>

namespace
{
	constexpr float PaletteWidth = 180.0f;
	constexpr ImU32 CanvasColor = IM_COL32(40, 42, 48, 255);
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

void Editor::DrawPalette()
{
	// A height of 0 means "use all the space that is left".
	ImGui::BeginChild("Palette", ImVec2(PaletteWidth, 0), ImGuiChildFlags_Borders);

	ImGui::SeparatorText("Components");
	// Palette buttons go here.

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

		ImDrawList* drawList = ImGui::GetWindowDrawList();
		drawList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), CanvasColor);
		// Components are drawn here.
	}

	ImGui::EndChild();
}
