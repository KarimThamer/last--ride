// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  debugcam.h : a free "fly" camera for TESTING ONLY (key C toggles it).
//  Lets Wafaa and Alia fly around their scene and check the models
//  before the real player cameras exist. Uses Lab 5's camera.h.
//    W / S / A / D   fly forward / back / left / right
//    arrow keys      look around
//    Space / Ctrl    up / down        Shift   faster
//    5 6 7 8         start interaction 0 1 2 3 of the current scene (test)
//  Turn it off by default (debugCamOn = false) once views.h is finished.
// =====================================================================
#ifndef DEBUGCAM_H
#define DEBUGCAM_H

#include <GLFW/glfw3.h>
#include "camera.h"

bool debugCamOn = true;    // ON until the real cameras are ready
Camera debugCam(glm::vec3(2.0f, 1.7f, 3.0f), -150.0f, -10.0f);   // near the entrance, looking at the left wall

void updateDebugCam(GLFWwindow* window, float dt)
{
    float speed = (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) ? 3.0f : 1.0f;
    debugCam.MovementSpeed = 4.0f;
    float step = dt * speed;
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) debugCam.ProcessKeyboard(FORWARD, step);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) debugCam.ProcessKeyboard(BACKWARD, step);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) debugCam.ProcessKeyboard(LEFT, step);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) debugCam.ProcessKeyboard(RIGHT, step);
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)        debugCam.Position.y += 4.0f * step;
    if (glfwGetKey(window, GLFW_KEY_LEFT_CONTROL) == GLFW_PRESS) debugCam.Position.y -= 4.0f * step;

    // arrow keys turn the camera (90 degrees per second), reusing the mouse function
    float turn = 90.0f * dt / debugCam.MouseSensitivity;
    float dx = 0.0f, dy = 0.0f;
    if (glfwGetKey(window, GLFW_KEY_LEFT)  == GLFW_PRESS) dx -= turn;
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) dx += turn;
    if (glfwGetKey(window, GLFW_KEY_UP)    == GLFW_PRESS) dy += turn;
    if (glfwGetKey(window, GLFW_KEY_DOWN)  == GLFW_PRESS) dy -= turn;
    if (dx != 0.0f || dy != 0.0f) debugCam.ProcessMouseMovement(dx, dy);

    // TEST KEYS 5 6 7 8: start interaction 0 1 2 3 of the current scene directly,
    // without walking up and pressing E (the real E system is in views.h)
    static bool wasDown[4] = { false, false, false, false };
    for (int i = 0; i < 4; i++)
    {
        bool down = glfwGetKey(window, GLFW_KEY_5 + i) == GLFW_PRESS;
        if (down && !wasDown[i])                    // react once per press
        {
            if (currentScene == 0) startArcadeInteraction(i);
            else                   startParkInteraction(i);
        }
        wasDown[i] = down;
    }
}

#endif
