#include "TruthTable.h"
#include <stdexcept>

std::optional<Mismatch> CheckTruthTable(Circuit& circuit, const std::vector<Switch*>& inputs, const std::vector<LED*>& outputs,
	const std::vector<std::vector<bool>>& expected)
{
	if (expected.size() != size_t{1} << inputs.size())
		throw std::invalid_argument("CheckTruthTable: Wrong number of rows");
	for (const auto& expected_row : expected)
	{
		if (expected_row.size() != outputs.size())
			throw std::invalid_argument("CheckTruthTable: Wrong number of outputs in a row");
	}

	for (size_t row = 0; row < expected.size(); ++row)
	{
		for (size_t i = 0; i < inputs.size(); ++i)
		{
			size_t shift = inputs.size() - 1 - i;
			bool state = ((row >> shift) & 1) != 0;
			inputs.at(i)->Set(state);
		}

		circuit.Eval();

		for (size_t i = 0; i < outputs.size(); ++i)
		{
			if (expected[row][i] != outputs[i]->IsLit()) return Mismatch{row, i};
		}
	}
	return std::nullopt;
}
