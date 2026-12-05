#pragma once

#include "MassSnake.h"

class Game
{
public:
	void Run();
	void Initialize();
	void Update();
	void CleanUp();
	bool IsRunning();

private:
	SnakePool* Pool = nullptr;
	bool IsGameRunning = true;
};