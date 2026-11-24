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

#endif
