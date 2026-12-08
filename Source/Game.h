#pragma once

#include "FirstTriangle.h"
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
	bool IsRunning() const;

private:
	SnakePool* Pool = nullptr;
	bool IsGameRunning = true;
	FirstTriangle Triangle;
	Renderer Renderer;
};
