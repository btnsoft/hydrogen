cbuffer ox_uniforms : register(b0, space1)
{
    float4 _24_userValue : packoffset(c0);
    row_major float4x4 _24_mat : packoffset(c1);
    float3 _24_msk[4] : packoffset(c5);
};


static float4 gl_Position;
static float3 position;
static float4 result_color;
static float4 color;
static float2 result_uv;
static float2 uv;
static float2 result_uv2;

struct SPIRV_Cross_Input
{
    float3 position : TEXCOORD0;
    float4 color : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct SPIRV_Cross_Output
{
    float4 result_color : TEXCOORD0;
    float2 result_uv : TEXCOORD1;
    float2 result_uv2 : TEXCOORD2;
    float4 gl_Position : SV_Position;
};

void ox_main()
{
    gl_Position = mul(float4(position, 1.0f), _24_mat);
    result_color = color;
    result_uv = uv;
    float a = dot(_24_msk[0], float3(1.0f, position.x, position.y));
    float b = dot(_24_msk[1], float3(1.0f, position.x, position.y));
    result_uv2.x = dot(_24_msk[2], float3(1.0f, a, b));
    result_uv2.y = dot(_24_msk[3], float3(1.0f, a, b));
}

void vert_main()
{
    ox_main();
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
    stage_output.result_color = result_color;
    stage_output.result_uv = result_uv;
    stage_output.result_uv2 = result_uv2;
    return stage_output;
}
