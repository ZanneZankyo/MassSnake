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
	void CheckInput();

private:
	MassSnake Mass;
	
	Renderer Renderer;
	bool IsGameRunning = true;
};
