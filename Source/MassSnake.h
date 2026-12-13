#pragma once

#include <vector>

#include "EngineCore.h"
#include "Engine/Camera.h"
#include "Math/Color.h"
#include "Math/Vector.h"
#include "Renderer/InstancedPrimitive.h"

class ParticleEmitter;

enum class SnakeStatus : uint8
{
	Chasing,
	Connected,
	Resetting,
};

class SnakePool
{
public:
	
	SnakePool(int snakeCount = 10000, int poolSizeX = 1000, int poolSizeY = 1000, int poolHeight = 50);
	~SnakePool();
	
	void Update(float deltaSeconds);
	void Render();
	
	bool IsValidGridPosition(const Vector2i& gridPosition) const;
	Vector2i GetGridCoords(const Vector3f& position) const;
	int GetCellIndex(const Vector2i& gridCoords) const;
	int GetCellIndex(const Vector3f& position) const;
	int GetSnakeHeadIndex(int snakeIndex) const;
	bool IsSameSnake(const int snakeIndexA, const int snakeIndexB) const;
private:
	void Initialize();
	void InitEntities();
	void InitGrids();
	void InitRenderingResources();
	void RebuildGrids();
	void RetargetSnakes();
	void SpreadColor(int fromIndex, int toIndex, bool spreadImmediately = false);
	void ConnectSnake(int thisSnakeIndex, int targetSnakeIndex);
	void MoveSnakes(float deltaSeconds);
	void UpdateRenderingResources();
	Vector3f RandomPoolPosition() const;
	void Explosion();
private:

	// Snake data
	std::vector<Vector3f> SnakePositions;
	std::vector<Vector3f> SnakeDirections;
	std::vector<int> PrevIndices;
	std::vector<int> NextIndices;
	std::vector<int> HeadIndices; // INDEX_NONE means this entity is its own head.
	std::vector<SnakeStatus> SnakeStatuses;
	std::vector<Color4b> SnakeColors;
	
	// Grid data
	std::vector<int> SnakeIndicesInCell;
	std::vector<int> PointsInCell;
	std::vector<int> CellStart;
	
	// Render data
	InstancedPrimitive SnakePrimitives;
	InstancedPrimitive FloorPrimitives;
	UniquePtr<ParticleEmitter> Emitter;
	FreeCamera Camera;

	// Pool properties
	uint32 SnakeCount = 0;
	uint32 PoolSizeX = 0;
	uint32 PoolSizeY = 0;
	uint32 PoolHeight = 0;
	AABB3f PoolBounds;
	float SnakeSpeed = 1.f;
	float SnakeSize = 1.f;
	uint32 ConnectedSnakeCount = 0;
	
	// Cell properties
	float CellSize = 0;
	int CellCount = 0;
	int GridSizeX = 0;
	int GridSizeY = 0;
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