Texture2D<float4> s_texture : register(t0, space2);
SamplerState _s_texture_sampler : register(s0, space2);

static float4 hy_FragColor;
static float2 v_blurTexCoords0;
static float2 v_blurTexCoords1;
static float2 v_blurTexCoords2;
static float2 v_blurTexCoords3;
static float2 v_blurTexCoords4;
static float2 v_blurTexCoords5;
static float2 v_blurTexCoords6;
static float2 v_texCoord;
static float2 v_blurTexCoords7;
static float2 v_blurTexCoords8;
static float2 v_blurTexCoords9;
static float2 v_blurTexCoords10;
static float2 v_blurTexCoords11;
static float2 v_blurTexCoords12;
static float2 v_blurTexCoords13;
static float4 v_color;

struct SPIRV_Cross_Input
{
    float4 v_color : TEXCOORD0;
    float2 v_texCoord : TEXCOORD1;
    float2 v_blurTexCoords0 : TEXCOORD2;
    float2 v_blurTexCoords1 : TEXCOORD3;
    float2 v_blurTexCoords2 : TEXCOORD4;
    float2 v_blurTexCoords3 : TEXCOORD5;
    float2 v_blurTexCoords4 : TEXCOORD6;
    float2 v_blurTexCoords5 : TEXCOORD7;
    float2 v_blurTexCoords6 : TEXCOORD8;
    float2 v_blurTexCoords7 : TEXCOORD9;
    float2 v_blurTexCoords8 : TEXCOORD10;
    float2 v_blurTexCoords9 : TEXCOORD11;
    float2 v_blurTexCoords10 : TEXCOORD12;
    float2 v_blurTexCoords11 : TEXCOORD13;
    float2 v_blurTexCoords12 : TEXCOORD14;
    float2 v_blurTexCoords13 : TEXCOORD15;
};

struct SPIRV_Cross_Output
{
    float4 hy_FragColor : SV_Target0;
};

void frag_main()
{
    hy_FragColor = 0.0f.xxxx;
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords0) * 0.00442991219460964202880859375f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords1) * 0.00895781256258487701416015625f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords2) * 0.02159638702869415283203125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords3) * 0.044368334114551544189453125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords4) * 0.0776744186878204345703125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords5) * 0.115876622498035430908203125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords6) * 0.147308051586151123046875f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_texCoord) * 0.15957690775394439697265625f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords7) * 0.147308051586151123046875f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords8) * 0.115876622498035430908203125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords9) * 0.0776744186878204345703125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords10) * 0.044368334114551544189453125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords11) * 0.02159638702869415283203125f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords12) * 0.00895781256258487701416015625f) * 3.0f);
    hy_FragColor += ((s_texture.Sample(_s_texture_sampler, v_blurTexCoords13) * 0.00442991219460964202880859375f) * 3.0f);
    hy_FragColor = v_color * min(hy_FragColor.w, 1.0f);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    v_blurTexCoords0 = stage_input.v_blurTexCoords0;
    v_blurTexCoords1 = stage_input.v_blurTexCoords1;
    v_blurTexCoords2 = stage_input.v_blurTexCoords2;
    v_blurTexCoords3 = stage_input.v_blurTexCoords3;
    v_blurTexCoords4 = stage_input.v_blurTexCoords4;
    v_blurTexCoords5 = stage_input.v_blurTexCoords5;
    v_blurTexCoords6 = stage_input.v_blurTexCoords6;
    v_texCoord = stage_input.v_texCoord;
    v_blurTexCoords7 = stage_input.v_blurTexCoords7;
    v_blurTexCoords8 = stage_input.v_blurTexCoords8;
    v_blurTexCoords9 = stage_input.v_blurTexCoords9;
    v_blurTexCoords10 = stage_input.v_blurTexCoords10;
    v_blurTexCoords11 = stage_input.v_blurTexCoords11;
    v_blurTexCoords12 = stage_input.v_blurTexCoords12;
    v_blurTexCoords13 = stage_input.v_blurTexCoords13;
    v_color = stage_input.v_color;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.hy_FragColor = hy_FragColor;
    return stage_output;
}
