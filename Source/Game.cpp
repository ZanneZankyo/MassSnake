#include "Game.h"

#include <iomanip>

#include "Engine/Event.h"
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
	Mass.Initialize();
	
	Time::Initialize();
}

void Game::Update()
{
	float deltaSeconds = Time::Update();
	EventSystem::Update(deltaSeconds);
	
	Mass.Update(deltaSeconds);
	
	ParticleSystem::Update(deltaSeconds);
	std::cout << std::fixed << std::setprecision(2) << "Prev FrameTime:" << deltaSeconds * 1000.f << "ms,";
	std::cout << "FPS:" << 1.f / deltaSeconds << std::endl;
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
