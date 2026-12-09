#include "Game.h"
#include "Engine/Time.h"
#include "Platform/Application.h"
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
	Mass.Initialize();
	
	Time::Initialize();
}

void Game::Update()
{
	Time::Update();
	Mass.Update(Time::GetDeltaSeconds());
}

void Game::Render()
{
	Mass.Render();
	
	Renderer.Render();
}

void Game::CleanUp()
{
}

bool Game::IsRunning() const
{
	return IsGameRunning && Application::GetInstance()->IsOpen();
}
