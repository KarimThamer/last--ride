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
    // TODO (Member 2): playerBody.model = new Model("models/player/....obj");
}

// called every frame by main.cpp with the bounds of the current scene
void updatePlayer(GLFWwindow* window, float dt, const Bounds& b)
{
    if (playerLocked) return;
    // TODO (Member 2): W/S/A/D move along playerFrontXZ() * speed * dt
    // TODO (Member 2): arrow keys change playerYaw / playerPitch * turnSpeed * dt (clamp pitch)
    // TODO (Member 2): glm::clamp playerPos.x / .z inside b (keep a small margin)
}

void drawPlayer(const Shader& s)
{
    playerBody.pos = playerPos;
    playerBody.rot = glm::vec3(0.0f, -playerYaw - 90.0f, 0.0f);   // adjust to how the model faces
    drawObject(s, playerBody);
}

#endif
