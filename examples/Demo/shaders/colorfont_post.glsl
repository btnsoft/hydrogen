uniform lowp vec4 _black;
uniform lowp vec4 _white;
lowp vec4 modify_base(lowp vec4 base)
{
    lowp vec4 black = vec4(_black.rgb, result_color.a);
    lowp vec4 white = result_color;
    return mix(white, black, base.r) * base.a;
}
