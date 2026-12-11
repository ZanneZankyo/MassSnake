#include "ShaderCore.slangh"
#include "ShaderUtils.slangh"

struct VSOutput
{
    float4 Position : SV_Position; 
    float3 Normal;
    nointerpolation float3 Color;
};

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    const InstanceData data = LoadInstanceData(instanceIndex);
    const float3 localPosition = LoadVertex(vertexIndex);
    const uint color = LoadInstanceCustomData(instanceIndex);
    
    VSOutput output;
    output.Position = LocalToClip(localPosition, data);
    output.Color = UnpackColor(color).rgb;
    return output;
}

[shader("fragment")]
float4 MainPS(VSOutput vertexInput) : SV_Target
{
    float3 color = vertexInput.Color;
    return float4(color, 1.0);
}