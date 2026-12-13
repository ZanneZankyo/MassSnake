#include "ShaderCore.slangh"
#include "ShaderUtils.slangh"

// Shared corners of the +X, +Y, and +Z faces.
static const float3 cubeVertices[7] = {
    float3( 0.5f,  0.5f,  0.5f),
        float3( 0.5f, -0.5f,  0.5f),
        float3( 0.5f, -0.5f, -0.5f),
        float3( 0.5f,  0.5f, -0.5f),
        float3(-0.5f,  0.5f, -0.5f),
        float3(-0.5f,  0.5f,  0.5f),
        float3(-0.5f, -0.5f,  0.5f)
};

struct VSOutput
{
    float4 Position : SV_Position; 
    float3 Normal;
    nointerpolation float3 Color;
};

[shader("vertex")]
VSOutput MainVS(uint vertexIndex : SV_VertexID, uint instanceIndex : SV_InstanceID)
{
    InstanceData data = LoadInstanceData(instanceIndex);
    data.UniformScale = abs(data.UniformScale);
    
    const float4 inverseRotation = float4(-data.Quaternion.xyz, data.Quaternion.w);
    const float3 localCameraOffset = RotateByQuaternion(gFrameConstants.CameraPosition - data.WorldPosition, inverseRotation);
    const float3 faceSigns = select(localCameraOffset < 0.f, float3(-1.f), float3(1.f));
    
    const float3 corner = cubeVertices[vertexIndex];
    // An odd number of reflections reverses winding. Swapping X and Y restores it.
    const bool reverseWinding = faceSigns.x * faceSigns.y * faceSigns.z < 0.f;
    const float3 localPosition = select(reverseWinding, corner.yxz, corner) * faceSigns;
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