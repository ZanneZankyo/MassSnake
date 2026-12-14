#include "Terrain.h"

#include "Engine/Time.h"
#include "Math/Noise.h"
#include "Renderer/RHI/RHIShaderModule.h"

namespace 
{
    constexpr Color4b sSandColor = {255, 255, 0};
    constexpr Color4b sRockColor = {32, 32, 32};
    constexpr float sSandHeight = 10.f;
}

uint32 Terrain::Initialize()
{
    RHIGraphicsPipelineDesc graphicsPipelineDesc;
    std::string spvFilePath = "Shaders/Game/CubeTarrain.spv";
    graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
    graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
    graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
    graphicsPipelineDesc.DynamicStates.CullMode = RHICullMode::None;
    graphicsPipelineDesc.DynamicStates.DepthStates = RHIDepthStates::ForOpaqueDraw();

    // The first index of each triangle supplies its flat normal from CubeFaces.slangh.
    const std::vector<uint32> cubeIndices =
    {
        0, 3, 6, 0, 4, 3, // +X
        1, 3, 4, 1, 5, 3, // +Y
        2, 3, 5, 2, 6, 3  // +Z
    };
	
    Primitives.SetIndices(cubeIndices);
    Primitives.SetGraphicsPipeline(graphicsPipelineDesc);
    
    GenerateTerrain();
    
    return TerrainHeight;
}

void Terrain::GenerateTerrain()
{
    Colors.reserve(TerrainSizeX * TerrainSizeY * TerrainHeight);
    Primitives.Reserve(TerrainSizeX * TerrainSizeY * TerrainHeight);
    double timeStamp = Time::GetTimeStamp();
    int seed = static_cast<int>((timeStamp - std::trunc(timeStamp)) * 1000.f);
    for (uint32 x = 0; x < TerrainSizeX; ++x)
    {
        for (uint32 y = 0; y < TerrainSizeY; ++y)
        {
            float noise = Noise::PerlinNoise2D(Vector2f(x, y), TerrainHeight, 8, 1.f, 1.f, true , seed);
            float height = noise * TerrainHeight;
            Primitives.AddInstance({static_cast<float>(x),static_cast<float>(y),std::truncf(height)});
            Colors.emplace_back(height <= sSandHeight ? sSandColor : sRockColor);
        }
    }
    Primitives.ReserveCustomData(Colors.size());
    Primitives.SetCustomData(Colors.data(), ByteSize(Colors));
}

void Terrain::Render()
{
    Renderer::GetInstance()->DrawPrimitiveInstanced(Primitives);
}
