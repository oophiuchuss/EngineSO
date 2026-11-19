struct PSInput
{
    float2 uv : TEXCOORD0;
    float4 position : SV_Position;
};

struct PSOutput
{
    float4 outColor : SV_Target0;
};


[shader("fragment")]
PSOutput main(PSInput input)
{
    PSOutput output;

    output.outColor = float4(0.5, 1.0, 0.5, 1.0);

    return output;
}