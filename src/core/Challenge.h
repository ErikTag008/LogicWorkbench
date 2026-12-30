#pragma once
#include "Circuit.h"
#include "ComponentType.h"
#include "TruthTable.h"
#include <optional>
#include <string>
#include <vector>

struct Challenge
{
	std::string name;
	std::string description;
	std::vector<std::string> inputs;
	std::vector<std::string> outputs;
	std::vector<std::vector<bool>> expected;
	std::vector<ComponentType> allowed_gates;
	size_t three_star_gates = 0;
	size_t two_star_gates = 0;
};

struct ChallengeResult
{
	std::optional<Mismatch> mismatch;
	size_t gate_count = 0;
	int stars = 0;
};

const std::vector<Challenge>& GetChallenges();
size_t CountGates(const Circuit& circuit);

// Leaves the switches on the failing row, or on the last row if everything matched.
ChallengeResult CheckChallenge(const Challenge& challenge, Circuit& circuit,
	const std::vector<Switch*>& inputs, const std::vector<LED*>& outputs);
