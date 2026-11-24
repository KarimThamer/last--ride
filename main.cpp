// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  main.cpp : the window, the render loop and the keys.
//  It only CALLS the functions of the other files:
//    scene.h    shared contract (everyone)
//    lighting.h shader + lights + horror lights   (Member 4)
//    arcade.h   scene 1                            (Member 1)
//    park.h     scene 2 + player.h                 (Member 2)
//    views.h    cameras, interactions, buttons     (Member 3)
// =====================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION      // exactly once, right before model.h
#include "model.h"

#include "scene.h"
#include "lighting.h"
#include "arcade.h"
#include "park.h"
#include "player.h"
#include "views.h"
#include "debugcam.h"    // testing only: free fly camera (key C)

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);
void processInput(GLFWwindow* window);

// settings
unsigned int scrWidth = 1280;
unsigned int scrHeight = 720;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

int main()
{
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(scrWidth, scrHeight, "The last ride", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetKeyCallback(window, key_callback);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);

    // build and compile our shader program
    // ------------------------------------
    Shader lightingShader(lightingVS, lightingFS);

    // load everything ONCE, before the render loop (after glad!)
    // ----------------------------------------------------------
    loadArcade();
    loadPark();
    loadPlayer();
    loadButtons();

    // render loop
    // -----------
    while (!glfwWindowShouldClose(window))
    {
        // per-frame time logic
        // --------------------
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input + update
        // --------------
        processInput(window);
        if (debugCamOn) updateDebugCam(window, deltaTime);      // WASD flies the test camera
        else            updatePlayer(window, deltaTime, currentScene == 0 ? arcadeBounds : parkBounds);
        updateInteractions(deltaTime);
        if (currentScene == 0) updateArcade(deltaTime);
        else                   updatePark(deltaTime);

        // render
        // ------
        glClearColor(0.02f, 0.02f, 0.04f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 view = buildView(currentFrame);
        if (debugCamOn)
        {
            view = debugCam.GetViewMatrix();
            camEye = debugCam.Position;
            camFront = debugCam.Front;
        }
        glm::mat4 projection = buildProjection((float)scrWidth / (float)scrHeight);

        lightingShader.use();
        lightingShader.setMat4("view", view);
        lightingShader.setMat4("projection", projection);
        setLights(lightingShader, camEye, camFront, currentFrame);

        if (currentScene == 0) drawArcade(lightingShader, currentFrame);
        else                   drawPark(lightingShader, currentFrame);
        if (viewMode != VIEW_FIRST_PERSON) drawPlayer(lightingShader);

        drawButtons();

        // glfw: swap buffers and poll IO events
        // -------------------------------------
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

// held keys (checked every frame); movement keys live in updatePlayer (player.h)
// ------------------------------------------------------------------------------
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
}

// one-shot keys: react once per press, not every frame
// ---------------------------------------------------------
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
    if (action != GLFW_PRESS) return;

    if (key == GLFW_KEY_F1) currentScene = 0;                 // arcade
    if (key == GLFW_KEY_F2) currentScene = 1;                 // park
    if (key == GLFW_KEY_H)  horror = !horror;                 // horror mode
    if (key == GLFW_KEY_F)  toggleFlashlight();
    if (key == GLFW_KEY_L)  cycleLightLevel();
    if (key == GLFW_KEY_E)  tryInteract();
    if (key == GLFW_KEY_1)  setViewMode(1);                   // top
    if (key == GLFW_KEY_2)  setViewMode(2);                   // front
    if (key == GLFW_KEY_3)  setViewMode(3);                   // side
    if (key == GLFW_KEY_4)  setViewMode(4);                   // perspective (1st / 3rd person)
    if (key == GLFW_KEY_C)  debugCamOn = !debugCamOn;         // testing only: free fly camera
}

// glfw: whenever the window size changed this callback function executes
// -----------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    if (width > 0 && height > 0) { scrWidth = width; scrHeight = height; }
}
