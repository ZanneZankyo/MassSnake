#pragma once

#include "Math/Color.h"
#include "Shaders/SnakeLightGrid.slangh"

#include <span>
#include <vector>

class SnakeLightGrid
{
public:
    void Initialize(const AABB3f& bounds, uint32 snakeCount);
    std::span<const uint32> Build(std::span<const Vector3f> positions,
        std::span<const int> headIndices, std::span<const int> nextIndices, std::span<const Color4b> colors);

private:
    ShaderTypes::SnakeLightGridHeader Header{};
    std::vector<uint32> LightHeads;
    std::vector<uint32> CellCursors;
    std::vector<uint32> PackedData;
};
