cbuffer ox_uniforms : register(b0, space3)
{
    float4 _12_color : packoffset(c0);
};


static float4 ox_FragColor;

struct SPIRV_Cross_Output
{
    float4 ox_FragColor : SV_Target0;
};

void frag_main()
{
    ox_FragColor = _12_color;
}

SPIRV_Cross_Output main()
{
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.ox_FragColor = ox_FragColor;
    return stage_output;
}
