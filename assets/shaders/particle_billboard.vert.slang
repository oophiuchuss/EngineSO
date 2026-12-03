import CameraUBO;

struct ParticleEntry
{
    float4 Position;
    float4 Velocity;
};

struct ParticlePushConstants
{
    uint EmitterIndex;
    float4 Color;
    float4 BillboardingSize; // xy = size, zw = unused
};

struct VSInput
{
    int VertexID : SV_VertexID;
    int InstanceID : SV_InstanceID;
};

struct VSOutput
{
    float4 Position : SV_Position;
};

static const float2 Corners[6] = {
    float2(-0.5, -0.5), float2( 0.5, -0.5), float2(-0.5,  0.5),
    float2(-0.5,  0.5), float2( 0.5, -0.5), float2( 0.5,  0.5)
};


[[vk::binding(0, 0)]] ConstantBuffer<CameraUBO> uCamera;

[[vk::binding(0, 1)]] StructuredBuffer<ParticleEntry> ParticleEntriesHeap[];

[[vk::push_constant]]
ParticlePushConstants Push;

[shader("vertex")]
VSOutput main(VSInput input)
{
    VSOutput output;

    const StructuredBuffer<ParticleEntry> ParticleEntries = ParticleEntriesHeap[Push.EmitterIndex];
    const ParticleEntry Particle = ParticleEntries[input.InstanceID];
    
    const float2 Corner = Corners[input.VertexID];

    float3 WorldPosition = Particle.Position.xyz + uCamera.CameraRightWS.xyz * (Corner.x * Push.BillboardingSize.x) + uCamera.CameraUpWS.xyz * (Corner.y * Push.BillboardingSize.y);

    output.Position = mul(uCamera.ViewProj, float4(WorldPosition, 1.0));

    return output;
}