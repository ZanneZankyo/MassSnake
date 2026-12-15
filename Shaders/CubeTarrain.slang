#include "ShaderCore.slangh"
#include "DistanceFog.slangh"

struct VSOutput
{
    float4 Position : SV_Position;
    nointerpolation float3 Color;
};

static const float3 gLightDirection = normalize(float3(-1.f, 1.f, -1.f));
static const float3 gToLight = -gLightDirection;
static const float ambientColorScalar = 0.1f;
static const float directionalLightIntensity = 0.4f;

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    const InstanceData data = LoadInstanceData(instanceIndex);
    VSOutput output;
    output.Position = LocalToClip(LoadVertex(vertexIndex), data);
    output.Color = 0.f;

    // Both triangles use the first of the quad's four vertices as the provoking vertex.
    if (vertexIndex % 4 == 0)
    {
        const uint face = LoadInstanceCustomData(vertexIndex / 4);
        const uint normalIndex = face >> 24; // +X, -X, +Y, -Y, +Z, -Z
        float3 localNormal = 0.f;
        localNormal[normalIndex >> 1] = (normalIndex & 1) != 0 ? -1.f : 1.f;
        const float3 normal = RotateByQuaternion(localNormal, data.Quaternion);
        const float NoL = max(dot(normal, gToLight), 0.f);
        output.Color = UnpackColor(face).rgb * (ambientColorScalar + NoL * directionalLightIntensity);
    }
    return output;
}

[shader("fragment")]
float4 MainPS(VSOutput vertexInput) : SV_Target
{
    float3 postColor = DistanceFog(vertexInput.Color, vertexInput.Position);
    return float4(postColor, 1.0);
}
