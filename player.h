// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  player.h  (OWNER: Member 2)
//  The player: its model, position, facing direction, time-based
//  movement (WASD + arrow keys) and the scene boundaries.
// =====================================================================
#ifndef PLAYER_H
#define PLAYER_H

#include <GLFW/glfw3.h>
#include "scene.h"

// player state: everyone may READ it (cameras, flashlight, interactions)
glm::vec3 playerPos   = glm::vec3(0.0f, 0.0f, 3.0f);   // feet, on the ground
float     playerYaw   = -90.0f;                         // degrees, -90 = looking towards -z
float     playerPitch = 0.0f;                           // degrees, arrow up / down
bool      playerLocked = false;                         // true while an interaction plays

SceneObject playerBody;

// the direction the player is facing, flat on the ground
glm::vec3 playerFrontXZ()
{
    return glm::normalize(glm::vec3(cos(glm::radians(playerYaw)), 0.0f, sin(glm::radians(playerYaw))));
}

// the direction the player is looking, including pitch (for the first-person camera)
glm::vec3 playerLookDir()
{
    glm::vec3 front;
    front.x = cos(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    front.y = sin(glm::radians(playerPitch));
    front.z = sin(glm::radians(playerYaw)) * cos(glm::radians(playerPitch));
    return glm::normalize(front);
}

void loadPlayer()
{
    playerBody.model = new Model("models/player/source/man.fbx");
    playerBody.scale = glm::vec3(0.01f);                            // the file is in centimetres: 181 -> 1.81 m tall
}

// called every frame by main.cpp with the bounds of the current scene
void updatePlayer(GLFWwindow* window, float dt, const Bounds& b)
{
    if (playerLocked) return;                                       // an interaction is playing: do not move
    float step = 3.0f * dt;                                         // 3 metres per second x time of the frame
    glm::vec3 front = playerFrontXZ(), right = glm::vec3(-front.z, 0.0f, front.x);   // forward and right directions
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) playerPos += front * step;    // W forward
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) playerPos -= front * step;    // S back
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) playerPos += right * step;    // D right
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) playerPos -= right * step;    // A left
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) playerYaw   += 90.0f * dt;   // arrows turn 90 degrees per second
    if (glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) playerYaw   -= 90.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_UP)    == GLFW_PRESS) playerPitch += 90.0f * dt;
    if (glfwGetKey(window, GLFW_KEY_DOWN)  == GLFW_PRESS) playerPitch -= 90.0f * dt;
    playerPitch = glm::clamp(playerPitch, -80.0f, 80.0f);           // not past straight up / down
    playerPos.x = glm::clamp(playerPos.x, b.minX + 0.5f, b.maxX - 0.5f);   // stay inside the fence (0.5 m away from it)
    playerPos.z = glm::clamp(playerPos.z, b.minZ + 0.5f, b.maxZ - 0.5f);
}

void drawPlayer(const Shader& s)
{
    playerBody.pos = playerPos;
    playerBody.rot = glm::vec3(-90.0f, -playerYaw - 90.0f, 0.0f);   // -90 around x: the file is Z-up. adjust to how the model faces
    drawObject(s, playerBody);
}

#endif
