Texture2D<float4> s_texture : register(t0, space2);
SamplerState _s_texture_sampler : register(s0, space2);

static float4 ox_FragColor;
static float2 v_texCoord;

struct SPIRV_Cross_Input
{
    float2 v_texCoord : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 ox_FragColor : SV_Target0;
};

void frag_main()
{
    ox_FragColor = s_texture.Sample(_s_texture_sampler, v_texCoord);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    v_texCoord = stage_input.v_texCoord;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.ox_FragColor = ox_FragColor;
    return stage_output;
}
