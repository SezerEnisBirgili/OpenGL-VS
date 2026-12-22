#version 330 core
layout (location = 0) in vec3 aPos;

out vec3 TexCoords;

uniform mat4 projection;
uniform mat4 view;

void main()
{
    // tex coordinates are direction vectors of unit cube
    TexCoords = aPos;
    vec4 pos = projection * view * vec4(aPos, 1.0);
    // skybox is always furthest possible distance
    gl_Position = pos.xyww;
}  