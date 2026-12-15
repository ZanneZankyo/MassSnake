#include "Game.h"

#include <iomanip>

#include "Engine/Config.h"
#include "Engine/Event.h"
#include "Engine/Input.h"
#include "Engine/Time.h"
#include "Platform/Application.h"
#include "Renderer/Particle.h"
#include "Renderer/Renderer.h"

void Game::Run()
{
	Initialize();
	while (IsRunning())
	{
		Application* app = Application::GetInstance();
		app->RunMessagePump();
		if (app->IsOpen())
		{
			Update();
			Render();
		}
	}
}

void Game::Initialize()
{
	Config::SystemStartup("Configs/Game/MassSnake.ini");
	
	Mass.Initialize();
	
	Time::Initialize();
	
	Input::SetCursorPosition(Input::GetScreenCenter());
	Input::ShowMouseCursor(false);
	Input::RegisterOnGainFocusCallback([]()
	{
		Input::ShowMouseCursor(false);
		Input::SetCursorPosition(Input::GetScreenCenter());
	});
	Input::RegisterOnLostFocusCallback([]()
	{
		Input::ShowMouseCursor(true);
	});
}

void Game::Update()
{
	float deltaSeconds = Time::Update();
	EventSystem::Update(deltaSeconds);
	Input::BeginFrame();
	// Begin Frame
	
	CheckInput();
	
	Mass.Update(deltaSeconds);
	ParticleSystem::Update(deltaSeconds);
	
	// End Frame
	Input::EndFrame();
	
#if 1
	std::cout << std::fixed << std::setprecision(2) << "Prev FrameTime:" << deltaSeconds * 1000.f << "ms,";
	std::cout << "FPS:" << 1.f / deltaSeconds << std::endl;
#endif
}

void Game::Render()
{
	Mass.Render();
	
	ParticleSystem::Render();
	Renderer.Render();
}

void Game::CleanUp()
{
}

bool Game::IsRunning() const
{
	return IsGameRunning && Application::GetInstance()->IsOpen();
}

void Game::CheckInput()
{
	if (Input::IsFocused())
	{
		if (Input::WasKeyJustPressed(KeyCode::Escape))
		{
			IsGameRunning = false;
		}
	
		Application* app = Application::GetInstance();
		if (Input::IsKeyDown(KeyCode::Alt))
		{
			app->ShowCursor();
		}
		if (Input::WasKeyJustReleased(KeyCode::Alt))
		{
			app->HideCursor();
			Input::SetCursorPosition(Input::GetScreenCenter());
		}
	}
}
