#include "Terrain.h"

#include <algorithm>
#include <cassert>
#include <cmath>

#include "Engine/Time.h"
#include "Math/Noise.h"
#include "Renderer/RHI/RHIShaderModule.h"

namespace
{
    constexpr Color4b sSandColor = {250, 250, 175};
    constexpr Color4b sRockColor = {32, 32, 32};
    constexpr uint32 sSandHeight = 5;

    struct Face
    {
        BlockType Material = BlockType::Water;
        bool Negative = false;

        bool operator==(const Face&) const = default;
    };

    struct TerrainMesh
    {
        std::vector<Vector3f> Vertices;
        std::vector<uint32> Indices;
        std::vector<uint32> FaceData;

        void AddQuad(Vector3f origin, Vector3f du, Vector3f dv, uint32 axis, Face face)
        {
            // The cyclic axes give du x dv = +axis. Reverse the winding for -axis.
            if (face.Negative)
                std::swap(du, dv);

            const uint32 base = static_cast<uint32>(Vertices.size());
            Vertices.insert(Vertices.end(), {origin, origin + du, origin + du + dv, origin + dv});
            Indices.insert(Indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});

            // One word per quad. The high byte encodes +X, -X, +Y, -Y, +Z, -Z.
            Color4b color = face.Material == BlockType::Sand ? sSandColor : sRockColor;
            //color.R += Math::RandomFloat(-1,1) * 5;
            //color.G += Math::RandomFloat(-1,1) * 5;
            //color.B += Math::RandomFloat(-1,1) * 5;
            color.A = static_cast<uint8>(2 * axis + face.Negative);
            FaceData.push_back(color.ToData());
        }
    };

    void MergeSlice(TerrainMesh& mesh, std::vector<Face>& mask, const Vector3u& size, uint32 axis, uint32 plane)
    {
        const uint32 u = (axis + 1) % 3;
        const uint32 v = (axis + 2) % 3;
        const uint32 columns = size[u];
        const uint32 rows = size[v];
        for (uint32 y = 0; y < rows; ++y)
        {
            for (uint32 x = 0; x < columns;)
            {
                Face* start = mask.data() + static_cast<size_t>(y) * columns + x;
                const Face face = *start;
                if (face.Material == BlockType::Water)
                {
                    ++x;
                    continue;
                }

                // Extend the first run, then accept only whole matching rows.
                uint32 width = 1;
                while (x + width < columns && start[width] == face)
                    ++width;
                uint32 height = 1;
                while (y + height < rows)
                {
                    const Face* row = start + static_cast<size_t>(height) * columns;
                    if (!std::equal(start, start + width, row))
                        break;
                    ++height;
                }
                for (uint32 row = 0; row < height; ++row)
                    std::fill_n(start + static_cast<size_t>(row) * columns, width, Face{});

                // As with the original unit cubes, integer coordinates are block centers.
                Vector3f origin, du, dv;
                origin[axis] = static_cast<float>(plane) - 0.5f;
                origin[u] = static_cast<float>(x) - 0.5f;
                origin[v] = static_cast<float>(y) - 0.5f;
                du[u] = static_cast<float>(width);
                dv[v] = static_cast<float>(height);
                mesh.AddQuad(origin, du, dv, axis, face);
                x += width;
            }
        }
    }
}

uint32 Terrain::Initialize()
{
    RHIGraphicsPipelineDesc graphicsPipelineDesc;
    std::string spvFilePath = "Shaders/Game/CubeTarrain.spv";
    graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
    graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
    graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
    graphicsPipelineDesc.DynamicStates.CullMode = RHICullMode::Back;
    graphicsPipelineDesc.DynamicStates.DepthStates = RHIDepthStates::ForOpaqueDraw();
    Primitives.SetGraphicsPipeline(graphicsPipelineDesc);

    GenerateTerrain();
    GenerateMesh();

    return TerrainHeight;
}

void Terrain::GenerateTerrain()
{
    std::fill(Blocks.begin(), Blocks.end(), BlockType::Water);
    const double timeStamp = Time::GetTimeStamp();
    const uint32 sandSeed = static_cast<uint32>((timeStamp - std::trunc(timeStamp)) * 1000.f);
    const uint32 rockSeed = static_cast<uint32>(1.f - (timeStamp - std::trunc(timeStamp)) * 1000.f);
    for (uint32 x = 0; x < TerrainSizeX; ++x)
    {
        for (uint32 y = 0; y < TerrainSizeY; ++y)
        {
            const Vector2f position{static_cast<float>(x), static_cast<float>(y)};
            const float sandNoise = Noise::FractalNoise2D(position, 10, 2, 1.f, 1.f, false, sandSeed);
            //std::cout << "Sand Noise at " << x << ',' << y << ':' << sandNoise << std::endl;
            uint32 sandHeight = static_cast<uint32>(std::ceil(std::clamp(sandNoise, 0.f, 1.f) * sSandHeight));
            if (sandHeight == 0)
            {
                sandHeight = 1;
            }
            for (uint32 z = 0; z < sandHeight; ++z)
            {
                GetBlock(x, y, z) = BlockType::Sand;
            }
            
            const float rockNoise = Noise::FractalNoise2D(position, 10, 2, 1.f, 1.f, false, rockSeed);
            //std::cout << "Rock Noise at " << x << ',' << y << ':' << rockNoise << std::endl;
            uint32 rockHeight = static_cast<uint32>(std::ceil(std::clamp(rockNoise, 0.f, 1.f) * TerrainHeight));
            for (uint32 z = 0; z < rockHeight; ++z)
            {
                GetBlock(x, y, z) = BlockType::Rock;
            }
        }
    }
}

void Terrain::GenerateMesh()
{
    Primitives.ClearInstances();
    if (Blocks.empty())
        return;

    TerrainMesh mesh;
    std::vector<Face> mask;
    const Vector3u size{TerrainSizeX, TerrainSizeY, TerrainHeight};
    for (uint32 axis = 0; axis < 3; ++axis)
    {
        const uint32 u = (axis + 1) % 3;
        const uint32 v = (axis + 2) % 3;
        const size_t stride = BlockStrides[axis];
        mask.resize(static_cast<size_t>(size[u]) * size[v]);

        // Each plane separates two layers. Only a solid/empty transition contributes a face.
        for (uint32 plane = 0; plane <= size[axis]; ++plane)
        {
            size_t cursor = 0;
            for (uint32 y = 0; y < size[v]; ++y)
            {
                size_t index = plane * stride + y * BlockStrides[v];
                for (uint32 x = 0; x < size[u]; ++x, index += BlockStrides[u])
                {
                    const BlockType before = plane > 0 ? Blocks[index - stride] : BlockType::Water;
                    const BlockType after = plane < size[axis] ? Blocks[index] : BlockType::Water;
                    Face face;
                    if (before != BlockType::Water && after == BlockType::Water)
                        face = {before, false};
                    else if (before == BlockType::Water && after != BlockType::Water)
                        face = {after, true};
                    mask[cursor++] = face;
                }
            }
            MergeSlice(mesh, mask, size, axis, plane);
        }
    }

    if (mesh.Indices.empty())
        return;

    Primitives.SetVertices(mesh.Vertices);
    Primitives.SetIndices(mesh.Indices);
    Primitives.SetCustomData(mesh.FaceData.data(), ByteSize(mesh.FaceData));
    Primitives.AddInstance({0.f, 0.f, 0.f});
}

void Terrain::Render()
{
    Renderer::GetInstance()->DrawPrimitiveInstanced(Primitives);
}

BlockType& Terrain::GetBlock(uint32 x, uint32 y, uint32 z)
{
    assert(x < TerrainSizeX && y < TerrainSizeY && z < TerrainHeight);
    return Blocks[x * BlockStrides[0] + y * BlockStrides[1] + z];
}
