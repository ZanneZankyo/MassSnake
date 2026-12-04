#pragma once

#include "EngineCore.h"
#include "Math/Vector.h"

enum SnakeStatus : uint8
{
	Chasing,
	Connected,
	Resetting,
};

class SnakePool
{
public:
	SnakePool(int snakeCount = 10000, int poolSizeX = 1000, int poolSizeY = 1000);
	~SnakePool();

	void Update(float deltaSeconds);
private:
	bool Initialize();
	void InitEntities();

private:

	// Snake properties
	Vector3f* SnakePositions = nullptr;
	Vector3f* SnakeDirections = nullptr;
	int* PrevIndices = nullptr;
	int* NextIndices = nullptr;
	SnakeStatus* Statuses = nullptr;

	// Pool properties
	int SnakeCount;
	int PoolSizeX;
	int PoolSizeY;
};

class MassSnake
{
public:
	void Initialize();
	void Update();
private:
	SnakePool* Pool;
};