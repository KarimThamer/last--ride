// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  scene.h : the SHARED CONTRACT. Every other file includes this.
//  Agree on it together; after that, change it only after telling
//  the whole team (everyone's code depends on these names).
// =====================================================================
#ifndef SCENE_H
#define SCENE_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"

// ---------------------------------------------------------------------
// shared state: everyone may READ these; only the owner WRITES them
// ---------------------------------------------------------------------
int  currentScene = 0;              // 0 = arcade, 1 = park      (written by main.cpp: F1 / F2)
bool horror = false;                // horror mode on / off       (written by main.cpp: H)
const float INTERACT_TIME = 4.0f;   // seconds one interaction animation lasts

// one placed model in a scene: its own model matrix (translate, rotate, scale)
struct SceneObject
{
    Model*    model = nullptr;       // nullptr = not loaded yet -> skipped when drawing
    glm::vec3 pos   = glm::vec3(0.0f);
    glm::vec3 rot   = glm::vec3(0.0f);  // degrees around x, y, z
    glm::vec3 scale = glm::vec3(1.0f);
};

// one interactive object: where it is, its own trigger zone and its own focus camera
struct Interactable
{
    const char* name;
    glm::vec3   pos;        // centre of the object (on the ground)
    float       range;      // player must be closer than this
    float       maxAngle;   // ... and facing it within this many degrees
    glm::vec3   camPos;     // camera position while the object is animating
    glm::vec3   camTarget;  // what that camera looks at
};

// the walkable rectangle of a scene (player is clamped inside it)
struct Bounds
{
    float minX, maxX, minZ, maxZ;
};

// model matrix of a placed object: translate -> rotate (y, x, z) -> scale
glm::mat4 objectMatrix(const SceneObject& o)
{
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, o.pos);
    model = glm::rotate(model, glm::radians(o.rot.y), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(o.rot.x), glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::rotate(model, glm::radians(o.rot.z), glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, o.scale);
    return model;
}

// draw a placed object.
//   extra : an additional local transform for animation (e.g. a part sliding or spinning)
//   tint  : colour multiplier for colour-change animations (1,1,1 = normal)
void drawObject(const Shader& s, const SceneObject& o,
                const glm::mat4& extra = glm::mat4(1.0f),
                const glm::vec3& tint = glm::vec3(1.0f))
{
    if (o.model == nullptr) return;
    s.setMat4("model", objectMatrix(o) * extra);
    s.setVec3("tint", tint);
    o.model->Draw(s);
}

// ---------------------------------------------------------------------
// flat surfaces: floors, walls, ceilings, ground (shared by both scenes)
// ---------------------------------------------------------------------
// textures drawn in code, the same way Lab 5 draws its container (no image files)
// a cheap random number in [0, 1) for a pixel (Lab 5's noise)
float noise(int x, int y)
{
    unsigned int h = (unsigned int)x * 374761393u + (unsigned int)y * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return (float)((h ^ (h >> 16)) & 0xFFFF) / 65536.0f;
}

// soft blotches: random values on a coarse grid, blended between grid points.
// wraps every `size` pixels so a repeated (GL_REPEAT) texture has no visible seam
float smoothNoise(int x, int y, int cell, int size, int seed)
{
    int n = size / cell;
    int gx = x / cell, gy = y / cell;
    float fx = (x % cell) / (float)cell, fy = (y % cell) / (float)cell;
    fx = fx * fx * (3.0f - 2.0f * fx);      // smooth the blend
    fy = fy * fy * (3.0f - 2.0f * fy);
    float a = noise(gx % n + seed * 131, gy % n + seed * 71);
    float b = noise((gx + 1) % n + seed * 131, gy % n + seed * 71);
    float c = noise(gx % n + seed * 131, (gy + 1) % n + seed * 71);
    float d = noise((gx + 1) % n + seed * 131, (gy + 1) % n + seed * 71);
    return glm::mix(glm::mix(a, b, fx), glm::mix(c, d, fx), fy);
}

// write one pixel (colour 0..1) into an RGB array
void setPixel(unsigned char* data, int size, int x, int y, glm::vec3 c)
{
    unsigned char* p = &data[(y * size + x) * 3];
    p[0] = (unsigned char)(glm::clamp(c.r, 0.0f, 1.0f) * 255);
    p[1] = (unsigned char)(glm::clamp(c.g, 0.0f, 1.0f) * 255);
    p[2] = (unsigned char)(glm::clamp(c.b, 0.0f, 1.0f) * 255);
}

// send a size x size RGB array to the GPU as a repeating, mipmapped texture (Lab 5 "T")
unsigned int uploadTexture(unsigned char* data, int size)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] data;
    return textureID;
}

// a w x h rectangle centred at the origin in the XY plane, facing +z.
// the texture repeats repeatU times across and repeatV times up (GL_REPEAT)
unsigned int makeQuad(float w, float h, float repeatU, float repeatV)
{
    float x = w / 2.0f, y = h / 2.0f;
    float vertices[] = {
        // positions      // normals         // texture coords
        -x, -y, 0.0f,     0.0f, 0.0f, 1.0f,  0.0f,    0.0f,
         x, -y, 0.0f,     0.0f, 0.0f, 1.0f,  repeatU, 0.0f,
         x,  y, 0.0f,     0.0f, 0.0f, 1.0f,  repeatU, repeatV,
         x,  y, 0.0f,     0.0f, 0.0f, 1.0f,  repeatU, repeatV,
        -x,  y, 0.0f,     0.0f, 0.0f, 1.0f,  0.0f,    repeatV,
        -x, -y, 0.0f,     0.0f, 0.0f, 1.0f,  0.0f,    0.0f,
    };
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    // same attribute layout as mesh.h: 0 position, 1 normal, 2 texture coords
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
    return VAO;
}

// one placed flat surface
struct Surface
{
    unsigned int VAO;
    unsigned int texture;
    glm::mat4    model;
};

// place a quad: move to pos, then turn it (degrees around x, then y)
Surface makeSurface(unsigned int vao, unsigned int tex, glm::vec3 pos, float rotX, float rotY)
{
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, pos);
    model = glm::rotate(model, glm::radians(rotY), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::rotate(model, glm::radians(rotX), glm::vec3(1.0f, 0.0f, 0.0f));
    return { vao, tex, model };
}

void drawSurface(const Shader& s, const Surface& q)
{
    s.setMat4("model", q.model);
    s.setVec3("tint", glm::vec3(1.0f));
    s.setInt("texture_diffuse1", 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, q.texture);
    glBindVertexArray(q.VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}

#endif
