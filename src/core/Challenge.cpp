#include "Challenge.h"

const std::vector<Challenge>& GetChallenges()
{
	using enum ComponentType;
	static const std::vector<ComponentType> all_gates{ AND, OR, NOT, XOR, NAND };

	// Every three_star_gates value is the true minimum, found with a brute-force search.
	static const std::vector<Challenge> challenges
	{
		{
			"NOT from NAND",
			"Every gate can be built from NAND gates alone. Start with the simplest: "
			"the output is on only when the input is off.",
			{ "A" }, { "Out" },
			{ { 1 }, { 0 } },
			{ NAND }, 1, 2
		},
		{
			"AND from NAND",
			"The output is on only when both inputs are on.",
			{ "A", "B" }, { "Out" },
			{ { 0 }, { 0 }, { 0 }, { 1 } },
			{ NAND }, 2, 3
		},
		{
			"OR from NAND",
			"The output is on when at least one input is on.",
			{ "A", "B" }, { "Out" },
			{ { 0 }, { 1 }, { 1 }, { 1 } },
			{ NAND }, 3, 4
		},
		{
			"XOR from NAND",
			"The output is on when the inputs are different.",
			{ "A", "B" }, { "Out" },
			{ { 0 }, { 1 }, { 1 }, { 0 } },
			{ NAND }, 4, 5
		},
		{
			"Half adder",
			"Add two bits. Sum is the right digit of the result and Carry is the left one: 1 + 1 = 10.",
			{ "A", "B" }, { "Carry", "Sum" },
			{ { 0, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 } },
			all_gates, 2, 4
		},
		{
			"Multiplexer",
			"Choose between two inputs. The output copies A when Sel is off, and B when Sel is on.",
			{ "Sel", "A", "B" }, { "Out" },
			{ { 0 }, { 0 }, { 1 }, { 1 }, { 0 }, { 1 }, { 0 }, { 1 } },
			{ AND, OR, NOT }, 4, 5
		},
		{
			"Full adder",
			"Add three bits. This is a half adder that also accepts a carry from the previous digit.",
			{ "A", "B", "Cin" }, { "Cout", "Sum" },
			{ { 0, 0 }, { 0, 1 }, { 0, 1 }, { 1, 0 }, { 0, 1 }, { 1, 0 }, { 1, 0 }, { 1, 1 } },
			all_gates, 4, 6
		},
		{
			"2-bit adder",
			"Add two 2-bit numbers: A1 A0 + B1 B0 = S2 S1 S0. For example, 11 + 01 = 100.",
			{ "A1", "A0", "B1", "B0" }, { "S2", "S1", "S0" },
			{
				{ 0, 0, 0 }, { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 1 },
				{ 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 1 }, { 1, 0, 0 },
				{ 0, 1, 0 }, { 0, 1, 1 }, { 1, 0, 0 }, { 1, 0, 1 },
				{ 0, 1, 1 }, { 1, 0, 0 }, { 1, 0, 1 }, { 1, 1, 0 }
			},
			all_gates, 6, 8
		},
	};
	return challenges;
}

size_t CountGates(const Circuit& circuit)
{
	size_t count = 0;
	for (size_t i = 0; i < circuit.GetSlotCount(); ++i)
	{
		if (!circuit.HasComponent(i)) continue;

		// Switches have no inputs and LEDs have no outputs, so only gates have both.
		const Component& component = circuit.GetComponent(i);
		if (component.GetInputCount() > 0 && component.GetOutputCount() > 0) ++count;
	}
	return count;
}

ChallengeResult CheckChallenge(const Challenge& challenge, Circuit& circuit,
	const std::vector<Switch*>& inputs, const std::vector<LED*>& outputs)
{
	ChallengeResult result;
	result.mismatch = CheckTruthTable(circuit, inputs, outputs, challenge.expected);
	result.gate_count = CountGates(circuit);
	if (result.mismatch) return result;

	if (result.gate_count <= challenge.three_star_gates) result.stars = 3;
	else if (result.gate_count <= challenge.two_star_gates) result.stars = 2;
	else result.stars = 1;
	return result;
}
