// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  lighting.h  (OWNER: Member 4)
//  The lit shader (Lab 5 ch. 6 adapted for imported models) and all
//  light uniforms for both scenes, including the horror light effects.
// =====================================================================
#ifndef LIGHTING_H
#define LIGHTING_H

#include "scene.h"

// ---------------------------------------------------------------------
// shaders
// ---------------------------------------------------------------------
// vertex shader: same as Lab 5
const char* lightingVS = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoords = aTexCoords;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

// fragment shader: Lab 5 ch. 6 with the model's texture instead of material maps
const char* lightingFS = R"(
#version 330 core
out vec4 FragColor;

struct DirLight {
    vec3 direction;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;

    float constant;
    float linear;
    float quadratic;

    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;   // set by Mesh::Draw (model.h)
uniform float specularStrength;       // replaces the specular map
uniform float shininess;
uniform vec3 tint;                    // colour-change animations (set by drawObject)

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform PointLight pointLight;
uniform SpotLight spotLight;

// function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 tex);
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 tex);
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 tex);

void main()
{
    // properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 tex = vec3(texture(texture_diffuse1, TexCoords)) * tint;

    // phase 1: directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir, tex);
    // phase 2: point light
    result += CalcPointLight(pointLight, norm, FragPos, viewDir, tex);
    // phase 3: spot light (flashlight)
    result += CalcSpotLight(spotLight, norm, FragPos, viewDir, tex);

    FragColor = vec4(result, 1.0);
}

// calculates the color when using a directional light.
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 tex)
{
    vec3 lightDir = normalize(-light.direction);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // combine results
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * specularStrength;
    return (ambient + diffuse + specular);
}

// calculates the color when using a point light.
vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 tex)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // combine results
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * specularStrength;
    ambient *= attenuation;
    diffuse *= attenuation;
    specular *= attenuation;
    return (ambient + diffuse + specular);
}

// calculates the color when using a spot light.
vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 tex)
{
    vec3 lightDir = normalize(light.position - fragPos);
    // diffuse shading
    float diff = max(dot(normal, lightDir), 0.0);
    // specular shading
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    // attenuation
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    // spotlight intensity
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    // combine results
    vec3 ambient = light.ambient * tex;
    vec3 diffuse = light.diffuse * diff * tex;
    vec3 specular = light.specular * spec * specularStrength;
    ambient *= attenuation * intensity;
    diffuse *= attenuation * intensity;
    specular *= attenuation * intensity;
    return (ambient + diffuse + specular);
}
)";

// ---------------------------------------------------------------------
// light state
// ---------------------------------------------------------------------
bool  flashlightOn = true;   // F key (main.cpp calls toggleFlashlight)
float lightLevel   = 1.0f;   // L key cycles it (main.cpp calls cycleLightLevel)

void toggleFlashlight() { flashlightOn = !flashlightOn; }
void cycleLightLevel()  { lightLevel = (lightLevel >= 1.4f) ? 0.4f : lightLevel + 0.5f; }

// set every light uniform for the current scene.
//   eye / front : the camera, used for viewPos and (later) the flashlight
void setLights(const Shader& s, const glm::vec3& eye, const glm::vec3& front, float time)
{
    s.setVec3("viewPos", eye);
    s.setFloat("specularStrength", 0.3f);
    s.setFloat("shininess", 32.0f);

    // directional light: cold, dim moonlight (same direction in both scenes)
    glm::vec3 moon = (currentScene == 0) ? glm::vec3(0.45f, 0.45f, 0.6f)    // arcade: through windows
                                         : glm::vec3(0.55f, 0.55f, 0.7f);   // park: open sky
    moon *= lightLevel;

    // point light: pink neon sign in the arcade, warm lamp post in the park
    glm::vec3 lampPos = glm::vec3(5.8f, 2.5f, 0.0f);
    glm::vec3 lampColor = glm::vec3(1.0f, 0.2f, 0.8f);
    if (currentScene == 1)
    {
        lampPos = glm::vec3(2.5f, 3.0f, 0.5f);
        lampColor = glm::vec3(1.0f, 0.8f, 0.5f);
    }
    // soft flicker
    float flicker = 0.8f + 0.2f * sin(time * 3.0f);

    // flashlight colour
    glm::vec3 torch = glm::vec3(1.0f, 1.0f, 0.9f);

    // horror: everything dim and red, the lamp flickers hard and swings
    if (horror)
    {
        moon = moon * 0.3f;
        lampColor = glm::vec3(1.0f, 0.0f, 0.0f);
        torch = glm::vec3(0.6f, 0.1f, 0.1f);
        if (sin(time * 20.0f) > 0.3f) flicker = 1.0f;
        else flicker = 0.1f;
        lampPos.z = lampPos.z + sin(time) * 1.5f;
    }
    if (!flashlightOn) torch = glm::vec3(0.0f);

    s.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    s.setVec3("dirLight.ambient", moon * 0.18f);
    s.setVec3("dirLight.diffuse", moon);
    s.setVec3("dirLight.specular", moon * 0.8f);

    s.setVec3("pointLight.position", lampPos);
    s.setVec3("pointLight.ambient", lampColor * 0.05f);
    s.setVec3("pointLight.diffuse", lampColor * flicker * lightLevel);
    s.setVec3("pointLight.specular", lampColor * flicker);
    s.setFloat("pointLight.constant", 1.0f);
    s.setFloat("pointLight.linear", 0.09f);
    s.setFloat("pointLight.quadratic", 0.032f);

    s.setVec3("spotLight.position", eye);
    s.setVec3("spotLight.direction", front);
    s.setVec3("spotLight.ambient", 0.0f, 0.0f, 0.0f);
    s.setVec3("spotLight.diffuse", torch);
    s.setVec3("spotLight.specular", torch);
    s.setFloat("spotLight.constant", 1.0f);
    s.setFloat("spotLight.linear", 0.09f);
    s.setFloat("spotLight.quadratic", 0.032f);
    s.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
    s.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(17.5f)));
}

#endif
