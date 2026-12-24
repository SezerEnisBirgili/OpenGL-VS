#version 330 core

in vec2 TexCoords;

struct Material 
{
	sampler2D diffuse;
	float alphaCutOff;
};

uniform Material material;

void main() 
{
	if(texture(material.diffuse, TexCoords).a < material.alphaCutOff) discard;
}