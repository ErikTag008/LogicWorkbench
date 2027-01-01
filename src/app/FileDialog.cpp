#include "FileDialog.h"
#include <iostream>
#include <memory>
#include <utility>

namespace
{
	const SDL_DialogFileFilter Filters[]{ { "LogicWorkbench circuit", "json" }, { "All files", "*" } };
	constexpr int FilterCount = 2;

	struct Request
	{
		FileChosen onChosen;
		std::filesystem::path path;
	};

	void SDLCALL FinishOnMainThread(void* userdata)
	{
		const std::unique_ptr<Request> request(static_cast<Request*>(userdata));
		request->onChosen(request->path);
	}

	// On Windows SDL calls this from the dialog's own thread, so it must not touch the circuit.
	void SDLCALL OnDialogClosed(void* userdata, const char* const* files, int)
	{
		std::unique_ptr<Request> request(static_cast<Request*>(userdata));
		if (files == nullptr)
		{
			std::cerr << "File dialog failed: " << SDL_GetError() << '\n';
			return;
		}
		if (files[0] == nullptr) return;

		request->path = PathFromUtf8(files[0]);
		if (SDL_RunOnMainThread(FinishOnMainThread, request.get(), false)) request.release();
		else std::cerr << "File dialog failed: " << SDL_GetError() << '\n';
	}
}

void ShowSaveDialog(SDL_Window* window, const char* defaultName, FileChosen onChosen)
{
	auto request = std::make_unique<Request>(Request{ std::move(onChosen), {} });
	SDL_ShowSaveFileDialog(OnDialogClosed, request.release(), window, Filters, FilterCount, defaultName);
}

void ShowOpenDialog(SDL_Window* window, FileChosen onChosen)
{
	auto request = std::make_unique<Request>(Request{ std::move(onChosen), {} });
	SDL_ShowOpenFileDialog(OnDialogClosed, request.release(), window, Filters, FilterCount, nullptr, false);
}

std::filesystem::path PathFromUtf8(const char* text)
{
	return std::filesystem::path(reinterpret_cast<const char8_t*>(text));
}

std::string PathToUtf8(const std::filesystem::path& path)
{
	const std::u8string text = path.u8string();
	return std::string(text.begin(), text.end());
}
