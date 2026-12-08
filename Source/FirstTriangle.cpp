#include "FirstTriangle.h"
#include "Renderer/Renderer.h"
#include "Renderer/RHI/RHIBuffer.h"
#include "Renderer/RHI/RHICommandBuffer.h"
#include "Renderer/RHI/RHIGraphicsPipeline.h"
#include "Renderer/RHI/RHIShaderModule.h"

FirstTriangle::FirstTriangle()
{
    RHIGraphicsPipelineDesc graphicsPipelineDesc;
    std::string spvFilePath = "Shaders/Engine/Triangle.spv";
    graphicsPipelineDesc.VertexShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Vertex);
    graphicsPipelineDesc.PixelShader = RHIShaderModule::GetOrCreate(spvFilePath, RHIShaderType::Pixel);
    graphicsPipelineDesc.Name = spvFilePath + spvFilePath;
    
    Triangle.SetVertices({{0.5f, 0.5f, 0.0f}, {0.0f, -0.5f, 0.0f}, {-0.5f, 0.5f, 0.0f}});
    Triangle.SetIndices({0,1,2});
    Triangle.SetColors({{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}});
    Triangle.SetGraphicsPipeline(graphicsPipelineDesc);
}

void FirstTriangle::Render()
{
    Renderer::GetInstance()->RegisterRenderCommand([this](Renderer& renderer, RHICommandBuffer& commandBuffer)
    {
        renderer.SetFullScreenView();
        renderer.DrawPrimitive(Triangle);
    });
    
}
