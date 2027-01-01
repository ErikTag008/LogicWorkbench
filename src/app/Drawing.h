#pragma once
#include "core/ComponentType.h"
#include <imgui.h>
#include <vector>

inline ImVec2 Add(ImVec2 a, ImVec2 b) { return ImVec2(a.x + b.x, a.y + b.y); }
inline ImVec2 Subtract(ImVec2 a, ImVec2 b) { return ImVec2(a.x - b.x, a.y - b.y); }

const char* GetTypeLabel(ComponentType type);

void DrawWireCurve(ImDrawList* drawList, ImVec2 from, ImVec2 to, ImU32 color, float thickness, bool isGlowing);
float GetWireBend(ImVec2 from, ImVec2 to);

void DrawGate(ImDrawList* drawList, ComponentType type, ImVec2 topLeft, ImVec2 size,
	const std::vector<bool>& inputs, bool output);
void DrawToggle(ImDrawList* drawList, ImVec2 center, ImVec2 size, bool isOn);
void DrawLed(ImDrawList* drawList, ImVec2 center, float radius, bool isOn);
void DrawComponentIcon(ImDrawList* drawList, ComponentType type, ImVec2 topLeft, ImVec2 size);

void DrawStars(ImDrawList* drawList, ImVec2 center, float radius, int stars);
void DrawLogo(ImDrawList* drawList, ImVec2 topLeft, float size);
void DrawDotGrid(ImDrawList* drawList, ImVec2 topLeft, ImVec2 size);
void DrawCircuitTraces(ImDrawList* drawList, ImVec2 topLeft, ImVec2 size);
