#include "Drawing.h"
#include "Theme.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float Pi = 3.14159265f;
	constexpr int MaxStars = 3;

	bool IsCurvedBack(ComponentType type)
	{
		return type == ComponentType::OR || type == ComponentType::XOR;
	}

	void AddBody(ImDrawList* drawList, ComponentType type, ImVec2 min, ImVec2 max, float backDepth)
	{
		const float width = max.x - min.x;
		const float middle = (min.y + max.y) * 0.5f;

		if (type == ComponentType::NOT)
		{
			drawList->PathLineTo(min);
			drawList->PathLineTo(ImVec2(max.x, middle));
			drawList->PathLineTo(ImVec2(min.x, max.y));
		}
		else if (IsCurvedBack(type))
		{
			drawList->PathLineTo(min);
			drawList->PathBezierCubicCurveTo(ImVec2(min.x + width * 0.55f, min.y),
				ImVec2(min.x + width * 0.82f, min.y + (middle - min.y) * 0.45f), ImVec2(max.x, middle), 16);
			drawList->PathBezierCubicCurveTo(ImVec2(min.x + width * 0.82f, max.y - (max.y - middle) * 0.45f),
				ImVec2(min.x + width * 0.55f, max.y), ImVec2(min.x, max.y), 16);
			drawList->PathBezierQuadraticCurveTo(ImVec2(min.x + backDepth * 2.0f, middle), min, 16);
			drawList->_Path.pop_back();
		}
		else
		{
			const float arcStart = min.x + width * 0.45f;
			drawList->PathLineTo(min);
			drawList->PathEllipticalArcTo(ImVec2(arcStart, middle), ImVec2(max.x - arcStart, middle - min.y),
				0.0f, -Pi * 0.5f, Pi * 0.5f, 24);
			drawList->PathLineTo(ImVec2(min.x, max.y));
		}
	}

	void DrawLead(ImDrawList* drawList, ImVec2 from, ImVec2 to, float thickness, bool isOn)
	{
		drawList->AddLine(from, to, isOn ? Theme::On : Theme::Off, thickness);
	}

	void DrawStar(ImDrawList* drawList, ImVec2 center, float radius, ImU32 color)
	{
		constexpr int pointCount = 10;
		ImVec2 points[pointCount];
		for (int i = 0; i < pointCount; ++i)
		{
			const float distance = i % 2 == 0 ? radius : radius * 0.48f;
			const float angle = Pi * 2.0f * static_cast<float>(i) / pointCount - Pi * 0.5f;
			points[i] = ImVec2(center.x + distance * std::cos(angle), center.y + distance * std::sin(angle));
		}
		drawList->AddConcavePolyFilled(points, pointCount, color);
	}
}

const char* GetTypeLabel(ComponentType type)
{
	switch (type)
	{
	case ComponentType::Switch: return "Switch";
	case ComponentType::LED:	return "LED";
	case ComponentType::AND:	return "AND";
	case ComponentType::OR:		return "OR";
	case ComponentType::NOT:	return "NOT";
	case ComponentType::XOR:	return "XOR";
	case ComponentType::NAND:	return "NAND";
	}
	return "?";
}

float GetWireBend(ImVec2 from, ImVec2 to)
{
	return std::max(30.0f, std::abs(to.x - from.x) * 0.5f);
}

void DrawWireCurve(ImDrawList* drawList, ImVec2 from, ImVec2 to, ImU32 color, float thickness, bool isGlowing)
{
	const float bend = GetWireBend(from, to);
	const ImVec2 control1(from.x + bend, from.y);
	const ImVec2 control2(to.x - bend, to.y);
	if (isGlowing)
	{
		drawList->AddBezierCubic(from, control1, control2, to, Theme::WithAlpha(color, 22), thickness + 11.0f);
		drawList->AddBezierCubic(from, control1, control2, to, Theme::WithAlpha(color, 50), thickness + 5.0f);
	}
	drawList->AddBezierCubic(from, control1, control2, to, color, thickness);
}

void DrawGate(ImDrawList* drawList, ComponentType type, ImVec2 topLeft, ImVec2 size,
	const std::vector<bool>& inputs, bool output)
{
	const float thickness = std::clamp(size.x / 40.0f, 1.5f, 2.2f);
	const float bubble = type == ComponentType::NOT || type == ComponentType::NAND ? size.x * 0.05f : 0.0f;
	const float right = topLeft.x + size.x;
	const float middle = topLeft.y + size.y * 0.5f;
	const float margin = size.y > 40.0f ? 6.0f : 2.0f;
	const ImVec2 min(topLeft.x + size.x * 0.2f, topLeft.y + margin);
	const ImVec2 max(topLeft.x + size.x * 0.82f - bubble * 2.0f, topLeft.y + size.y - margin);
	const float backDepth = IsCurvedBack(type) ? size.x * 0.12f : 0.0f;
	const float xorGap = type == ComponentType::XOR ? size.x * 0.08f : 0.0f;

	for (size_t i = 0; i < inputs.size(); ++i)
	{
		const float y = topLeft.y + size.y * static_cast<float>(i + 1) / static_cast<float>(inputs.size() + 1);
		const float t = std::clamp((y - min.y) / (max.y - min.y), 0.0f, 1.0f);
		const float backX = min.x + backDepth * 4.0f * t * (1.0f - t) - xorGap;
		DrawLead(drawList, ImVec2(topLeft.x, y), ImVec2(backX, y), thickness, inputs.at(i));
	}
	DrawLead(drawList, ImVec2(max.x + bubble * 2.0f, middle), ImVec2(right, middle), thickness, output);

	AddBody(drawList, type, min, max, backDepth);
	drawList->PathFillConcave(Theme::Part);
	AddBody(drawList, type, min, max, backDepth);
	drawList->PathStroke(Theme::PartOutline, thickness, ImDrawFlags_Closed);

	if (xorGap > 0.0f)
	{
		drawList->AddBezierQuadratic(ImVec2(min.x - xorGap, min.y), ImVec2(min.x + backDepth * 2.0f - xorGap, middle),
			ImVec2(min.x - xorGap, max.y), Theme::PartOutline, thickness);
	}
	if (bubble > 0.0f)
	{
		const ImVec2 center(max.x + bubble, middle);
		drawList->AddCircleFilled(center, bubble, Theme::Part);
		drawList->AddCircle(center, bubble, Theme::PartOutline, 0, thickness);
	}
}

void DrawToggle(ImDrawList* drawList, ImVec2 center, ImVec2 size, bool isOn)
{
	const ImVec2 half(size.x * 0.5f, size.y * 0.5f);
	const ImVec2 min = Subtract(center, half);
	const ImVec2 max = Add(center, half);
	if (isOn)
	{
		const ImVec2 glow(4.0f, 4.0f);
		drawList->AddRectFilled(Subtract(min, glow), Add(max, glow), Theme::WithAlpha(Theme::On, 45), half.y + glow.y);
	}
	drawList->AddRectFilled(min, max, isOn ? Theme::On : Theme::Off, half.y);
	const float knobOffset = half.x - half.y;
	drawList->AddCircleFilled(ImVec2(center.x + (isOn ? knobOffset : -knobOffset), center.y),
		half.y * 0.72f, isOn ? Theme::Canvas : Theme::Text);
}

void DrawLed(ImDrawList* drawList, ImVec2 center, float radius, bool isOn)
{
	if (isOn)
	{
		drawList->AddCircleFilled(center, radius * 1.8f, Theme::WithAlpha(Theme::On, 25));
		drawList->AddCircleFilled(center, radius * 1.4f, Theme::WithAlpha(Theme::On, 55));
	}
	drawList->AddCircleFilled(center, radius, isOn ? Theme::On : Theme::Part);
	drawList->AddCircle(center, radius, isOn ? Theme::Text : Theme::PartOutline, 0, radius > 10.0f ? 2.0f : 1.5f);
	drawList->AddCircleFilled(ImVec2(center.x - radius * 0.35f, center.y - radius * 0.35f), radius * 0.22f,
		Theme::WithAlpha(Theme::Text, isOn ? 230 : 90));
}

void DrawComponentIcon(ImDrawList* drawList, ComponentType type, ImVec2 topLeft, ImVec2 size)
{
	const ImVec2 center(topLeft.x + size.x * 0.5f, topLeft.y + size.y * 0.5f);
	if (type == ComponentType::Switch) DrawToggle(drawList, center, ImVec2(size.y * 1.25f, size.y * 0.65f), false);
	else if (type == ComponentType::LED) DrawLed(drawList, center, size.y * 0.36f, false);
	else DrawGate(drawList, type, topLeft, size, std::vector<bool>(type == ComponentType::NOT ? 1 : 2), false);
}

void DrawStars(ImDrawList* drawList, ImVec2 center, float radius, int stars)
{
	const float spacing = radius * 2.4f;
	for (int i = 0; i < MaxStars; ++i)
	{
		const float x = center.x + spacing * (static_cast<float>(i) - (MaxStars - 1) * 0.5f);
		DrawStar(drawList, ImVec2(x, center.y), radius, i < stars ? Theme::Star : Theme::EmptyStar);
	}
}

void DrawLogo(ImDrawList* drawList, ImVec2 topLeft, float size)
{
	const float pinLength = size * 0.14f;
	const ImVec2 min = Add(topLeft, ImVec2(pinLength, pinLength));
	const ImVec2 max = Add(topLeft, ImVec2(size - pinLength, size - pinLength));
	for (int i = 1; i <= 4; ++i)
	{
		const float offset = pinLength + (size - pinLength * 2.0f) * static_cast<float>(i) / 5.0f;
		drawList->AddLine(ImVec2(topLeft.x + offset, topLeft.y), ImVec2(topLeft.x + offset, topLeft.y + size), Theme::Accent, 2.0f);
		drawList->AddLine(ImVec2(topLeft.x, topLeft.y + offset), ImVec2(topLeft.x + size, topLeft.y + offset), Theme::Accent, 2.0f);
	}
	drawList->AddRectFilled(min, max, Theme::Panel, 6.0f);
	drawList->AddRect(min, max, Theme::Accent, 6.0f, 2.0f);

	const ImVec2 gateSize(size * 0.54f, size * 0.36f);
	DrawGate(drawList, ComponentType::AND, Add(topLeft, ImVec2((size - gateSize.x) * 0.5f, (size - gateSize.y) * 0.5f)),
		gateSize, { true, true }, true);
}

void DrawDotGrid(ImDrawList* drawList, ImVec2 topLeft, ImVec2 size)
{
	constexpr float spacing = 24.0f;
	for (float y = spacing; y < size.y; y += spacing)
	{
		for (float x = spacing; x < size.x; x += spacing)
		{
			const ImVec2 dot = Add(topLeft, ImVec2(x, y));
			drawList->AddRectFilled(dot, Add(dot, ImVec2(2.0f, 2.0f)), Theme::CanvasDot);
		}
	}
}

void DrawCircuitTraces(ImDrawList* drawList, ImVec2 topLeft, ImVec2 size)
{
	struct Trace
	{
		float start;
		float length;
		float bend;
	};
	static constexpr Trace traces[] = {
		{ 0.08f, 0.17f, 40.0f }, { 0.13f, 0.14f, 40.0f }, { 0.18f, 0.10f, 40.0f }, { 0.30f, 0.09f, -30.0f },
		{ 0.35f, 0.14f, -30.0f }, { 0.62f, 0.12f, 30.0f }, { 0.67f, 0.08f, 30.0f }, { 0.80f, 0.08f, -45.0f },
		{ 0.85f, 0.12f, -45.0f }, { 0.90f, 0.15f, -45.0f },
	};

	for (const bool isRight : { false, true })
	{
		const float edge = isRight ? topLeft.x + size.x : topLeft.x;
		const float direction = isRight ? -1.0f : 1.0f;
		for (const Trace& trace : traces)
		{
			const float y = topLeft.y + size.y * (isRight ? 1.0f - trace.start : trace.start);
			const float bend = isRight ? -trace.bend : trace.bend;
			const float corner = edge + direction * size.x * trace.length * 0.6f;
			const ImVec2 end(corner + direction * (std::abs(bend) + size.x * trace.length * 0.4f), y + bend);

			drawList->PathLineTo(ImVec2(edge, y));
			drawList->PathLineTo(ImVec2(corner, y));
			drawList->PathLineTo(ImVec2(corner + direction * std::abs(bend), y + bend));
			drawList->PathLineTo(end);
			drawList->PathStroke(Theme::CircuitTrace, 2.0f);
			drawList->AddCircleFilled(end, 5.0f, Theme::CircuitTrace);
			drawList->AddCircleFilled(end, 2.0f, Theme::MenuBackground);
		}
	}
}
