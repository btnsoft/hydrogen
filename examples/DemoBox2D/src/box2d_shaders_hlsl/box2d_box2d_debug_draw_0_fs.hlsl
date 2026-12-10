cbuffer hy_uniforms : register(b0, space3)
{
    float4 _12_color : packoffset(c0);
};


static float4 hy_FragColor;

struct SPIRV_Cross_Output
{
    float4 hy_FragColor : SV_Target0;
};

void frag_main()
{
    hy_FragColor = _12_color;
}

SPIRV_Cross_Output main()
{
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.hy_FragColor = hy_FragColor;
    return stage_output;
}
