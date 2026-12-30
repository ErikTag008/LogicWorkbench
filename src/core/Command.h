#pragma once
#include <memory>
#include <vector>

class Command
{
public:
	virtual bool Execute() = 0;
	virtual void Undo() = 0;
	virtual ~Command() = default;
};

class CommandGroup : public Command
{
private:
	std::vector<std::unique_ptr<Command>> m_commands;
public:
	void Add(std::unique_ptr<Command> command);
	bool Execute() override;
	void Undo() override;
};

class CommandHistory
{
private:
	std::vector<std::unique_ptr<Command>> m_undo;
	std::vector<std::unique_ptr<Command>> m_redo;
	size_t m_changeCount = 0;
public:
	bool Run(std::unique_ptr<Command> command);
	bool Undo();
	bool Redo();
	bool CanUndo() const;
	bool CanRedo() const;
	size_t GetChangeCount() const;
};
