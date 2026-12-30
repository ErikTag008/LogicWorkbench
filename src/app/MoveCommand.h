#pragma once
#include "Node.h"
#include "core/Command.h"
#include <vector>

struct NodePosition
{
	size_t node = 0;
	ImVec2 position;
};

class MoveCommand : public Command
{
private:
	std::vector<Node>& m_nodes;
	std::vector<NodePosition> m_before;
	std::vector<NodePosition> m_after;
	void Apply(const std::vector<NodePosition>& positions);
public:
	MoveCommand(std::vector<Node>& nodes, std::vector<NodePosition> before, std::vector<NodePosition> after);
	bool Execute() override;
	void Undo() override;
};
