
struct ParticleEntry
{
    float4 Position;
    float4 Velocity;
};

struct ParticleUpdatePushConstants
{
    uint EmitterIndex;
    uint ParticleCount;
    float DeltaTime;
    float4 Gravity;
};

[[vk::binding(0, 0)]] RWStructuredBuffer<ParticleEntry> ParticleEntryHeap[];

[[vk::push_constant]]
ParticleUpdatePushConstants Push;

[shader("compute")]
[numthreads(64, 1, 1)]
void main(uint3 DispatchThreadID: SV_DispatchThreadID)
{
    uint ParticleIndex = DispatchThreadID.x;

    if (ParticleIndex >= Push.ParticleCount)
    {
        return;
    }

    ParticleEntry Particle = ParticleEntryHeap[Push.EmitterIndex][ParticleIndex];

    Particle.Velocity += Push.Gravity * Push.DeltaTime;

    Particle.Position.xyz += Particle.Velocity.xyz * Push.DeltaTime;

    ParticleEntryHeap[Push.EmitterIndex][ParticleIndex] = Particle;
}
