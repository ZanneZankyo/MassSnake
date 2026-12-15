#include "ShaderCore.slangh"
#include "DistanceFog.slangh"

struct VSOutput
{
    float4 Position : SV_Position;
    float3 LocalPosition;
    nointerpolation float3 VoxelOffset;
    nointerpolation float4 AlbedoAndLight;
};

static const float3 gLightDirection = normalize(float3(-2.f, 1.f, -2.f));
static const float3 gToLight = -gLightDirection;
static const float ambientColorScalar = 0.1f;
static const float directionalLightIntensity = 0.4f;
static const float gTintRange = 5.f / 255.f;
static const uint gTintSeed = 0x9e3779b9u;

float3 VoxelTint(int3 cell)
{
    const uint3 p = asuint(cell);
    uint h = gTintSeed ^ (p.x * 0x8da6b343u) ^ (p.y * 0xd8163841u) ^ (p.z * 0xcb1ab31fu);
    h = (h ^ (h >> 16)) * 0x7feb352du;
    h = (h ^ (h >> 15)) * 0x846ca68bu;
    h ^= h >> 16;
    return (UnpackColor(h).rgb * 2.f - 1.f) * gTintRange;
}

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    const InstanceData data = LoadInstanceData(instanceIndex);
    VSOutput output;
    output.LocalPosition = LoadVertex(vertexIndex);
    output.Position = LocalToClip(output.LocalPosition, data);
    output.VoxelOffset = 0.f;
    output.AlbedoAndLight = 0.f;
    
    // The two triangles share the first vertex. Only its flat outputs are used.
    if (vertexIndex % 4 == 0)
    {
        const uint face = LoadInstanceCustomData(vertexIndex / 4);
        const uint normalIndex = face >> 24;
        float3 localNormal = 0.f;
        localNormal[normalIndex >> 1] = (normalIndex & 1) != 0 ? -1.f : 1.f;
        // Move half a block into the solid, then convert integer centers to cell bounds.
        output.VoxelOffset = 0.5f - 0.5f * localNormal;
        const float3 normal = RotateByQuaternion(localNormal, data.Quaternion);
        const float NoL = max(dot(normal, gToLight), 0.f);
        output.AlbedoAndLight = float4(UnpackColor(face).rgb, ambientColorScalar + NoL * directionalLightIntensity);
    }
    return output;
}

[shader("fragment")]
float4 MainPS(VSOutput input) : SV_Target
{
    const int3 cell = int3(floor(input.LocalPosition + input.VoxelOffset));
    const float3 albedo = saturate(input.AlbedoAndLight.rgb + VoxelTint(cell));
    const float3 lit = albedo * input.AlbedoAndLight.a;
    return float4(DistanceFog(lit, input.Position), 1.f);
}
