#pragma once

#include <array>
#include <vector>

#include "EngineCore.h"
#include "SnakeLightGrid.h"
#include "Terrain.h"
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
	
	SnakePool(int snakeCount = 5000, int poolSizeX = 200, int poolSizeY = 200, int poolHeight = 100);
	
	void Update(float deltaSeconds);
	void Render();
	
	bool IsValidGridPosition(const Vector3i& gridPosition) const;
	Vector3i GetGridCoords(const Vector3f& position) const;
	int GetCellIndex(const Vector3i& gridCoords) const;
	int GetCellIndex(const Vector3f& position) const;
	int GetSnakeHeadIndex(int snakeIndex) const;
	bool IsSameSnake(const int snakeIndexA, const int snakeIndexB) const;
	
	bool AllSnakesMerged() { return ConnectedSnakeCount >= SnakeCount - 1; };
private:
	void Initialize();
	void InitEntities();
	void InitGrids();
	void InitRenderingResources();
	void GenerateTarrain();
	void RebuildGrids();
	void RetargetSnakes();
	void SpreadColor(int fromIndex, int toIndex, bool spreadImmediately = false);
	void ConnectSnake(int thisSnakeIndex, int targetSnakeIndex);
	void MoveSnakes(float deltaSeconds);
	void UpdateRenderingResources(InstancedPrimitive& snakes);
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
	
	// Tarrain
	Terrain terrain;
	
	// Render data
	SnakeLightGrid LightGrid;
	std::array<InstancedPrimitive, MAX_FRAMES_IN_FLIGHT> SnakePrimitives;
	InstancedPrimitive FloorPrimitives;
	UniquePtr<ParticleEmitter> Emitter;
	FreeCamera Camera;

	// Pool properties
	uint32 SnakeCount = 0;
	uint32 PoolSizeX = 0;
	uint32 PoolSizeY = 0;
	uint32 PoolHeight = 0;
	uint32 TarrainHeight = 10;
	AABB3f PoolBounds;
	float SnakeSpeed = 1.f;
	float SnakeSize = 1.f;
	uint32 ConnectedSnakeCount = 0;
	
	// Cell properties
	float CellSize = 0;
	int CellCount = 0;
	int GridSizeX = 0;
	int GridSizeY = 0;
	int GridSizeZ = 0;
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