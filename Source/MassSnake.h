#pragma once

#include <vector>

#include "EngineCore.h"
#include "Math/Vector.h"
#include "Renderer/InstancedPrimitive.h"

enum class SnakeStatus : uint8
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
	void Render();
	
	bool IsValidGridPosition(const Vector2i& gridPosition) const;
	Vector2i GetGridCoords(const Vector3f& position) const;
	int GetCellIndex(const Vector2i& gridCoords) const;
	int GetCellIndex(const Vector3f& position) const;
	int GetSnakeHeadIndex(int snakeIndex);
	bool IsSameSnake(const int snakeIndexA, const int snakeIndexB);
private:
	void Initialize();
	void InitEntities();
	void InitGrids();
	void InitReneringResources();
	void RebuildGrids();
	void RetargetSnakes();
	void MoveSnakes(float deltaSeconds);
	void UpdateRenderingResources();
private:

	// Snake properties
	std::vector<Vector3f> SnakePositions;
	std::vector<Vector3f> SnakeDirections;
	std::vector<int> PrevIndices;
	std::vector<int> NextIndices;
	std::vector<int> HeadIndices; // INDEX_NONE means this entity is its own head.
	std::vector<SnakeStatus> SnakeStatuses;

	// Pool properties
	int SnakeCount = 0;
	int PoolSizeX = 0;
	int PoolSizeY = 0;
	float SnakeSpeed = 1.f;
	float SnakeSize = 1.f;
	int ConnectedSnakeCount = 0;
	
	// Cell properties
	float CellSize = 0;
	int CellCount = 0;
	int GridSizeX = 0;
	int GridSizeY = 0;
	
	std::vector<int> SnakeIndicesInCell;
	std::vector<int> PointsInCell;
	std::vector<int> CellStart;
	
	InstancedPrimitive SnakePrimitives;
	InstancedPrimitive FloorPrimitives;
	View Camera;
};

class MassSnake
{
public:
	void Initialize();
	void Update(float deltaSeconds);
	void Render();
private:
	UniquePtr<SnakePool> Pool;
};