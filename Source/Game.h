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
	bool IsRunning() const;

private:
	MassSnake Mass;
	bool IsGameRunning = true;
	Renderer Renderer;
};
