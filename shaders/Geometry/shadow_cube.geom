#version 460 core

layout (triangles) in;
layout (triangle_strip, max_vertices = 18) out;

uniform mat4 face_matrices[6];
uniform int layer_base; // cube_layer * 6

out vec3 FragPos;

void main()
{
    for (int face = 0; face < 6; ++face)
    {
        gl_Layer = layer_base + face;
        for (int i = 0; i < 3; ++i)
        {
            FragPos = gl_in[i].gl_Position.xyz;
            gl_Position = face_matrices[face] * gl_in[i].gl_Position;
            EmitVertex();
        }
        EndPrimitive();
    }
}
