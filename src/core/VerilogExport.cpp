#include "VerilogExport.h"
#include <format>
#include <vector>
#include <stdexcept>
namespace
{
	std::string SlotIndexToSignalName(const Circuit& circuit, size_t index)
	{
		const auto& component = circuit.GetComponent(index);
		if (component.GetInputCount() == 0)
			return std::format("in{}", index);
		else if (component.GetOutputCount() == 0)
			return std::format("out{}", index);
		else
			return std::format("w{}", index);
	}

	std::string GetDrivingSignal(const Circuit& circuit, size_t index, size_t input_pin)
	{
		for (const auto& wire : circuit.GetWires())
		{
			if (wire.to_component_index == index && wire.to_component_pin_index == input_pin)
			{
				return SlotIndexToSignalName(circuit, wire.from_component_index);
			}
		}
		return "1'b0";
	}

	std::string GetOperator(const std::string& gateName)
	{
		if (gateName == "And") return " & ";
		if (gateName == "Or") return " | ";
		if (gateName == "Xor") return " ^ ";
		if (gateName == "Nand") return " & ";
		if (gateName == "Not") return "";
		throw std::invalid_argument("GetOperator: Unknown gate " + gateName);
	}

	std::string GetGateExpression(const Circuit& circuit, size_t index)
	{
		const auto& component = circuit.GetComponent(index);
		const auto name = component.GetName();
		std::string expression;
		for (size_t i = 0; i < component.GetInputCount(); ++i)
		{
			expression += GetDrivingSignal(circuit, index, i);
			if (i + 1 < component.GetInputCount())
				expression += GetOperator(name);
		}
		if (name == "Nand" || name == "Not")
		{
			return "~(" + expression + ")";
		}
		return expression;
	}

}

std::string ConvertToVerilog(const Circuit& circuit, const std::string& moduleName)
{
	std::string code = std::format("module {}(\n", moduleName);
	std::vector<std::string> parameterDeclarations;
	std::vector<std::string> wireDeclarations;
	std::vector<std::string> assignLines;
	for (size_t i = 0; i < circuit.GetSlotCount(); ++i)
	{
		if (circuit.HasComponent(i))
		{
			const auto& component = circuit.GetComponent(i);
			const auto signalName = SlotIndexToSignalName(circuit, i);
			if (component.GetInputCount() == 0)
				parameterDeclarations.push_back(std::format("input {}", signalName));
			else if (component.GetOutputCount() == 0)
			{
				parameterDeclarations.push_back(std::format("output {}", signalName));
				assignLines.push_back(std::format("assign {} = {}", signalName, GetDrivingSignal(circuit, i, 0)));
			}
			else
			{
				wireDeclarations.push_back(std::format("wire {}", signalName));
				assignLines.push_back(std::format("assign {} = {}", signalName, GetGateExpression(circuit, i)));
			}
		}
	}
	for (size_t i = 0; i < parameterDeclarations.size(); ++i)
	{
		code += "\t" + parameterDeclarations[i];
		if (i + 1 < parameterDeclarations.size()) code += ",";
		code += "\n";
	}
	code += ");\n";
	for (const auto& decl : wireDeclarations)
	{
		code += "\t" + decl + ";\n";
	}
	for (const auto& line : assignLines)
	{
		code += "\t" + line + ";\n";
	}
	code += "endmodule\n";
	return code;
}
