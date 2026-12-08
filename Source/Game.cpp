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
	Pool = new SnakePool();
	Time::Initialize();
}

void Game::Update()
{
	Time::Update();
}

void Game::Render()
{
	Triangle.Render();
	Renderer.Render();
}

bool Game::IsRunning() const
{
	return IsGameRunning && Application::GetInstance()->IsOpen();
}
