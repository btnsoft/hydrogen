cbuffer hy_uniforms : register(b0, space1)
{
    row_major float4x4 _21_projection : packoffset(c0);
};


static float4 gl_Position;
static float3 position;

struct SPIRV_Cross_Input
{
    float3 position : TEXCOORD0;
};

struct SPIRV_Cross_Output
{
    float4 gl_Position : SV_Position;
};

void hy_main()
{
    gl_Position = mul(float4(position.xy, 0.0f, 1.0f), _21_projection);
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
    vert_main();
    SPIRV_Cross_Output stage_output;
    stage_output.gl_Position = gl_Position;
    return stage_output;
}
