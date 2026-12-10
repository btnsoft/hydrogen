#ifdef VS
uniform mediump mat4 projection;
attribute vec3 position;
void main()
{
    gl_Position = projection * vec4(position.xy, 0.0, 1.0);
}
#endif

#ifdef PS
uniform mediump vec4 color;
void main()
{
    gl_FragColor = color;
}
#endif
