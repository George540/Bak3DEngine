#version 460 core

in vec3 FragPos;

uniform vec3 light_position;
uniform float far_plane;

void main()
{
    gl_FragDepth = length(FragPos - light_position) / far_plane;
}
