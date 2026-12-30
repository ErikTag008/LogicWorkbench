#include "MoveCommand.h"
#include <utility>

MoveCommand::MoveCommand(std::vector<Node>& nodes, std::vector<NodePosition> before, std::vector<NodePosition> after)
	: m_nodes(nodes), m_before(std::move(before)), m_after(std::move(after)) {}

bool MoveCommand::Execute()
{
	bool moved = false;
	for (size_t i = 0; i < m_before.size(); ++i)
	{
		const ImVec2 before = m_before.at(i).position;
		const ImVec2 after = m_after.at(i).position;
		if (before.x != after.x || before.y != after.y) moved = true;
	}
	if (moved) Apply(m_after);
	return moved;
}

void MoveCommand::Undo()
{
	Apply(m_before);
}

void MoveCommand::Apply(const std::vector<NodePosition>& positions)
{
	for (const NodePosition& p : positions) m_nodes.at(p.node).position = p.position;
}
