cbuffer hy_uniforms : register(b0, space3)
{
    float4 _41_userValue : packoffset(c0);
    float4 _41_clip_mask : packoffset(c1);
    float4 _41_add_color : packoffset(c2);
};

Texture2D<float4> base_texture : register(t0, space2);
SamplerState _base_texture_sampler : register(s0, space2);
Texture2D<float4> alpha_texture : register(t2, space2);
SamplerState _alpha_texture_sampler : register(s2, space2);
Texture2D<float4> mask_texture : register(t1, space2);
SamplerState _mask_texture_sampler : register(s1, space2);

static float2 result_uv;
static float2 result_uv2;
static float4 result_color;
static float4 hy_FragColor;

struct SPIRV_Cross_Input
{
    float4 result_color : TEXCOORD0;
    float2 result_uv : TEXCOORD1;
    float2 result_uv2 : TEXCOORD2;
};

struct SPIRV_Cross_Output
{
    float4 hy_FragColor : SV_Target0;
};

float4 modify_base_pre(float4 base)
{
    float4 inverted = 1.0f.xxxx - base;
    float4 res = lerp(inverted * base.w, base, _41_userValue.x.xxxx);
    return float4(res.xyz, base.w);
}

float4 get_base()
{
    float4 base = base_texture.Sample(_base_texture_sampler, result_uv);
    base.w = alpha_texture.Sample(_alpha_texture_sampler, result_uv).x;
    float4 param = base;
    base = modify_base_pre(param);
    float4 _80 = base;
    float _83 = base.w;
    float3 _84 = _80.xyz * _83;
    base.x = _84.x;
    base.y = _84.y;
    base.z = _84.z;
    return base;
}

float2 my_step(float2 a, float2 b)
{
    return step(a, b);
}

float4 get_color()
{
    float4 base = get_base();
    float4 mask = mask_texture.Sample(_mask_texture_sampler, result_uv2);
    float mask_alpha = mask.w + 0.001000000047497451305389404296875f;
    float2 param = _41_clip_mask.xy;
    float2 param_1 = result_uv2;
    float2 sc1 = my_step(param, param_1);
    float2 param_2 = result_uv2;
    float2 param_3 = _41_clip_mask.zw;
    float2 sc2 = my_step(param_2, param_3);
    float m = (((mask_alpha * sc1.x) * sc1.y) * sc2.x) * sc2.y;
    base *= m;
    float4 res = base * result_color;
    res += (_41_add_color * res.w);
    return res;
}

void frag_main()
{
    hy_FragColor = get_color();
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    result_uv = stage_input.result_uv;
    result_uv2 = stage_input.result_uv2;
    result_color = stage_input.result_color;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.hy_FragColor = hy_FragColor;
    return stage_output;
}
