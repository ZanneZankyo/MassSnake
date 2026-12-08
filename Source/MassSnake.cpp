#include "MassSnake.h"
#include "Math/Math.h"
#include "Engine/Memory.h"
#include "Engine/Time.h"

SnakePool::SnakePool(int snakeCount, int poolSizeX, int poolSizeY)
	: SnakeCount(snakeCount), PoolSizeX(poolSizeX), PoolSizeY(poolSizeY)
{
	Initialize();
}

SnakePool::~SnakePool()
{
	if (SnakePositions)
	{
		delete SnakePositions;
		SnakePositions = nullptr;
	}
	if (SnakeDirections)
	{
		delete SnakeDirections;
		SnakeDirections = nullptr;
	}
	if (PrevIndices)
	{
		delete PrevIndices;
		PrevIndices = nullptr;
	}
	if (NextIndices)
	{
		delete NextIndices;
		NextIndices = nullptr;
	}
	if (Statuses)
	{
		delete Statuses;
		Statuses = nullptr;
	}
}

bool SnakePool::Initialize()
{
	if (SnakeCount > 0 && PoolSizeX > 0 && PoolSizeY > 0)
	{
		InitEntities();
		return true;
	}
	return false;
}

void SnakePool::InitEntities()
{
	SnakePositions = new Vector3f[SnakeCount];
	for (int i = 0; i < SnakeCount; ++i)
	{
		SnakePositions[i].x = Math::RandomFloat(0.f, static_cast<float>(PoolSizeX));
		SnakePositions[i].y = Math::RandomFloat(0.f, static_cast<float>(PoolSizeY));
		SnakePositions[i].z = Math::RandomFloat(100.f, 200.f);
	}

	SnakeDirections = new Vector3f[SnakeCount];
	for (int i = 0; i < SnakeCount; ++i)
	{
		float initialDegree = Math::RandomFloat(0, 360);
		SnakeDirections[i].x = Math::CosDegree(initialDegree);
		SnakeDirections[i].y = Math::SinDegree(initialDegree);
		SnakeDirections[i].z = 0.f;
	}

	PrevIndices = new int[SnakeCount];
	for (int i = 0; i < SnakeCount; ++i)
	{
		PrevIndices[i] = INDEX_NONE;
	}

	NextIndices = new int[SnakeCount];
	for (int i = 0; i < SnakeCount; ++i)
	{
		NextIndices[i] = INDEX_NONE;
	}

	Statuses = new SnakeStatus[SnakeCount];
	Memory::MemSet(Statuses, SnakeStatus::Chasing, SnakeCount);
}

void MassSnake::Initialize()
{
	Pool = new SnakePool();
	Time::Initialize();
}

void MassSnake::Update()
{
	Time::Update();
}
