#pragma once
#include "core/Circuit.h"
#include "core/ComponentType.h"
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

struct SavedComponent
{
	ComponentType type = ComponentType::Switch;
	size_t inputCount = 0;
	float x = 0.0f;
	float y = 0.0f;
	bool isOn = false;
};

struct SavedCircuit
{
	std::vector<SavedComponent> components;
	std::vector<Wire> wires;
};

struct SavedLevel
{
	std::string name;
	int stars = 0;
	std::optional<SavedCircuit> circuit;
};

struct SaveData
{
	SavedCircuit sandbox;
	std::vector<SavedLevel> levels;
};

// Deleted components leave empty slots in a circuit. The returned wires count only the slots in use.
std::vector<Wire> GetRenumberedWires(const Circuit& circuit);

// These throw std::exception if the data is not valid.
Circuit BuildCircuit(const SavedCircuit& saved);
SaveData ParseSave(const std::string& text);
SaveData ReadSaveFile(const std::filesystem::path& path);
SavedCircuit ReadCircuitFile(const std::filesystem::path& path);

std::string WriteSave(const SaveData& data);
bool WriteTextFile(const std::filesystem::path& path, const std::string& text);
bool WriteSaveFile(const std::filesystem::path& path, const SaveData& data);
bool WriteCircuitFile(const std::filesystem::path& path, const SavedCircuit& circuit);
