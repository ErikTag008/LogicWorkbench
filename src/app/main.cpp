#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_sdlrenderer3.h>
#include <iostream>
#include "Editor.h"

int main(int, char*[])
{
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		std::cerr << "SDL_Init failed: " << SDL_GetError() << '\n';
		return 1;
	}

	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	if (!SDL_CreateWindowAndRenderer("LogicWorkbench", 1280, 720, SDL_WINDOW_RESIZABLE, &window, &renderer))
	{
		std::cerr << "Creating the window failed: " << SDL_GetError() << '\n';
		SDL_Quit();
		return 1;
	}
	SDL_SetRenderVSync(renderer, 1);  // draw at the monitor's refresh rate, not as fast as possible

	ImGui::CreateContext();
	ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
	ImGui_ImplSDLRenderer3_Init(renderer);

	Editor editor;
	bool running = true;
	while (running)
	{
		// 1. Input: pass everything that happened since the last frame to ImGui.
		SDL_Event event;
		while (SDL_PollEvent(&event))
		{
			ImGui_ImplSDL3_ProcessEvent(&event);
			if (event.type == SDL_EVENT_QUIT) running = false;
		}

		// 2. UI: describe what should be on screen this frame.
		ImGui_ImplSDLRenderer3_NewFrame();
		ImGui_ImplSDL3_NewFrame();
		ImGui::NewFrame();

		editor.Draw();

		// 3. Draw: clear the window, draw the UI, show the result.
		ImGui::Render();
		SDL_SetRenderDrawColor(renderer, 30, 30, 35, 255);
		SDL_RenderClear(renderer);
		ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
		SDL_RenderPresent(renderer);
	}

	// Clean up in the opposite order of creation.
	ImGui_ImplSDLRenderer3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
