struct ParticlePushConstants
{
    uint EmitterIndex;
    float4 Color;
    float4 BillboardingSize; // xy = size, zw = unused
};

struct PSInput
{
    float2 uv : TEXCOORD0;
    float4 position : SV_Position;
};

struct PSOutput
{
    float4 outColor : SV_Target0;
};

[[vk::push_constant]]
ParticlePushConstants Push;

[shader("fragment")]
PSOutput main(PSInput input)
{
    PSOutput output;

    output.outColor = Push.Color;

    return output;
}