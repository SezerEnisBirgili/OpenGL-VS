#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture;
uniform float gammaOffset;

void main()
{
    vec4 texColor = texture(screenTexture, TexCoords);

    // allowed gamma range [0.1, 5.0]
    float gamma = clamp(2.2 + gammaOffset, 0.1, 5.0);

    vec3 correctedRGB = pow(max(texColor.rgb, vec3(0.0)), vec3(1.0 / gamma));

    FragColor = vec4(correctedRGB, texColor.a);
}