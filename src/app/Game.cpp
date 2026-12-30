#include "Game.h"
#include "Drawing.h"
#include "Theme.h"
#include <algorithm>
#include <cfloat>
#include <string>

namespace
{
	constexpr float PanelWidth = 280.0f;
	constexpr float MenuWidth = 760.0f;
	constexpr float MenuHeight = 520.0f;
	constexpr float BigButtonHeight = 56.0f;
	constexpr float CheckButtonHeight = 40.0f;
	constexpr int CardColumns = 4;
	constexpr float CardHeight = 130.0f;
	constexpr float CardGap = 14.0f;
	constexpr float LogoSize = 72.0f;
	constexpr float TitleFontSize = 42.0f;

	void DrawCenteredText(ImDrawList* drawList, ImVec2 center, float fontSize, ImU32 color, const std::string& text)
	{
		ImGui::PushFont(nullptr, fontSize);
		const ImVec2 size = ImGui::CalcTextSize(text.c_str());
		drawList->AddText(ImVec2(center.x - size.x * 0.5f, center.y - size.y * 0.5f), color, text.c_str());
		ImGui::PopFont();
	}

	bool GetInputValue(const Challenge& challenge, size_t row, size_t input)
	{
		return ((row >> (challenge.inputs.size() - 1 - input)) & 1) != 0;
	}

	std::string DescribeMismatch(const Challenge& challenge, const Mismatch& mismatch)
	{
		std::string text = "Wrong when ";
		for (size_t i = 0; i < challenge.inputs.size(); ++i)
		{
			if (i > 0) text += ", ";
			text += challenge.inputs.at(i) + "=" + (GetInputValue(challenge, mismatch.row, i) ? "1" : "0");
		}
		const bool expected = challenge.expected.at(mismatch.row).at(mismatch.output);
		return text + ". " + challenge.outputs.at(mismatch.output) + " should be " + (expected ? "1" : "0") + ".";
	}
}

Game::Game()
{
	for (const Challenge& challenge : GetChallenges()) m_levels.push_back(Level{ challenge, nullptr, std::nullopt });
}

void Game::Draw()
{
	const ImGuiViewport* viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(viewport->WorkPos);
	ImGui::SetNextWindowSize(viewport->WorkSize);

	const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove
		| ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;
	ImGui::Begin("Game", nullptr, flags);

	switch (m_screen)
	{
	case Screen::Menu:		DrawMenu(); break;
	case Screen::Sandbox:	DrawSandbox(); break;
	case Screen::Challenge:	DrawLevel(m_levels.at(m_currentLevel)); break;
	}

	ImGui::End();
}

void Game::OpenLevel(size_t index)
{
	Level& level = m_levels.at(index);
	if (level.editor == nullptr) level.editor = std::make_unique<Editor>(level.challenge);
	m_currentLevel = index;
	m_screen = Screen::Challenge;
}

void Game::CheckLevel(Level& level)
{
	level.result = level.editor->Check(level.challenge);
	level.checkedChangeCount = level.editor->GetChangeCount();
	if (level.result->stars > level.bestStars) level.bestStars = level.result->stars;
}

void Game::DrawMenu()
{
	DrawCircuitTraces(ImGui::GetWindowDrawList(), ImGui::GetWindowPos(), ImGui::GetWindowSize());

	const ImVec2 space = ImGui::GetContentRegionAvail();
	const ImVec2 cursor = ImGui::GetCursorPos();
	const float width = std::min(MenuWidth, space.x);
	ImGui::SetCursorPos(ImVec2(cursor.x + (space.x - width) * 0.5f, cursor.y + std::max(0.0f, (space.y - MenuHeight) * 0.5f)));

	ImGui::BeginChild("Menu", ImVec2(width, 0));
	DrawTitle(width);
	DrawSandboxButton(width);
	ImGui::Dummy(ImVec2(0, 12.0f));

	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(CardGap, CardGap));
	const float cardWidth = (ImGui::GetContentRegionAvail().x - CardGap * (CardColumns - 1)) / CardColumns;
	for (size_t i = 0; i < m_levels.size(); ++i)
	{
		if (i % CardColumns != 0) ImGui::SameLine();
		DrawCard(i, ImVec2(cardWidth, CardHeight));
	}
	ImGui::PopStyleVar();
	ImGui::EndChild();
}

void Game::DrawTitle(float width)
{
	constexpr float gap = 18.0f;
	ImDrawList* drawList = ImGui::GetWindowDrawList();
	ImGui::PushFont(nullptr, TitleFontSize);
	const float firstWidth = ImGui::CalcTextSize("Logic").x;
	const ImVec2 textSize = ImGui::CalcTextSize("LogicWorkbench");

	ImVec2 position = ImGui::GetCursorScreenPos();
	position.x += (width - LogoSize - gap - textSize.x) * 0.5f;
	DrawLogo(drawList, position, LogoSize);

	const ImVec2 text(position.x + LogoSize + gap, position.y + (LogoSize - textSize.y) * 0.5f);
	drawList->AddText(text, Theme::Text, "Logic");
	drawList->AddText(ImVec2(text.x + firstWidth, text.y), Theme::Accent, "Workbench");
	ImGui::PopFont();
	ImGui::Dummy(ImVec2(width, LogoSize + 20.0f));
}

void Game::DrawSandboxButton(float width)
{
	const ImVec2 topLeft = ImGui::GetCursorScreenPos();
	if (ImGui::Button("##Sandbox", ImVec2(width, BigButtonHeight))) m_screen = Screen::Sandbox;

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	const ImVec2 center(topLeft.x + width * 0.5f, topLeft.y + BigButtonHeight * 0.5f);
	DrawCenteredText(drawList, ImVec2(center.x + 12.0f, center.y), 22.0f, Theme::Text, "Sandbox");
	const float left = center.x - 58.0f;
	drawList->AddTriangleFilled(ImVec2(left, center.y - 9.0f), ImVec2(left + 15.0f, center.y),
		ImVec2(left, center.y + 9.0f), Theme::Text);
}

void Game::DrawCard(size_t index, ImVec2 size)
{
	const Level& level = m_levels.at(index);
	const ImVec2 topLeft = ImGui::GetCursorScreenPos();
	const ImVec2 bottomRight = Add(topLeft, size);

	ImGui::PushID(static_cast<int>(index));
	if (ImGui::InvisibleButton("Card", size)) OpenLevel(index);
	const bool isHovered = ImGui::IsItemHovered();
	ImGui::PopID();

	ImDrawList* drawList = ImGui::GetWindowDrawList();
	drawList->AddRectFilled(topLeft, bottomRight, isHovered ? Theme::CardHovered : Theme::Card, Theme::Rounding);
	drawList->AddRect(topLeft, bottomRight, isHovered ? Theme::Accent : Theme::PanelBorder, Theme::Rounding, 1.5f);

	const float centerX = topLeft.x + size.x * 0.5f;
	DrawCenteredText(drawList, ImVec2(centerX, topLeft.y + 34.0f), 30.0f, Theme::Text, std::to_string(index + 1));
	DrawCenteredText(drawList, ImVec2(centerX, topLeft.y + 69.0f), 16.0f, Theme::Text, level.challenge.name);
	DrawStars(drawList, ImVec2(centerX, topLeft.y + 102.0f), 11.0f, level.bestStars);
}

void Game::DrawSandbox()
{
	DrawTopBar("Sandbox");
	m_sandbox.Draw();
}

void Game::DrawLevel(Level& level)
{
	DrawTopBar(level.challenge.name.c_str());

	ImGui::BeginChild("EditorArea", ImVec2(-PanelWidth - ImGui::GetStyle().ItemSpacing.x, 0));
	level.editor->Draw();
	ImGui::EndChild();

	ImGui::SameLine();
	DrawChallengePanel(level);
}

void Game::DrawTopBar(const char* title)
{
	ImGui::PushStyleColor(ImGuiCol_Button, Theme::Card);
	if (ImGui::Button("Back to menu")) m_screen = Screen::Menu;
	ImGui::PopStyleColor();

	const ImVec2 min = ImGui::GetItemRectMin();
	const ImVec2 max = ImGui::GetItemRectMax();
	ImGui::PushFont(nullptr, 20.0f);
	const float titleY = (min.y + max.y - ImGui::GetFontSize()) * 0.5f;
	ImGui::GetWindowDrawList()->AddText(ImVec2(max.x + 16.0f, titleY), Theme::Text, title);
	ImGui::PopFont();
}

void Game::DrawChallengePanel(Level& level)
{
	const Challenge& challenge = level.challenge;
	ImGui::PushStyleColor(ImGuiCol_ChildBg, Theme::Panel);
	ImGui::BeginChild("Challenge", ImVec2(0, 0), ImGuiChildFlags_Borders);
	ImGui::PopStyleColor();

	ImGui::SeparatorText("Goal");
	ImGui::TextWrapped("%s", challenge.description.c_str());

	ImGui::SeparatorText("Stars");
	const ImVec2 stars = ImGui::GetCursorScreenPos();
	const float width = ImGui::GetContentRegionAvail().x;
	DrawStars(ImGui::GetWindowDrawList(), ImVec2(stars.x + width * 0.5f, stars.y + 16.0f), 14.0f, level.bestStars);
	ImGui::Dummy(ImVec2(width, 34.0f));
	ImGui::Text("3 stars: %zu or fewer gates", challenge.three_star_gates);
	ImGui::Text("2 stars: %zu or fewer gates", challenge.two_star_gates);
	ImGui::Text("Gates placed: %zu", level.editor->GetGateCount());

	ImGui::Spacing();
	if (ImGui::Button("Check", ImVec2(-FLT_MIN, CheckButtonHeight))) CheckLevel(level);
	if (level.result && level.checkedChangeCount != level.editor->GetChangeCount()) level.result.reset();
	DrawResult(level);

	ImGui::SeparatorText("Truth table");
	DrawTruthTable(level);

	ImGui::EndChild();
}

void Game::DrawResult(const Level& level)
{
	if (!level.result) return;

	const bool passed = !level.result->mismatch;
	const std::string text = passed
		? "Solved with " + std::to_string(level.result->gate_count) + (level.result->gate_count == 1 ? " gate: " : " gates: ")
			+ std::to_string(level.result->stars) + (level.result->stars == 1 ? " star!" : " stars!")
		: DescribeMismatch(level.challenge, *level.result->mismatch);

	ImGui::PushStyleColor(ImGuiCol_Text, passed ? Theme::On : Theme::Error);
	ImGui::TextWrapped("%s", text.c_str());
	ImGui::PopStyleColor();

	if (passed && m_currentLevel + 1 < m_levels.size() && ImGui::Button("Next challenge", ImVec2(-FLT_MIN, 0)))
		OpenLevel(m_currentLevel + 1);
}

void Game::DrawTruthTable(const Level& level) const
{
	const Challenge& challenge = level.challenge;
	const int columnCount = static_cast<int>(challenge.inputs.size() + challenge.outputs.size());
	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoSavedSettings;
	const float rowHeight = ImGui::GetTextLineHeight() + ImGui::GetStyle().CellPadding.y * 2.0f;
	const float fullHeight = rowHeight * static_cast<float>(challenge.expected.size() + 1) + 2.0f;
	const float height = std::min(fullHeight, std::max(rowHeight * 3.0f, ImGui::GetContentRegionAvail().y));
	if (!ImGui::BeginTable("TruthTable", columnCount, flags, ImVec2(0.0f, height))) return;

	ImGui::TableSetupScrollFreeze(0, 1);
	for (const std::string& name : challenge.inputs) ImGui::TableSetupColumn(name.c_str());
	for (const std::string& name : challenge.outputs) ImGui::TableSetupColumn(name.c_str());
	ImGui::TableHeadersRow();

	for (size_t row = 0; row < challenge.expected.size(); ++row)
	{
		ImGui::TableNextRow();
		if (level.result && level.result->mismatch && level.result->mismatch->row == row)
			ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, Theme::ErrorRow);

		for (size_t i = 0; i < challenge.inputs.size(); ++i)
		{
			ImGui::TableNextColumn();
			ImGui::TextDisabled("%d", GetInputValue(challenge, row, i) ? 1 : 0);
		}
		for (const bool output : challenge.expected.at(row))
		{
			ImGui::TableNextColumn();
			ImGui::Text("%d", output ? 1 : 0);
		}
	}
	ImGui::EndTable();
}
