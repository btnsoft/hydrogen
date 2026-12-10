static float4 gl_Position;
static float3 position;
static float2 v_texCoord;
static float2 uv;
static float4 v_color;
static float4 color;

struct SPIRV_Cross_Input
{
    float3 position : TEXCOORD0;
    float4 color : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct SPIRV_Cross_Output
{
    float2 v_texCoord : TEXCOORD0;
    float4 v_color : TEXCOORD1;
    float4 gl_Position : SV_Position;
};

void hy_main()
{
    gl_Position = float4(position, 1.0f);
    v_texCoord = uv;
    v_color = color;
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
    uv = stage_input.uv;
    color = stage_input.color;
    vert_main();
    SPIRV_Cross_Output stage_output;
    stage_output.gl_Position = gl_Position;
    stage_output.v_texCoord = v_texCoord;
    stage_output.v_color = v_color;
    return stage_output;
}
