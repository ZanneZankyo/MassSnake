#include "SnakeLightGrid.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstring>

namespace
{
    using ShaderTypes::SnakeLightCellSize;
    using ShaderTypes::SnakeLightRadius;

    float DistanceToCellSquared(float coordinate, int cell)
    {
        const float cellMin = cell * SnakeLightCellSize;
        const float distance = coordinate - std::clamp(coordinate, cellMin, cellMin + SnakeLightCellSize);
        return distance * distance;
    }

    // Count and fill use the same sphere/AABB test, with no per-cell light limit.
    template<typename Visit>
    void ForEachLightCell(const ShaderTypes::SnakeLightGridHeader& grid, std::span<const Vector3f> positions,
        std::span<const uint32> lightHeads, Visit visit)
    {
        const float radiusSquared = SnakeLightRadius * SnakeLightRadius;
        const Vector3i& dimensions = grid.Dimensions;
        for (uint32 head : lightHeads)
        {
            const Vector3f center = positions[head] - grid.Origin;
            AABB3i range;
            for (int axis = 0; axis < 3; ++axis)
            {
                const float minCell = (center[axis] - SnakeLightRadius) / SnakeLightCellSize;
                const float maxCell = (center[axis] + SnakeLightRadius) / SnakeLightCellSize;
                range.Min[axis] = std::max(0, static_cast<int>(std::floor(minCell)));
                range.Max[axis] = std::min(dimensions[axis] - 1, static_cast<int>(std::floor(maxCell)));
            }

            for (int z = range.Min.z; z <= range.Max.z; ++z)
            {
                const float dzSquared = DistanceToCellSquared(center.z, z);
                for (int y = range.Min.y; y <= range.Max.y; ++y)
                {
                    const float yzSquared = dzSquared + DistanceToCellSquared(center.y, y);
                    if (yzSquared >= radiusSquared)
                        continue;

                    const int row = (z * dimensions.y + y) * dimensions.x;
                    for (int x = range.Min.x; x <= range.Max.x; ++x)
                    {
                        if (yzSquared + DistanceToCellSquared(center.x, x) < radiusSquared)
                            visit(row + x, head);
                    }
                }
            }
        }
    }
}

void SnakeLightGrid::Initialize(const AABB3f& bounds, uint32 snakeCount)
{
    Header.Origin = bounds.Min;
    for (int axis = 0; axis < 3; ++axis)
    {
        const float extent = bounds.Max[axis] - bounds.Min[axis];
        Header.Dimensions[axis] = std::max(1, static_cast<int>(std::ceil(extent / SnakeLightCellSize)));
    }

    const Vector3i& dimensions = Header.Dimensions;
    const uint32 cellCount = dimensions.x * dimensions.y * dimensions.z;
    Header.CellStartOffset = sizeof(Header) + snakeCount * sizeof(uint32);
    Header.LightIndexOffset = Header.CellStartOffset + (cellCount + 1) * sizeof(uint32);
    LightHeads.reserve(snakeCount / 2);
    CellCursors.resize(cellCount);
    PackedData.resize(Header.LightIndexOffset / sizeof(uint32));
    std::memcpy(PackedData.data(), &Header, sizeof(Header));
}

std::span<const uint32> SnakeLightGrid::Build(std::span<const Vector3f> positions,
    std::span<const int> headIndices, std::span<const int> nextIndices, std::span<const Color4b> colors)
{
    const uint32 colorStart = sizeof(Header) / sizeof(uint32);
    assert(positions.size() == headIndices.size() && positions.size() == nextIndices.size());
    assert(positions.size() == colors.size());
    assert(colorStart + colors.size() == Header.CellStartOffset / sizeof(uint32));
    LightHeads.clear();
    for (uint32 i = 0; i < colors.size(); ++i)
    {
        const bool isHead = headIndices[i] == INDEX_NONE;
        if (isHead && nextIndices[i] != INDEX_NONE)
            LightHeads.push_back(i);

        Color4b color = colors[i];
        color.A = isHead ? 255 : 0;
        PackedData[colorStart + i] = color.ToData();
    }

    const uint32 cellStart = Header.CellStartOffset / sizeof(uint32);
    const uint32 indexStart = Header.LightIndexOffset / sizeof(uint32);
    if (LightHeads.empty())
    {
        PackedData.resize(indexStart);
        std::fill(PackedData.begin() + cellStart, PackedData.end(), 0u);
        return PackedData;
    }

    std::fill(CellCursors.begin(), CellCursors.end(), 0);
    ForEachLightCell(Header, positions, LightHeads, [this](uint32 cell, uint32)
    {
        ++CellCursors[cell];
    });

    uint32 referenceCount = 0;
    for (uint32 cell = 0; cell < CellCursors.size(); ++cell)
    {
        const uint32 count = CellCursors[cell];
        PackedData[cellStart + cell] = referenceCount;
        CellCursors[cell] = referenceCount;
        referenceCount += count;
    }
    PackedData[cellStart + CellCursors.size()] = referenceCount;

    PackedData.resize(indexStart + referenceCount);
    ForEachLightCell(Header, positions, LightHeads, [&](uint32 cell, uint32 head)
    {
        PackedData[indexStart + CellCursors[cell]++] = head;
    });
    return PackedData;
}
