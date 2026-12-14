#pragma once
#include "Math/Color.h"
#include "Renderer/InstancedPrimitive.h"

class Terrain
{
public:
    Terrain(uint32 sizeX, uint32 sizeY) : TerrainSizeX(sizeX), TerrainSizeY(sizeY) {}
    uint32 Initialize();
    void GenerateTerrain();
    void Render();
    uint32 GetTarrainHeight() const { return TerrainHeight; }
private:
    InstancedPrimitive Primitives;
    std::vector<Color4b> Colors;
    
    uint32 TerrainSizeX;
    uint32 TerrainSizeY;
    uint32 TerrainHeight = 50;
};
