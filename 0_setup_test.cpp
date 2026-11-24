// =====================================================================
//  DMET502 - Project 2
//  0. Setup test: proves Assimp + stb_image + mesh.h/model.h work.
//  Loads models/test_cube/cube.obj and draws it textured and lit.
//  When your own main.cpp is ready: right-click this file ->
//  Properties -> Excluded From Build = Yes (only ONE main() may build).
// =====================================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"

#define STB_IMAGE_IMPLEMENTATION   // exactly once in the whole project, right before model.h
#include "model.h"                 // model.h includes stb_image.h

#include <iostream>
#include <string>

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

const char* modelVS = R"(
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

const char* modelFS = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform sampler2D texture_diffuse1;   // name set by Mesh::Draw
uniform vec3 lightDir;

void main()
{
    vec3 tex = vec3(texture(texture_diffuse1, TexCoords));
    float diff = max(dot(normalize(Normal), normalize(-lightDir)), 0.0);
    FragColor = vec4((0.2 + 0.8 * diff) * tex, 1.0);
}
)";

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

int main(int argc, char** argv)
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Setup test: Assimp + stb_image", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }
    glEnable(GL_DEPTH_TEST);

    Shader modelShader(modelVS, modelFS);

    // Lab 4: load the model once, before the render loop
    Model testCube("models/test_cube/cube.obj");
    if (testCube.meshes.empty())
        std::cout << "SETUP TEST FAILED: model did not load (check the working directory)" << std::endl;
    else
        std::cout << "SETUP TEST OK: Assimp + stb_image + model.h are working" << std::endl;

    // optional: "--smoke" closes the window after 2 seconds (used to test the build)
    bool smoke = (argc > 1 && std::string(argv[1]) == "--smoke");

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS || (smoke && glfwGetTime() > 2.0))
            glfwSetWindowShouldClose(window, true);

        glClearColor(0.07f, 0.06f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        modelShader.use();
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 1.2f, 3.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        modelShader.setMat4("projection", projection);
        modelShader.setMat4("view", view);
        modelShader.setVec3("lightDir", -0.4f, -1.0f, -0.6f);

        // each model gets its own model matrix: translate, rotate, scale
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(0.0f, 0.0f, 0.0f));
        model = glm::rotate(model, (float)glfwGetTime(), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(1.0f));
        modelShader.setMat4("model", model);
        testCube.Draw(modelShader);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
