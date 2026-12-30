#pragma once
#include "Editor.h"
#include "core/Challenge.h"
#include <memory>
#include <optional>
#include <vector>

class Game
{
private:
	struct Level
	{
		const Challenge& challenge;
		std::unique_ptr<Editor> editor;
		std::optional<ChallengeResult> result;
		size_t checkedChangeCount = 0;
		int bestStars = 0;
	};

	enum class Screen { Menu, Sandbox, Challenge };

	Screen m_screen = Screen::Menu;
	std::vector<Level> m_levels;
	size_t m_currentLevel = 0;
	Editor m_sandbox;

	void OpenLevel(size_t index);
	void CheckLevel(Level& level);

	void DrawMenu();
	void DrawTitle(float width);
	void DrawSandboxButton(float width);
	void DrawCard(size_t index, ImVec2 size);
	void DrawSandbox();
	void DrawLevel(Level& level);
	void DrawTopBar(const char* title);
	void DrawChallengePanel(Level& level);
	void DrawResult(const Level& level);
	void DrawTruthTable(const Level& level) const;
public:
	Game();
	void Draw();
};
