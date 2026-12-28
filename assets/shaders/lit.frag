#version 330 core

in vec3 Normal;
in vec3 FragPos;
in vec2 TexCoords;
in vec4 ClipSpacePos;

uniform vec3 viewPos;
uniform float ambientStrength;
uniform vec3 ambientColor;
uniform bool pointLightsEnabled;

uniform bool debugFaces;

const int LIGHTING_PHONG = 0;
const int LIGHTING_BLINN = 1;

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    vec3 color;
    float shininess;
    float emissive;
    float alphaCutoff;
    float alpha;
    int lightingMode;
};

struct PointLight {
    vec3 position;
    vec3 color;
    float intensity;

    float constant;
    float linear;
    float quadratic;
};

struct DirLight {
    vec3 direction;
    vec3 color;
    float intensity;
};

#define MAX_POINT_LIGHTS 16
#define MAX_DIR_LIGHTS 4

uniform Material material;

uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;

uniform DirLight dirLights[MAX_DIR_LIGHTS];
uniform int numDirLights;

out vec4 FragColor;

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo, vec3 specTex);
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 albedo, vec3 specTex);

void main()
{
    vec4 texColor = texture(material.diffuse, TexCoords);

    // DEBUG for face culling
    if (debugFaces) {
        FragColor = gl_FrontFacing ? vec4(0.0, 1.0, 0.0, 1.0) : vec4(1.0, 0.0, 0.0, 1.0);
        return;
    }

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 albedo  = texColor.rgb * material.color;
    vec3 specTex = texture(material.specular, TexCoords).rgb;

    vec3 result = ambientStrength * ambientColor * albedo;

    for (int i = 0; i < numDirLights && i < MAX_DIR_LIGHTS; i++) {
        result += CalcDirLight(dirLights[i], norm, viewDir, albedo, specTex);
    }

    if (pointLightsEnabled) {
        for (int i = 0; i < numPointLights && i < MAX_POINT_LIGHTS; i++) {
            result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, albedo, specTex);
        }
    }

    // emissive
    result += albedo * material.emissive;

    FragColor = vec4(result, texColor.a * material.alpha);
}

float CalcPhongSpecular(vec3 lightDir, vec3 normal, vec3 viewDir) 
{
    vec3 reflectDir = reflect(-lightDir, normal);
    return pow(max(dot(viewDir, reflectDir), 0.0), material.shininess);
}

float CalcBlinnSpecular(vec3 lightDir, vec3 normal, vec3 viewDir) 
{
    vec3 halfwayDir = normalize(lightDir + viewDir);
    return pow(max(dot(normal, halfwayDir), 0.0), material.shininess);
}

float CalcSpecular(vec3 lightDir, vec3 normal, vec3 viewDir) 
{
    if (material.shininess <= 0.0) return 0.0;

    if (material.lightingMode == LIGHTING_PHONG) 
    {
        return CalcPhongSpecular(lightDir, normal, viewDir);
    } 
    else if (material.lightingMode == LIGHTING_BLINN) 
    {
        return CalcBlinnSpecular(lightDir, normal, viewDir);
    }
    return 0.0;
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 albedo, vec3 specTex)
{
    vec3 lightDir = normalize(-light.direction);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = CalcSpecular(lightDir, normal, viewDir);

    vec3 radiance = light.color * light.intensity;

    return radiance * (diff * albedo + spec * specTex);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 albedo, vec3 specTex)
{
    vec3 lightDir = normalize(light.position - fragPos);

    float diff = max(dot(normal, lightDir), 0.0);

    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = CalcSpecular(lightDir, normal, viewDir);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 radiance = light.color * light.intensity * attenuation;

    return radiance * (diff * albedo + spec * specTex);
}