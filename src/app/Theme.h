#pragma once
#include <imgui.h>

namespace Theme
{
	constexpr ImU32 MenuBackground = IM_COL32(30, 20, 51, 255);
	constexpr ImU32 CircuitTrace = IM_COL32(58, 40, 98, 255);
	constexpr ImU32 Panel = IM_COL32(44, 31, 74, 255);
	constexpr ImU32 PanelBorder = IM_COL32(78, 57, 125, 255);
	constexpr ImU32 Field = IM_COL32(27, 19, 46, 255);
	constexpr ImU32 Card = IM_COL32(60, 41, 102, 255);
	constexpr ImU32 CardHovered = IM_COL32(82, 56, 140, 255);
	constexpr ImU32 Button = IM_COL32(124, 77, 219, 255);
	constexpr ImU32 ButtonHovered = IM_COL32(149, 102, 242, 255);
	constexpr ImU32 ButtonActive = IM_COL32(101, 58, 189, 255);
	constexpr ImU32 Accent = IM_COL32(178, 140, 255, 255);

	constexpr ImU32 Canvas = IM_COL32(41, 35, 57, 255);
	constexpr ImU32 CanvasDot = IM_COL32(72, 63, 97, 255);
	constexpr ImU32 Part = IM_COL32(56, 48, 78, 255);
	constexpr ImU32 PartOutline = IM_COL32(214, 204, 240, 255);

	constexpr ImU32 Text = IM_COL32(240, 235, 252, 255);
	constexpr ImU32 TextMuted = IM_COL32(165, 152, 196, 255);
	constexpr ImU32 On = IM_COL32(92, 242, 160, 255);
	constexpr ImU32 Off = IM_COL32(107, 101, 128, 255);
	constexpr ImU32 Selection = IM_COL32(255, 200, 80, 255);
	constexpr ImU32 Star = IM_COL32(255, 200, 80, 255);
	constexpr ImU32 EmptyStar = IM_COL32(92, 70, 140, 255);
	constexpr ImU32 Error = IM_COL32(255, 122, 138, 255);
	constexpr ImU32 ErrorRow = IM_COL32(170, 50, 80, 160);

	constexpr float FontSize = 15.0f;
	constexpr float Rounding = 8.0f;

	void Apply();
	ImU32 WithAlpha(ImU32 color, int alpha);
}
