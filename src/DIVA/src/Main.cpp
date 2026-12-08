#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL_main.h>
#include "GameInstance.h"
#include "GameContext.h"
#include "Definitions.h"
#include "Settings.h"
#include <Common/Logging/Logging.h>
#include <IO/FileSystem/FileSystem.h>

using namespace Starshine;
using namespace DIVA;

#ifndef SDL_MAIN_USE_CALLBACKS
extern "C"
{
	int SDL_main(int argc, char* argv[])
	{
		GameInstance game;

		if (game.Initialize(false))
		{
			if (!IO::FileSystem::GetInstance()->AddSearchPath("diva"))
				return 1;

			if (!GameContext::CreateInstance())
				return 1;

			if (!SettingsData.LoadFromFile())
				SettingsData.SetDefaultValues();

			auto window = game.GetWindow();
			window->SetTitle("Even More Cursed DIVA");
			window->SetMode(SettingsData.Window.Mode);
			window->SetPosition(SettingsData.Window.Position);
			window->SetSize(SettingsData.Window.Size);

			if (!game.SetState(GetStatePointer(StateID::ChartSelect))) { return 1; }

			game.EnterLoop();

			SettingsData.Window.Mode = window->GetMode();
			SettingsData.Window.Position = window->GetPosition();
			SettingsData.Window.Size = window->GetSize();
			SettingsData.SaveToFile();

			GameContext::GetInstance()->Unload();
			game.Destroy();
			return 0;
		}

		return 1;
	}
}
#else
GameInstance game{};

SDL_AppResult SDL_AppInit(void** appstate, int argc, char** argv)
{
	if (game.Initialize(false))
	{
		if (!IO::FileSystem::GetInstance()->AddSearchPath("diva"))
			return SDL_APP_FAILURE;

		if (!GameContext::CreateInstance())
			return SDL_APP_FAILURE;

		if (!SettingsData.LoadFromFile())
			SettingsData.SetDefaultValues();

		auto window = game.GetWindow();
		window->SetTitle("Even More Cursed DIVA");
		window->SetMode(SettingsData.Window.Mode);
		window->SetPosition(SettingsData.Window.Position);
		window->SetSize(SettingsData.Window.Size);

		if (!game.SetState(GetStatePointer(StateID::ChartSelect))) { return SDL_APP_FAILURE; }
		return SDL_APP_CONTINUE;
	}
	return SDL_APP_FAILURE;
}

SDL_AppResult SDL_AppIterate(void* appstate)
{
	return game.Iterate();
}

SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
	return game.HandleSDLEvent(event);
}

void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
	auto window = game.GetWindow();
	SettingsData.Window.Mode = window->GetMode();
	SettingsData.Window.Position = window->GetPosition();
	SettingsData.Window.Size = window->GetSize();
	SettingsData.SaveToFile();

	GameContext::GetInstance()->Unload();
	game.Destroy();
}
#endif
