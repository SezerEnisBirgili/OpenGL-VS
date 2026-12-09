#version 330 core
out vec4 FragColor;

in vec2 TexCoords;

uniform sampler2D screenTexture;

void main()
{
    vec2 texel = 1.0 / vec2(textureSize(screenTexture, 0));

    vec2 offsets[9] = vec2[](
        vec2(-texel.x,  texel.y), // top-left
        vec2( 0.0,      texel.y), // top-center
        vec2( texel.x,  texel.y), // top-right
        vec2(-texel.x,  0.0),     // center-left
        vec2( 0.0,      0.0),     // center
        vec2( texel.x,  0.0),     // center-right
        vec2(-texel.x, -texel.y), // bottom-left
        vec2( 0.0,     -texel.y), // bottom-center
        vec2( texel.x, -texel.y)  // bottom-right
    );

    float kernel[9] = float[](
        -1.0, -1.0, -1.0,
        -1.0,  9.0, -1.0,
        -1.0, -1.0, -1.0
    );

    vec3 col = vec3(0.0);
    for (int i = 0; i < 9; i++)
        col += texture(screenTexture, TexCoords + offsets[i]).rgb * kernel[i];

    FragColor = vec4(col, 1.0);
}