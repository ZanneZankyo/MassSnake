#include "MassSnake.h"

#include <algorithm>

#include "Math/Math.h"
#include "Engine/Time.h"
#include "Math/Quaternion.h"
#include "Renderer/RHI/RHIShaderModule.h"

SnakePool::SnakePool(int snakeCount, int poolSizeX, int poolSizeY)
	: SnakeCount(snakeCount), PoolSizeX(poolSizeX), PoolSizeY(poolSizeY)
{
	SnakeSpeed = static_cast<float>(std::hypot(PoolSizeX, PoolSizeY)) * 0.1f;
	//SnakeSize = PoolSizeX * PoolSizeY / static_cast<float>(SnakeCount) * 0.1f;
	Initialize();
}

SnakePool::~SnakePool()
{}

void SnakePool::Update(float deltaSeconds)
{
	if (ConnectedSnakeCount < SnakeCount - 1)
	{
		RetargetSnakes();
		MoveSnakes(deltaSeconds);
		RebuildGrids();
	}

	UpdateRenderingResources();
}

void SnakePool::Render()
{
	Renderer::GetInstance()->RegisterRenderCommand([this](Renderer& renderer, RHICommandBuffer& commandBuffer)
	{
		renderer.SetFullScreenView();
		renderer.DrawPrimitiveInstanced(SnakePrimitives);
	});
}

bool SnakePool::IsValidGridPosition(const Vector2i& gridPosition) const
{
	return 0 <= gridPosition.x && gridPosition.x < GridSizeX
		&& 0 <= gridPosition.y && gridPosition.y < GridSizeY;
}

Vector2i SnakePool::GetGridCoords(const Vector3f& position) const
{
	int gridPosX = std::clamp(static_cast<int>(position.x / CellSize), 0, GridSizeX - 1);
	int gridPosY = std::clamp(static_cast<int>(position.y / CellSize), 0, GridSizeY - 1);
	return {gridPosX, gridPosY};
}

int SnakePool::GetCellIndex(const Vector2i& gridCoords) const
{
	int cellIndex = gridCoords.x + gridCoords.y * GridSizeX;
	return cellIndex;
}

int SnakePool::GetCellIndex(const Vector3f& position) const
{
	Vector2i gridCoords = GetGridCoords(position);
	return GetCellIndex(gridCoords);
}

int SnakePool::GetSnakeHeadIndex(int snakeIndex)
{
	while (SnakeStatuses[snakeIndex] == SnakeStatus::Connected && PrevIndices[snakeIndex] != INDEX_NONE)
	{
		snakeIndex = PrevIndices[snakeIndex];
	}
	return snakeIndex;
}

bool SnakePool::IsSameSnake(const int snakeIndexA, const int snakeIndexB)
{
	return GetSnakeHeadIndex(snakeIndexA) == GetSnakeHeadIndex(snakeIndexB);
}

void SnakePool::Initialize()
{
	if (SnakeCount > 0 && PoolSizeX > 0 && PoolSizeY > 0)
	{
		InitEntities();
		InitGrids();
		InitReneringResources();
	}
}

void SnakePool::InitEntities()
{
	SnakePositions.resize(SnakeCount);
	for (int i = 0; i < SnakeCount; ++i)
	{
		SnakePositions[i].x = Math::RandomFloat(0.f, static_cast<float>(PoolSizeX));
		SnakePositions[i].y = Math::RandomFloat(0.f, static_cast<float>(PoolSizeY));
		SnakePositions[i].z = 0.f;//Math::RandomFloat(100.f, 200.f); // TODO
	}

	SnakeDirections.resize(SnakeCount);
	for (int i = 0; i < SnakeCount; ++i)
	{
		float initialDegree = Math::RandomFloat(0, 360);
		SnakeDirections[i].x = Math::CosDegree(initialDegree);
		SnakeDirections[i].y = Math::SinDegree(initialDegree);
		SnakeDirections[i].z = 0.f;
	}

	PrevIndices.resize(SnakeCount, INDEX_NONE);
	NextIndices.resize(SnakeCount, INDEX_NONE);
	SnakeStatuses.resize(SnakeCount, SnakeStatus::Chasing);
	
	ConnectedSnakeCount = 0;
}

void SnakePool::InitGrids()
{
	CellSize = std::ceilf(std::sqrtf(PoolSizeX * PoolSizeY / static_cast<float>(SnakeCount)));
	if (CellSize == 0.f)
	{
		CellSize = 1;
	}
	SnakeIndicesInCell.resize(SnakeCount, INDEX_NONE);
	GridSizeX = static_cast<int>(std::ceilf(PoolSizeX/CellSize));
	GridSizeY = static_cast<int>(std::ceilf(PoolSizeY/CellSize));
	CellCount = GridSizeX * GridSizeY;
	CellStart.resize(CellCount + 1, 0);
	PointsInCell.resize(CellCount, 0);
	RebuildGrids();
}

void SnakePool::InitReneringResources()
{
	RHIGraphicsPipelineDesc graphicsPipelineDesc;
	std::string spvFilePath = "Shaders/Engine/Triangle.spv";
	graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
	graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
	graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
    
	SnakePrimitives.SetVertices({{0.5f, 0.5f, 0.0f}, {0.5f, -0.5f, 0.0f}, {-0.5f, -0.5f, 0.0f}, {-0.5f, 0.5f, 0.0f}});
	SnakePrimitives.SetIndices({0,1,2,0,2,3});
	SnakePrimitives.SetColors({{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}});
	SnakePrimitives.SetGraphicsPipeline(graphicsPipelineDesc);
	
	SnakePrimitives.Reserve(SnakeCount);
	for (const Vector3f& position : SnakePositions)
	{
		SnakePrimitives.AddInstance({position.x, position.y, 0.5f});
	}
}

void SnakePool::RebuildGrids()
{
	if (PointsInCell.empty())
	{
		throw std::runtime_error("SnakePool::RebuildGrids() - PointsInCell is empty!");
	}
	MemZero(PointsInCell);
	for (const Vector3f& position : SnakePositions)
	{
		int cellIndex = GetCellIndex(position);
		++PointsInCell[cellIndex];
	}
	//MemZero(CellStart);
	if (CellStart.size() >= 2)
	{
		CellStart[0] = 0;
		CellStart[1] = PointsInCell[0];
	}
	for (int i = 1; i < CellStart.size(); ++i)
	{
		CellStart[i] = CellStart[i - 1] + PointsInCell[i - 1];
	}
	//MemZero(SnakeIndicesInCell);
	static std::vector<int> CellCursors; 
	CellCursors = CellStart;
	for (int i = 0; i < SnakePositions.size(); ++i)
	{
		int cellIndex = GetCellIndex(SnakePositions[i]);
		int cursor = CellCursors[cellIndex];
		++CellCursors[cellIndex];
		SnakeIndicesInCell[cursor] = i;
	}
}

void SnakePool::RetargetSnakes()
{
	for (int thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		if (SnakeStatuses[thisSnakeIndex] != SnakeStatus::Connected)
		{
			PrevIndices[thisSnakeIndex] = INDEX_NONE;
		}
	}
	for (int thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		if (SnakeStatuses[thisSnakeIndex] != SnakeStatus::Chasing)
		{
			continue;
		}
		
		float minDistSquared = std::numeric_limits<float>::max();
		int minDistSnakeIndex = INDEX_NONE;
		
		Vector2i gridCoords = GetGridCoords(SnakePositions[thisSnakeIndex]);
		
		int visitedCells = 0;
		AABB2i searchRange = {gridCoords, gridCoords};
		while (minDistSnakeIndex == INDEX_NONE && visitedCells < CellCount)
		{
			// Starting from the cell where this snake locates, find nearest snake in cells. 
			// Expand the search range to all outer surrounding cells of previous range if no target is found.
			// Stops when all cells are visited.
			searchRange.ForEachCoordsOnEdge([this, thisSnakeIndex, &minDistSnakeIndex, &minDistSquared, &visitedCells](int gridCoordX, int gridCoordY)
			{
				Vector2i gridCoords = {gridCoordX, gridCoordY};
				if (IsValidGridPosition(gridCoords))
				{
					int cellIndex = GetCellIndex(gridCoords);
					int cellStart = CellStart[cellIndex];
					int cellEnd = CellStart[cellIndex + 1];
			
					for (int cellMemberIndex = cellStart; cellMemberIndex < cellEnd; ++cellMemberIndex)
					{
						int thatSnakeIndex = SnakeIndicesInCell[cellMemberIndex];
						if (thatSnakeIndex != thisSnakeIndex && NextIndices[thatSnakeIndex] == INDEX_NONE)
						{
							float distSquared = (SnakePositions[thisSnakeIndex] - SnakePositions[thatSnakeIndex]).LengthSquared();
							if (distSquared < minDistSquared && !IsSameSnake(thisSnakeIndex, thatSnakeIndex))
							{
								minDistSquared = distSquared;
								minDistSnakeIndex = thatSnakeIndex;
							}
						}
					}
					
					++visitedCells;
				}
			});
			searchRange.Max += {1,1};
			searchRange.Min -= {1,1};
		}
		if (minDistSnakeIndex != INDEX_NONE)
		{
			PrevIndices[thisSnakeIndex] = minDistSnakeIndex;
			//std::cout << thisSnakeIndex << " found target " << minDistSnakeIndex << std::endl;
		}
	}
}

void SnakePool::MoveSnakes(float deltaSeconds)
{
	for (int thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		Vector3f& thisSnakePosition = SnakePositions[thisSnakeIndex];
		Vector3f& thisSnakeDirection = SnakeDirections[thisSnakeIndex];
		
		int targetSnakeIndex = PrevIndices[thisSnakeIndex];
		const Vector3f& targetSnakePosition = SnakePositions[targetSnakeIndex];
		
		switch (SnakeStatuses[thisSnakeIndex]) 
		{
		case SnakeStatus::Chasing:
			{
				thisSnakeDirection = (targetSnakePosition - thisSnakePosition).GetNormalized();
				thisSnakePosition += thisSnakeDirection * SnakeSpeed * deltaSeconds;
				if ((thisSnakePosition - targetSnakePosition).LengthSquared() < SnakeSize * SnakeSize 
					&& NextIndices[targetSnakeIndex] == INDEX_NONE
					&& !IsSameSnake(thisSnakeIndex, targetSnakeIndex))
				{
					SnakeStatuses[thisSnakeIndex] = SnakeStatus::Connected;
					NextIndices[targetSnakeIndex] = thisSnakeIndex;
					++ConnectedSnakeCount;
				}
				break;
			}
		case SnakeStatus::Connected:
			{
				Vector3f fromTarget = thisSnakePosition - targetSnakePosition;
				if (fromTarget.LengthSquared() > SnakeSize * SnakeSize)
				{
					Vector3f directionTargetToThis = fromTarget.GetNormalized();
					Vector3f offsetTargetToThis = directionTargetToThis * SnakeSize;
					thisSnakePosition = targetSnakePosition + offsetTargetToThis;
					thisSnakeDirection = directionTargetToThis;
				}
				break;
			}
		case SnakeStatus::Resetting:
			SnakeStatuses[thisSnakeIndex] = SnakeStatus::Chasing; // TODO:
			break;
		}
	}
}

void SnakePool::UpdateRenderingResources()
{
	for (int thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		ShaderTypes::InstanceData& instanceData = SnakePrimitives.GetInstance(thisSnakeIndex);
		instanceData.WorldPosition = {SnakePositions[thisSnakeIndex].x, SnakePositions[thisSnakeIndex].y, 0.5f}; // TODO:
		instanceData.Quaternion = Quaternion::FromDirection(SnakeDirections[thisSnakeIndex]);
	}
	SnakePrimitives.MarkDirty();
}

void MassSnake::Initialize()
{
	Pool = new SnakePool();
	Time::Initialize();
}

void MassSnake::Update(float deltaSeconds)
{
	Pool->Update(deltaSeconds);
}

void MassSnake::Render()
{
	Pool->Render();
}
