#pragma once

#include "MassSnake.h"
#include "Renderer/Renderer.h"

class Game
{
public:
	
	void Run();
	void Initialize();
	void Update();
	void Render();
	void CleanUp();
	bool IsRunning();

private:
	SnakePool* Pool = nullptr;
	bool IsGameRunning = true;
	Renderer Renderer;
};
