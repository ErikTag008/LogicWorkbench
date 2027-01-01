#include "SaveData.h"
#include "core/Gates.h"
#include "core/Switch.h"
#include <nlohmann/json.hpp>
#include <array>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>
#include <utility>

using nlohmann::json;

namespace
{
	constexpr int SaveVersion = 1;

	// Names instead of enum numbers, so reordering ComponentType doesn't break old saves.
	const std::array<std::pair<ComponentType, const char*>, 7> TypeNames
	{{
		{ ComponentType::Switch, "switch" },
		{ ComponentType::LED, "led" },
		{ ComponentType::AND, "and" },
		{ ComponentType::NOT, "not" },
		{ ComponentType::OR, "or" },
		{ ComponentType::XOR, "xor" },
		{ ComponentType::NAND, "nand" }
	}};

	std::string GetSavedName(ComponentType type)
	{
		for (const auto& [known, name] : TypeNames)
		{
			if (known == type) return name;
		}
		throw std::logic_error("Save: component type has no name");
	}

	ComponentType ParseType(const std::string& text)
	{
		for (const auto& [type, name] : TypeNames)
		{
			if (text == name) return type;
		}
		throw std::runtime_error("Save: unknown component type " + text);
	}

	json CircuitToJson(const SavedCircuit& circuit)
	{
		json components = json::array();
		for (const SavedComponent& component : circuit.components)
		{
			components.push_back({
				{ "type", GetSavedName(component.type) },
				{ "inputs", component.inputCount },
				{ "x", component.x },
				{ "y", component.y },
				{ "on", component.isOn }
			});
		}

		json wires = json::array();
		for (const Wire& wire : circuit.wires)
		{
			wires.push_back({
				{ "from", wire.from_component_index },
				{ "fromPin", wire.from_component_pin_index },
				{ "to", wire.to_component_index },
				{ "toPin", wire.to_component_pin_index }
			});
		}
		return json{ { "components", components }, { "wires", wires } };
	}

	SavedCircuit CircuitFromJson(const json& source)
	{
		SavedCircuit circuit;
		for (const json& item : source.at("components"))
		{
			SavedComponent component;
			component.type = ParseType(item.at("type").get<std::string>());
			component.inputCount = item.at("inputs").get<size_t>();
			component.x = item.at("x").get<float>();
			component.y = item.at("y").get<float>();
			component.isOn = item.at("on").get<bool>();
			circuit.components.push_back(component);
		}
		for (const json& item : source.at("wires"))
		{
			circuit.wires.push_back(Wire{
				item.at("from").get<size_t>(), item.at("fromPin").get<size_t>(),
				item.at("to").get<size_t>(), item.at("toPin").get<size_t>() });
		}
		return circuit;
	}

	void CheckVersion(const json& root)
	{
		if (root.at("version").get<int>() != SaveVersion) throw std::runtime_error("Save: unknown version");
	}

	std::string ReadTextFile(const std::filesystem::path& path)
	{
		std::ifstream file(path);
		if (!file) throw std::runtime_error("Save: could not open the file");
		std::ostringstream text;
		text << file.rdbuf();
		return text.str();
	}

	bool WriteTextFile(const std::filesystem::path& path, const std::string& text)
	{
		// Write a second file and swap it in, so a crash halfway can't destroy the old save.
		std::filesystem::path temporary = path;
		temporary += ".tmp";
		{
			std::ofstream file(temporary);
			file << text;
			file.close();
			if (!file) return false;
		}
		std::error_code error;
		std::filesystem::rename(temporary, path, error);
		return !error;
	}
}

std::vector<Wire> GetRenumberedWires(const Circuit& circuit)
{
	std::vector<size_t> newIndex(circuit.GetSlotCount(), 0);
	size_t next = 0;
	for (size_t i = 0; i < circuit.GetSlotCount(); ++i)
	{
		if (circuit.HasComponent(i)) newIndex.at(i) = next++;
	}

	std::vector<Wire> wires = circuit.GetWires();
	for (Wire& wire : wires)
	{
		wire.from_component_index = newIndex.at(wire.from_component_index);
		wire.to_component_index = newIndex.at(wire.to_component_index);
	}
	return wires;
}

Circuit BuildCircuit(const SavedCircuit& saved)
{
	Circuit circuit;
	for (const SavedComponent& item : saved.components)
	{
		if (!std::isfinite(item.x) || !std::isfinite(item.y)) throw std::runtime_error("Save: bad position");

		// Checked before creating it, so a damaged file can't ask for a gate with a billion inputs.
		if (item.inputCount > MultiInputGate::MaxInputs) throw std::runtime_error("Save: too many inputs");
		std::unique_ptr<Component> component = CreateComponent(item.type, item.inputCount);
		const bool isMultiInput = dynamic_cast<MultiInputGate*>(component.get()) != nullptr;
		if (component->GetInputCount() != item.inputCount || (isMultiInput && item.inputCount < MultiInputGate::MinInputs))
			throw std::runtime_error("Save: wrong number of inputs");

		if (Switch* input = dynamic_cast<Switch*>(component.get())) input->Set(item.isOn);
		circuit.AddComponent(std::move(component));
	}
	for (const Wire& wire : saved.wires)
	{
		if (!circuit.Connect(wire)) throw std::runtime_error("Save: a wire does not fit");
	}
	circuit.Eval();
	return circuit;
}

std::string WriteSave(const SaveData& data)
{
	json levels = json::array();
	for (const SavedLevel& level : data.levels)
	{
		json item{ { "name", level.name }, { "stars", level.stars } };
		if (level.circuit) item["circuit"] = CircuitToJson(*level.circuit);
		levels.push_back(item);
	}
	const json root{ { "version", SaveVersion }, { "sandbox", CircuitToJson(data.sandbox) }, { "levels", levels } };
	return root.dump(2);
}

SaveData ParseSave(const std::string& text)
{
	const json root = json::parse(text);
	CheckVersion(root);

	SaveData data;
	data.sandbox = CircuitFromJson(root.at("sandbox"));
	for (const json& item : root.at("levels"))
	{
		SavedLevel level;
		level.name = item.at("name").get<std::string>();
		level.stars = item.at("stars").get<int>();
		if (level.stars < 0 || level.stars > 3) throw std::runtime_error("Save: bad star count");
		if (item.contains("circuit")) level.circuit = CircuitFromJson(item.at("circuit"));
		data.levels.push_back(level);
	}
	return data;
}

SaveData ReadSaveFile(const std::filesystem::path& path)
{
	return ParseSave(ReadTextFile(path));
}

SavedCircuit ReadCircuitFile(const std::filesystem::path& path)
{
	const json root = json::parse(ReadTextFile(path));
	CheckVersion(root);
	return CircuitFromJson(root.at("circuit"));
}

bool WriteSaveFile(const std::filesystem::path& path, const SaveData& data)
{
	return WriteTextFile(path, WriteSave(data));
}

bool WriteCircuitFile(const std::filesystem::path& path, const SavedCircuit& circuit)
{
	const json root{ { "version", SaveVersion }, { "circuit", CircuitToJson(circuit) } };
	return WriteTextFile(path, root.dump(2));
}
