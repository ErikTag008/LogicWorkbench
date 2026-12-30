#include "Command.h"
#include <stdexcept>
#include <utility>

void CommandGroup::Add(std::unique_ptr<Command> command)
{
	if (command == nullptr) throw std::invalid_argument("CommandGroup: Command was null");
	m_commands.push_back(std::move(command));
}

bool CommandGroup::Execute()
{
	for (size_t i = 0; i < m_commands.size(); ++i)
	{
		if (m_commands.at(i)->Execute()) continue;

		while (i-- > 0) m_commands.at(i)->Undo();
		return false;
	}
	return !m_commands.empty();
}

void CommandGroup::Undo()
{
	for (size_t i = m_commands.size(); i-- > 0; ) m_commands.at(i)->Undo();
}

bool CommandHistory::Run(std::unique_ptr<Command> command)
{
	if (command == nullptr) throw std::invalid_argument("CommandHistory: Command was null");
	if (!command->Execute()) return false;

	m_undo.push_back(std::move(command));
	m_redo.clear();
	++m_changeCount;
	return true;
}

bool CommandHistory::Undo()
{
	if (!CanUndo()) return false;
	m_undo.back()->Undo();
	m_redo.push_back(std::move(m_undo.back()));
	m_undo.pop_back();
	++m_changeCount;
	return true;
}

bool CommandHistory::Redo()
{
	if (!CanRedo()) return false;
	m_redo.back()->Execute();
	m_undo.push_back(std::move(m_redo.back()));
	m_redo.pop_back();
	++m_changeCount;
	return true;
}

bool CommandHistory::CanUndo() const
{
	return !m_undo.empty();
}

bool CommandHistory::CanRedo() const
{
	return !m_redo.empty();
}

size_t CommandHistory::GetChangeCount() const
{
	return m_changeCount;
}
