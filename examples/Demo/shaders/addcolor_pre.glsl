#define MODIFY_BASE_PRE
uniform lowp vec4 userValue;
lowp vec4 modify_base_pre(lowp vec4 base)
{
    return base + userValue * base.a;
}
