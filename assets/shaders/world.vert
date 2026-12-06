#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aInstancePos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec4 clipPlane;
uniform bool useClipPlane;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;
out vec4 ClipSpacePos;

void main()
{
    vec4 worldPos = model * vec4(aPos + aInstancePos, 1.0);
    FragPos = vec3(worldPos);
    Normal = normalize(mat3(transpose(inverse(model))) * aNormal);
    TexCoords = aTexCoords;
    ClipSpacePos = projection * view * worldPos;
    gl_Position = ClipSpacePos;
    gl_ClipDistance[0] = useClipPlane ? dot(worldPos, clipPlane) : 1.0;
}