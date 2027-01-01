#pragma once
#include <SDL3/SDL.h>
#include <filesystem>
#include <functional>
#include <string>

enum class FileType { Circuit, Verilog };

using FileChosen = std::function<void(const std::filesystem::path&)>;

// These return immediately. onChosen runs later on the main thread, and never runs if the user cancels.
void ShowSaveDialog(SDL_Window* window, FileType type, const char* defaultName, FileChosen onChosen);
void ShowOpenDialog(SDL_Window* window, FileChosen onChosen);

// SDL and ImGui use UTF-8, but on Windows a path made from plain char uses the system code page.
std::filesystem::path PathFromUtf8(const char* text);
std::string PathToUtf8(const std::filesystem::path& path);
