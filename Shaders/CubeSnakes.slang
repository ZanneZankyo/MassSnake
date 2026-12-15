#include "CubeFaces.slangh"
#include "SnakeLightGrid.slangh"
#include "DistanceFog.slangh"

static const float3 gLightDirection = normalize(float3(-2.f, 1.f, -2.f));
static const float3 gToLight = -gLightDirection;
static const float ambientColorScalar = 0.1f;
static const float headEmission = 1.f;
static const float pointLightIntensity = 1.f;
static const float directionalLightIntensity = 0.4f;

struct VSOutput
{
    float4 Position : SV_Position;
    nointerpolation float3 Normal;
    nointerpolation float3 Color;
};

float4 LoadSnakeColor(ByteAddressBuffer buffer, uint index)
{
    return UnpackColor(buffer.Load(sizeof(SnakeLightGridHeader) + index * sizeof(uint)));
}

float3 EvaluatePointLights(ByteAddressBuffer buffer, float3 faceCenter, float3 normal)
{
    const SnakeLightGridHeader grid = buffer.Load<SnakeLightGridHeader>(0);
    // A face can extend past the pool edge. All light centers lie inside the pool.
    int3 cell = int3(floor((faceCenter - grid.Origin) / SnakeLightCellSize));
    cell = clamp(cell, int3(0), grid.Dimensions - 1);
    const uint cellIndex = (cell.z * grid.Dimensions.y + cell.y) * grid.Dimensions.x + cell.x;
    const uint2 range = buffer.Load2(grid.CellStartOffset + cellIndex * sizeof(uint));

    const float radiusSquared = SnakeLightRadius * SnakeLightRadius;
    float3 lighting = 0.f;
    for (uint i = range.x; i < range.y; ++i)
    {
        const uint lightIndex = buffer.Load(grid.LightIndexOffset + i * sizeof(uint));
        const float3 toLight = LoadInstanceData(lightIndex).WorldPosition - faceCenter;
        const float distanceSquared = dot(toLight, toLight);
        const float projectedDistance = dot(normal, toLight);
        if (distanceSquared >= radiusSquared || projectedDistance <= 0.f)
            continue;

        const float NoL = projectedDistance * rsqrt(max(distanceSquared, 1e-6f));
        const float falloff = 1.f - distanceSquared / radiusSquared;
        lighting += LoadSnakeColor(buffer, lightIndex).rgb * (NoL * falloff * falloff);
    }
    return lighting * pointLightIntensity;
}

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    const InstanceData data = LoadInstanceData(instanceIndex);
    VSOutput output;
    TransformCameraFacingCubeVertex(vertexIndex, data, output.Position, output.Normal);
    output.Color = 0.f;
    // Each face's two triangles share one provoking vertex.
    if (vertexIndex < 3)
    {
        ByteAddressBuffer buffer = gBuffers[NonUniformResourceIndex(gDrawResources.InstanceCustomDataBufferIndex)];
        const float4 color = LoadSnakeColor(buffer, instanceIndex);
        const float3 faceCenter = data.WorldPosition + output.Normal * (0.5f * abs(data.UniformScale));
        const float3 pointLighting = EvaluatePointLights(buffer, faceCenter, output.Normal);
        const float directional = max(dot(output.Normal, gToLight), 0.f) * directionalLightIntensity;
        output.Color = color.rgb * (ambientColorScalar + directional + pointLighting + color.a * headEmission);
    }
    return output;
}

[shader("fragment")]
float4 MainPS(VSOutput vertexInput) : SV_Target
{
    float3 postColor = DistanceFog(vertexInput.Color, vertexInput.Position);
    return float4(postColor, 1.0);
}
