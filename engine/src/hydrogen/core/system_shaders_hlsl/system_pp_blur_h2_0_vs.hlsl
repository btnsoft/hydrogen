cbuffer hy_uniforms : register(b0, space1)
{
    float _35_step : packoffset(c0);
};


static float4 gl_Position;
static float3 position;
static float4 v_color;
static float4 color;
static float2 v_texCoord;
static float2 uv;
static float2 v_blurTexCoords0;
static float2 v_blurTexCoords1;
static float2 v_blurTexCoords2;
static float2 v_blurTexCoords3;
static float2 v_blurTexCoords4;
static float2 v_blurTexCoords5;
static float2 v_blurTexCoords6;
static float2 v_blurTexCoords7;
static float2 v_blurTexCoords8;
static float2 v_blurTexCoords9;
static float2 v_blurTexCoords10;
static float2 v_blurTexCoords11;
static float2 v_blurTexCoords12;
static float2 v_blurTexCoords13;

struct SPIRV_Cross_Input
{
    float3 position : TEXCOORD0;
    float4 color : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct SPIRV_Cross_Output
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
    float4 gl_Position : SV_Position;
};

void hy_main()
{
    gl_Position = float4(position.xy, 0.0f, 1.0f);
    float z = _35_step;
    v_color = color;
    v_texCoord = uv;
    v_blurTexCoords0 = v_texCoord + float2((-z) * 7.0f, 0.0f);
    v_blurTexCoords1 = v_texCoord + float2((-z) * 6.0f, 0.0f);
    v_blurTexCoords2 = v_texCoord + float2((-z) * 5.0f, 0.0f);
    v_blurTexCoords3 = v_texCoord + float2((-z) * 4.0f, 0.0f);
    v_blurTexCoords4 = v_texCoord + float2((-z) * 3.0f, 0.0f);
    v_blurTexCoords5 = v_texCoord + float2((-z) * 2.0f, 0.0f);
    v_blurTexCoords6 = v_texCoord + float2(-z, 0.0f);
    v_blurTexCoords7 = v_texCoord + float2(z, 0.0f);
    v_blurTexCoords8 = v_texCoord + float2(z * 2.0f, 0.0f);
    v_blurTexCoords9 = v_texCoord + float2(z * 3.0f, 0.0f);
    v_blurTexCoords10 = v_texCoord + float2(z * 4.0f, 0.0f);
    v_blurTexCoords11 = v_texCoord + float2(z * 5.0f, 0.0f);
    v_blurTexCoords12 = v_texCoord + float2(z * 6.0f, 0.0f);
    v_blurTexCoords13 = v_texCoord + float2(z * 7.0f, 0.0f);
}

void vert_main()
{
    hy_main();
    gl_Position.y = -gl_Position.y;
    gl_Position.z = 0.0f;
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    position = stage_input.position;
    color = stage_input.color;
    uv = stage_input.uv;
    vert_main();
    SPIRV_Cross_Output stage_output;
    stage_output.gl_Position = gl_Position;
    stage_output.v_color = v_color;
    stage_output.v_texCoord = v_texCoord;
    stage_output.v_blurTexCoords0 = v_blurTexCoords0;
    stage_output.v_blurTexCoords1 = v_blurTexCoords1;
    stage_output.v_blurTexCoords2 = v_blurTexCoords2;
    stage_output.v_blurTexCoords3 = v_blurTexCoords3;
    stage_output.v_blurTexCoords4 = v_blurTexCoords4;
    stage_output.v_blurTexCoords5 = v_blurTexCoords5;
    stage_output.v_blurTexCoords6 = v_blurTexCoords6;
    stage_output.v_blurTexCoords7 = v_blurTexCoords7;
    stage_output.v_blurTexCoords8 = v_blurTexCoords8;
    stage_output.v_blurTexCoords9 = v_blurTexCoords9;
    stage_output.v_blurTexCoords10 = v_blurTexCoords10;
    stage_output.v_blurTexCoords11 = v_blurTexCoords11;
    stage_output.v_blurTexCoords12 = v_blurTexCoords12;
    stage_output.v_blurTexCoords13 = v_blurTexCoords13;
    return stage_output;
}
