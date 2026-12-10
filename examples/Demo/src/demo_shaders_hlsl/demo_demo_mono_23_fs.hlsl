cbuffer hy_uniforms : register(b0, space3)
{
    float4 _42_userValue : packoffset(c0);
    float4 _42_add_color : packoffset(c1);
};

Texture2D<float4> base_texture : register(t0, space2);
SamplerState _base_texture_sampler : register(s0, space2);
Texture2D<float4> alpha_texture : register(t1, space2);
SamplerState _alpha_texture_sampler : register(s1, space2);

static float2 result_uv;
static float4 result_color;
static float4 hy_FragColor;
static float2 result_uv2;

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
    float c = ((base.x + base.y) + base.z) / 3.0f;
    return lerp(float4(c, c, c, base.w), base, _42_userValue.x.xxxx);
}

float4 get_base()
{
    float4 base = base_texture.Sample(_base_texture_sampler, result_uv);
    base.w = alpha_texture.Sample(_alpha_texture_sampler, result_uv).x;
    float4 param = base;
    base = modify_base_pre(param);
    float4 _73 = base;
    float _76 = base.w;
    float3 _77 = _73.xyz * _76;
    base.x = _77.x;
    base.y = _77.y;
    base.z = _77.z;
    return base;
}

float4 get_color()
{
    float4 base = get_base();
    float4 res = base * result_color;
    res += (_42_add_color * res.w);
    return res;
}

void frag_main()
{
    hy_FragColor = get_color();
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    result_uv = stage_input.result_uv;
    result_color = stage_input.result_color;
    result_uv2 = stage_input.result_uv2;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.hy_FragColor = hy_FragColor;
    return stage_output;
}
