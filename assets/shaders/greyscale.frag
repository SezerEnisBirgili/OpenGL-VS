#version 330 core
out vec4 FragColor;
  
in vec2 TexCoords;

uniform sampler2D screenTexture;

void main()
{  
    vec4 texColor = texture(screenTexture, TexCoords);

    // human sensitive greyscale luminosity
    float grey = dot(texColor.rgb, vec3(0.21, 0.71, 0.07));
    FragColor = vec4(vec3(grey), texColor.a);
}