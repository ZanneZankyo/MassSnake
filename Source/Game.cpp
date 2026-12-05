#include "Game.h"
#include "Engine/Time.h"

void Game::Run()
{
	Initialize();
	while (IsRunning())
	{
		Update();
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

bool Game::IsRunning()
{
	return IsGameRunning;
}
