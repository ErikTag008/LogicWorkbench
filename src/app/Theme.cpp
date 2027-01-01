#include "Theme.h"
#include "AileronFont.h"

void Theme::Apply()
{
	ImGui::GetIO().Fonts->AddFontFromMemoryCompressedTTF(Aileron_compressed_data, Aileron_compressed_size);

	ImGuiStyle& style = ImGui::GetStyle();
	style.FontSizeBase = FontSize;
	style.WindowPadding = ImVec2(12, 12);
	style.FramePadding = ImVec2(10, 6);
	style.ItemSpacing = ImVec2(8, 7);
	style.WindowBorderSize = 0.0f;
	style.WindowRounding = 0.0f;
	style.ChildRounding = Rounding;
	style.PopupRounding = Rounding;
	style.FrameRounding = 6.0f;
	style.GrabRounding = 6.0f;
	style.SeparatorTextBorderSize = 1.0f;
	style.SeparatorTextPadding = ImVec2(0, 4);

	const auto set = [&](ImGuiCol index, ImU32 color)
	{
		style.Colors[index] = ImGui::ColorConvertU32ToFloat4(color);
	};
	set(ImGuiCol_Text, Text);
	set(ImGuiCol_TextDisabled, TextMuted);
	set(ImGuiCol_WindowBg, MenuBackground);
	set(ImGuiCol_ChildBg, IM_COL32(0, 0, 0, 0));
	set(ImGuiCol_PopupBg, Panel);
	set(ImGuiCol_TitleBgActive, Card);
	set(ImGuiCol_ModalWindowDimBg, WithAlpha(MenuBackground, 160));
	set(ImGuiCol_Border, PanelBorder);
	set(ImGuiCol_Separator, PanelBorder);
	set(ImGuiCol_FrameBg, Field);
	set(ImGuiCol_FrameBgHovered, Card);
	set(ImGuiCol_FrameBgActive, Card);
	set(ImGuiCol_SliderGrab, Button);
	set(ImGuiCol_SliderGrabActive, ButtonHovered);
	set(ImGuiCol_Button, Button);
	set(ImGuiCol_ButtonHovered, ButtonHovered);
	set(ImGuiCol_ButtonActive, ButtonActive);
	set(ImGuiCol_Header, Card);
	set(ImGuiCol_HeaderHovered, CardHovered);
	set(ImGuiCol_HeaderActive, Button);
	set(ImGuiCol_ScrollbarBg, Field);
	set(ImGuiCol_ScrollbarGrab, Card);
	set(ImGuiCol_ScrollbarGrabHovered, CardHovered);
	set(ImGuiCol_ScrollbarGrabActive, Button);
	set(ImGuiCol_TableHeaderBg, Card);
	set(ImGuiCol_TableBorderStrong, PanelBorder);
	set(ImGuiCol_TableBorderLight, PanelBorder);
}

ImU32 Theme::WithAlpha(ImU32 color, int alpha)
{
	return (color & ~IM_COL32_A_MASK) | (static_cast<ImU32>(alpha) << IM_COL32_A_SHIFT);
}
