#version 330 core

in vec4 ClipSpacePos;

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    vec3 color;
    float shininess;
    float emissive;
    float alphaCutoff;
    float alpha;
    bool isMasked;
    bool isReflective;
};

uniform Material material;

out vec4 FragColor;

void main()
{
    vec2 reflectUV = (ClipSpacePos.xy / ClipSpacePos.w) * 0.5 + 0.5;
    reflectUV = clamp(reflectUV, 0.001, 0.999);

    vec3 reflection = texture(material.diffuse, reflectUV).rgb;
    FragColor = vec4(reflection * material.color, material.alpha);
}