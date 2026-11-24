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

// TODO (Member 4): add PointLight and SpotLight structs from Lab 5 ch. 6

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;   // set by Mesh::Draw (model.h)
uniform float specularStrength;       // replaces the specular map
uniform float shininess;
uniform vec3 tint;                    // colour-change animations (set by drawObject)

uniform vec3 viewPos;
uniform DirLight dirLight;

// function prototypes
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 tex);

void main()
{
    // properties
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 tex = vec3(texture(texture_diffuse1, TexCoords)) * tint;

    // phase 1: directional lighting
    vec3 result = CalcDirLight(dirLight, norm, viewDir, tex);
    // TODO (Member 4): phase 2 point lights, phase 3 spot light (flashlight)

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
    s.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    s.setVec3("dirLight.ambient", moon * 0.18f);
    s.setVec3("dirLight.diffuse", moon);
    s.setVec3("dirLight.specular", moon * 0.8f);

    // TODO (Member 4): point light per scene (arcade: neon sign, park: lamp post),
    //                  flickering with sin(time)
    // TODO (Member 4): spotlight = flashlight at eye, pointing along front (if flashlightOn)
    // TODO (Member 4): if (horror) dim + redden the lights, flicker hard, sway the point light
}

#endif
