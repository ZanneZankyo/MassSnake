#include "MassSnake.h"

#include <algorithm>

#include "Engine/Event.h"
#include "Engine/Input.h"
#include "Math/Math.h"
#include "Engine/Time.h"
#include "Math/Quaternion.h"
#include "Renderer/Particle.h"
#include "Renderer/RHI/RHICommandBuffer.h"
#include "Renderer/RHI/RHIShaderModule.h"

SnakePool::SnakePool(int snakeCount, int poolSizeX, int poolSizeY, int poolHeight)
	: SnakeCount(snakeCount), PoolSizeX(poolSizeX), PoolSizeY(poolSizeY), PoolHeight(poolHeight)
{
	PoolBounds.Max = {static_cast<float>(PoolSizeX), static_cast<float>(PoolSizeY), static_cast<float>(PoolHeight)};
	SnakeSpeed = static_cast<float>(std::hypot(PoolSizeX, PoolSizeY)) * 0.03f;
	
	Camera.Far = std::hypotf(PoolSizeX, PoolSizeY) * 5.f;
	Camera.Near = 0.5f;
	Camera.ViewPosition = {PoolSizeX*0.1f,PoolSizeY*0.1f,PoolHeight*1.5f};
	Camera.ViewRotation = Quaternion::FromDirection(Vector3f(1.f,1.f,-1.5f).GetNormalized());
	Camera.CameraSpeed = SnakeSpeed * 10.f;
	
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
	else // all snakes merge into one
	{
		if (Emitter->GetParticleCount() <= 0)
		{
			Explosion();
		}
	}
	
	if (!Input::IsKeyDown(KeyCode::Alt))
	{
		Camera.Update(deltaSeconds);
	}

	UpdateRenderingResources();
}

void SnakePool::Render()
{
	Renderer::GetInstance()->SetView(Camera);
	Renderer::GetInstance()->RegisterRenderCommand([this](Renderer& renderer, RHICommandBuffer& commandBuffer)
	{
		renderer.DrawPrimitiveInstanced(FloorPrimitives);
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

int SnakePool::GetSnakeHeadIndex(int snakeIndex) const
{
	const int headIndex = HeadIndices[snakeIndex];
	return headIndex == INDEX_NONE ? snakeIndex : headIndex;
}

bool SnakePool::IsSameSnake(const int snakeIndexA, const int snakeIndexB) const
{
	return GetSnakeHeadIndex(snakeIndexA) == GetSnakeHeadIndex(snakeIndexB);
}

void SnakePool::Initialize()
{
	if (SnakeCount > 0 && PoolSizeX > 0 && PoolSizeY > 0)
	{
		InitEntities();
		InitGrids();
		InitRenderingResources();
	}
}

Vector3f SnakePool::RandomPoolPosition() const
{
	return {
		Math::RandomFloat(0.f, static_cast<float>(PoolSizeX)),
		Math::RandomFloat(0.f, static_cast<float>(PoolSizeY)),
		Math::RandomFloat(10.f, static_cast<float>(PoolHeight))
	};
}

void SnakePool::Explosion()
{
	for (uint32 snakeIndex = 0; snakeIndex < SnakeCount; ++snakeIndex)
	{
		Vector3f destination = RandomPoolPosition();
		SnakeDirections[snakeIndex] = (destination - SnakePositions[snakeIndex]).GetNormalized();
		SnakeStatuses[snakeIndex] = SnakeStatus::Resetting;
		PrevIndices[snakeIndex] = INDEX_NONE;
		NextIndices[snakeIndex] = INDEX_NONE;
		HeadIndices[snakeIndex] = INDEX_NONE;
		SnakeColors[snakeIndex] = Color4b::RandomColor();
		EventSystem::RegisterDelay({
			.DelaySeconds = 2.f,
			.Callback = [this]()
			{
				for (int snakeIndex = 0; snakeIndex < SnakeCount; ++snakeIndex)
				{
					SnakeStatuses[snakeIndex] = SnakeStatus::Chasing;
				}
			}
		});
	}
	ConnectedSnakeCount = 0;
}

void SnakePool::InitEntities()
{
	SnakePositions.resize(SnakeCount);
	for (int i = 0; i < SnakeCount; ++i)
	{
		SnakePositions[i] = RandomPoolPosition();
	}

	SnakeDirections.resize(SnakeCount);
	for (uint32 i = 0; i < SnakeCount; ++i)
	{
		float initialDegree = Math::RandomFloat(0, 360);
		SnakeDirections[i].x = Math::CosDegree(initialDegree);
		SnakeDirections[i].y = Math::SinDegree(initialDegree);
		SnakeDirections[i].z = 0.f;
	}
	
	SnakeColors.resize(SnakeCount);
	for (uint32 i = 0; i < SnakeCount; ++i)
	{
		SnakeColors[i] = Color4b::RandomColor();
	}

	PrevIndices.resize(SnakeCount, INDEX_NONE);
	NextIndices.resize(SnakeCount, INDEX_NONE);
	HeadIndices.resize(SnakeCount);
	MemSet(HeadIndices, INDEX_NONE);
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

void SnakePool::InitRenderingResources()
{
	// Snakes
	RHIGraphicsPipelineDesc graphicsPipelineDesc;
	std::string spvFilePath = "Shaders/Game/CubeSnakes.spv";
	graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
	graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
	graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
	graphicsPipelineDesc.DynamicStates.DepthStates = RHIDepthStates::ForOpaqueDraw();
	
	const std::vector<Vector3f> cubeVertices = {
		{-0.5f, -0.5f, -0.5f},
		{ 0.5f, -0.5f, -0.5f},
		{ 0.5f,  0.5f, -0.5f},
		{-0.5f,  0.5f, -0.5f},
		{-0.5f, -0.5f,  0.5f},
		{ 0.5f, -0.5f,  0.5f},
		{ 0.5f,  0.5f,  0.5f},
		{-0.5f,  0.5f,  0.5f}
	};
	const std::vector<uint32> cubeIndices = {
		0, 4, 7, 0, 7, 3, // -X
		1, 2, 6, 1, 6, 5, // +X
		0, 1, 5, 0, 5, 4, // -Y
		3, 7, 6, 3, 6, 2, // +Y
		0, 3, 2, 0, 2, 1, // -Z
		4, 5, 6, 4, 6, 7  // +Z
	};
	
	SnakePrimitives.SetVertices(cubeVertices);
	SnakePrimitives.SetIndices(cubeIndices);
	SnakePrimitives.SetGraphicsPipeline(graphicsPipelineDesc);
	
	SnakePrimitives.Reserve(SnakeCount);
	for (const Vector3f& position : SnakePositions)
	{
		SnakePrimitives.AddInstance(position, XAxis, SnakeSize);
	}
	
	// Particles
	spvFilePath = "Shaders/Engine/Particle/CubeParticles.spv";
	graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
	graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
	graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
	const std::vector<uint32> particleIndices = {
		0, 1, 2, 0, 2, 3, // +X
		0, 3, 4, 0, 4, 5, // +Y
		0, 5, 6, 0, 6, 1  // +Z
	};
	Emitter = new ParticleEmitter(
		[](Particle& particle, float deltaSeconds)
		{
			particle.Position += particle.Velocity * deltaSeconds;
			particle.UniformScale = 1.f - (particle.Duration / particle.LifeSpan);
		}, 
		[&particleIndices, &graphicsPipelineDesc](InstancedPrimitive& primitives)
		{
			primitives.SetIndices(particleIndices);
			primitives.SetGraphicsPipeline(graphicsPipelineDesc);
		});
	Emitter->Reserve(SnakeCount * 20);
	
	// floor
	spvFilePath = "Shaders/Engine/InstancedMeshes.spv";
	graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
	graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
	graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
	graphicsPipelineDesc.DynamicStates.DepthStates = RHIDepthStates::ForOpaqueDraw();
	
	const float floorExtentX = static_cast<float>(PoolSizeX) * 1.f;
	const float floorExtentY = static_cast<float>(PoolSizeY) * 1.f;
	FloorPrimitives.SetVertices({
		{0.f, 0.f, 0.0f},
		{floorExtentX, 0.f, 0.0f},
		{floorExtentX, floorExtentY, 0.0f},
		{0.f, floorExtentY, 0.0f}
	});
	FloorPrimitives.SetIndices({0,1,2,0,2,3});
	FloorPrimitives.SetColors({
		{1.0f, 0.5f, 0.0f}, 
		{0.5f, 1.0f, 0.0f}, 
		{0.5f, 0.0f, 1.0f}, 
		{0.5f, 1.0f, 0.5f}
	});
	FloorPrimitives.AddInstance({0.f,0.f,0.f});
	FloorPrimitives.SetGraphicsPipeline(graphicsPipelineDesc);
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

	if (CellStart.size() >= 2)
	{
		CellStart[0] = 0;
		CellStart[1] = PointsInCell[0];
	}
	for (int i = 1; i < CellStart.size(); ++i)
	{
		CellStart[i] = CellStart[i - 1] + PointsInCell[i - 1];
	}

	static std::vector<int> CellCursors; 
	CellCursors = CellStart;
	for (uint32 i = 0; i < SnakePositions.size(); ++i)
	{
		int cellIndex = GetCellIndex(SnakePositions[i]);
		int cursor = CellCursors[cellIndex];
		++CellCursors[cellIndex];
		SnakeIndicesInCell[cursor] = i;
	}
}

void SnakePool::RetargetSnakes()
{
	for (uint32 thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		if (SnakeStatuses[thisSnakeIndex] != SnakeStatus::Connected)
		{
			PrevIndices[thisSnakeIndex] = INDEX_NONE;
		}
	}
	for (uint32 thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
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

void SnakePool::SpreadColor(int fromIndex, int toIndex, bool spreadImmediately)
{
	DelayHandle delayHandle = EventSystem::RegisterDelay({
		.DelaySeconds = 0.001f, 
		.Callback = [this, toIndex, color = SnakeColors[fromIndex]]()
		{
			Particle templateParticle = {
				.Orientation = Quaternion::FromDirection(SnakeDirections[toIndex]),
				.Position = SnakePositions[toIndex],
				.Velocity = -SnakeDirections[toIndex],
				.LifeSpan = 0.5f,
				.Color = color,
			};
			SnakeColors[toIndex] = color;
			Emitter->Burst(10, [this, toIndex](Particle& particle)
			{
				particle.Velocity = (particle.Velocity + Vector3f::RandomDirection() * 0.2f).GetNormalized() * SnakeSpeed * 2.f;
			}, 
			templateParticle);
			if (SnakeStatuses[toIndex] == SnakeStatus::Connected && PrevIndices[toIndex] != INDEX_NONE)
			{
				SpreadColor(toIndex, PrevIndices[toIndex]);
			}
		}});
	if (spreadImmediately)
	{
		EventSystem::TriggerDelayNow(delayHandle);
	}
}

void SnakePool::ConnectSnake(int thisSnakeIndex, int targetSnakeIndex)
{
	SnakeStatuses[thisSnakeIndex] = SnakeStatus::Connected;
	NextIndices[targetSnakeIndex] = thisSnakeIndex;

	// A chasing snake can already have a chain following it.
	const int headIndex = GetSnakeHeadIndex(targetSnakeIndex);
	for (int memberIndex = thisSnakeIndex; memberIndex != INDEX_NONE; memberIndex = NextIndices[memberIndex])
	{
		HeadIndices[memberIndex] = headIndex;
	}
	
	SpreadColor(thisSnakeIndex, targetSnakeIndex, true);

	++ConnectedSnakeCount;
}

void SnakePool::MoveSnakes(float deltaSeconds)
{
	for (uint32 thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		
		switch (SnakeStatuses[thisSnakeIndex]) 
		{
		case SnakeStatus::Chasing:
			{
				Vector3f& thisSnakePosition = SnakePositions[thisSnakeIndex];
				Vector3f& thisSnakeDirection = SnakeDirections[thisSnakeIndex];
		
				int targetSnakeIndex = PrevIndices[thisSnakeIndex];
				const Vector3f& targetSnakePosition = SnakePositions[targetSnakeIndex];
				
				thisSnakeDirection = (targetSnakePosition - thisSnakePosition).GetNormalized();
				thisSnakePosition += thisSnakeDirection * SnakeSpeed * deltaSeconds;
				Math::ClampVector(thisSnakePosition, PoolBounds);
				if ((thisSnakePosition - targetSnakePosition).LengthSquared() < SnakeSize * SnakeSize 
					&& NextIndices[targetSnakeIndex] == INDEX_NONE
					&& !IsSameSnake(thisSnakeIndex, targetSnakeIndex))
				{
					ConnectSnake(thisSnakeIndex, targetSnakeIndex);
				}
				break;
			}
		case SnakeStatus::Connected:
			{
				Vector3f& thisSnakePosition = SnakePositions[thisSnakeIndex];
				Vector3f& thisSnakeDirection = SnakeDirections[thisSnakeIndex];
		
				int targetSnakeIndex = PrevIndices[thisSnakeIndex];
				const Vector3f& targetSnakePosition = SnakePositions[targetSnakeIndex];
				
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
			{
				SnakePositions[thisSnakeIndex] += SnakeDirections[thisSnakeIndex] * deltaSeconds * SnakeSpeed * 2.f;
				Math::ClampVector(SnakePositions[thisSnakeIndex], PoolBounds);
				break;
			}
		}
	}
}

void SnakePool::UpdateRenderingResources()
{
	float time = Time::GetTime();
	float fraction = std::fmod(time, 1.f);
	float size = std::powf(1.f - fraction, 5.f) * 2.f + 1.f;
	for (uint32 thisSnakeIndex = 0; thisSnakeIndex < SnakeCount; ++thisSnakeIndex)
	{
		ShaderTypes::InstanceData& instanceData = SnakePrimitives.GetInstance(thisSnakeIndex);
		instanceData.WorldPosition = SnakePositions[thisSnakeIndex];
		instanceData.Quaternion = Quaternion::FromDirection(SnakeDirections[thisSnakeIndex]);
		instanceData.UniformScale = ConnectedSnakeCount >= SnakeCount - 1 ? size // boiling
			: SnakeStatuses[thisSnakeIndex] != SnakeStatus::Connected ? 2.f : 1.f;
	}
	SnakePrimitives.SetCustomData(SnakeColors.data(), ByteSize(SnakeColors));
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
