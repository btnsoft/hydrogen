cbuffer ox_uniforms : register(b0, space3)
{
    float4 _21_sdf_outline_color : packoffset(c0);
    float4 _21_sdf_params : packoffset(c1);
    float4 _21_add_color : packoffset(c2);
};

Texture2D<float4> base_texture : register(t0, space2);
SamplerState _base_texture_sampler : register(s0, space2);
Texture2D<float4> alpha_texture : register(t1, space2);
SamplerState _alpha_texture_sampler : register(s1, space2);

static float4 ox_FragColor;
static float2 result_uv;
static float4 result_color;
static float2 result_uv2;

struct SPIRV_Cross_Input
{
    float4 result_color : TEXCOORD0;
    float2 result_uv : TEXCOORD1;
    float2 result_uv2 : TEXCOORD2;
};

struct SPIRV_Cross_Output
{
    float4 ox_FragColor : SV_Target0;
};

float4 replaced_get_base()
{
    float tx = base_texture.Sample(_base_texture_sampler, result_uv).x;
    float b = min((tx - _21_sdf_params.z) * _21_sdf_params.w, 1.0f);
    float a = clamp((tx - _21_sdf_params.x) * _21_sdf_params.y, 0.0f, 1.0f);
    float4 res = (_21_sdf_outline_color + ((result_color - _21_sdf_outline_color) * a)) * b;
    return res;
}

float4 get_color()
{
    float4 base = replaced_get_base();
    float4 res = base;
    res += (_21_add_color * res.w);
    return res;
}

void frag_main()
{
    ox_FragColor = get_color();
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    result_uv = stage_input.result_uv;
    result_color = stage_input.result_color;
    result_uv2 = stage_input.result_uv2;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.ox_FragColor = ox_FragColor;
    return stage_output;
}
