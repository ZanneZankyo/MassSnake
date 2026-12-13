#include "CubeFaces.slangh"

struct VSOutput
{
    float4 Position : SV_Position;
    nointerpolation float3 Normal;
    nointerpolation float3 Color;
};

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    const InstanceData data = LoadInstanceData(instanceIndex);
    VSOutput output;
    TransformCameraFacingCubeVertex(vertexIndex, data, output.Position, output.Normal);
    output.Color = UnpackColor(LoadInstanceCustomData(instanceIndex)).rgb;
    return output;
}

static float3 gLightDirection = normalize(float3(-1.f, 1.f, -1.f));
static float3 gToLight = -gLightDirection;
static float ambientColorScalar = 0.1f;

[shader("fragment")]
float4 MainPS(VSOutput vertexInput) : SV_Target
{
    float3 color = vertexInput.Color;
    float NoL = max(dot(vertexInput.Normal, gToLight), 0.f);
    return float4(color * (NoL + ambientColorScalar), 1.0);
}
