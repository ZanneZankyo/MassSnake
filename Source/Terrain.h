#pragma once
#include <array>
#include <vector>

#include "Math/Color.h"
#include "Renderer/InstancedPrimitive.h"

enum class BlockType : uint8
{
    Water,
    Sand,
    Rock
};

class Terrain
{
public:
    Terrain(uint32 sizeX, uint32 sizeY)
        : TerrainSizeX(sizeX), TerrainSizeY(sizeY), Blocks(sizeX * BlockStrides[0], BlockType::Water) {}
    uint32 Initialize();
    void GenerateTerrain();
    void GenerateMesh();
    void Render();
    uint32 GetTerrainHeight() const { return TerrainHeight; }
    BlockType& GetBlock(uint32 x, uint32 y, uint32 z);
private:
    uint32 TerrainSizeX;
    uint32 TerrainSizeY;
    uint32 TerrainHeight = 50;
    // Store each vertical column contiguously.
    std::array<size_t, 3> BlockStrides = {static_cast<size_t>(TerrainSizeY) * TerrainHeight, TerrainHeight, 1};
    std::vector<BlockType> Blocks;
    InstancedPrimitive Primitives;
};
