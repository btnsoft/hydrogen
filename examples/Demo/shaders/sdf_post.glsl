#ifdef PS
lowp vec4 replaced_get_base()
{
    lowp float tx = texture2D(base_texture, result_uv).r;

    lowp float b =   min((tx - sdf_params.z) * sdf_params.w, 1.0);
    lowp float a = clamp((tx - sdf_params.x) * sdf_params.y, 0.0, 1.0);
    lowp vec4 res = (sdf_outline_color + (result_color - sdf_outline_color)*a) * b;

    return res;
}
#endif
