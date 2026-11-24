// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  arcade.h  (OWNER: Member 1)
//  Scene 1, the abandoned arcade: its 8 models, their placement,
//  its 4 interaction animations and its horror object animations.
// =====================================================================
#ifndef ARCADE_H
#define ARCADE_H

#include "scene.h"

// the 8 models of this scene (index names)
enum ArcadeModel { VENDING, ARCADE_MACHINE, CLAW_MACHINE, PINBALL, PRIZE_COUNTER, GAME_CONSOLE, SOFA, NEON_SIGN, ARCADE_COUNT };
SceneObject arcade[ARCADE_COUNT];

// the walkable room (12 x 8)
Bounds arcadeBounds = { -6.0f, 6.0f, -4.0f, 4.0f };

// the 4 interactive objects, in this order: 0 arcade machine, 1 claw, 2 pinball, 3 neon sign
Interactable arcadeTargets[4];
bool  arcadeActive[4] = { false, false, false, false };
float arcadeTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };

// load every model ONCE (called by main.cpp after glad is ready)
void loadArcade()
{
    // placeholder: the test cube stands where the vending machine will go.
    // TODO (Member 1): replace with the real vending machine, then add the other 7 models
    arcade[VENDING].model = new Model("models/test_cube/cube.obj");
    arcade[VENDING].pos   = glm::vec3(0.0f, 0.5f, 0.0f);
    arcade[VENDING].scale = glm::vec3(1.0f);

    // interaction zones (name, position, range, max angle, focus camera position, focus target)
    // TODO (Member 1): set real positions once the models are placed
    arcadeTargets[0] = { "Arcade machine", glm::vec3(-4.0f, 0.0f, -3.3f), 2.0f, 35.0f, glm::vec3(-4.0f, 1.6f, -1.6f), glm::vec3(-4.0f, 1.3f, -3.3f) };
    arcadeTargets[1] = { "Claw machine",   glm::vec3( 1.5f, 0.0f, -3.2f), 1.8f, 30.0f, glm::vec3( 1.5f, 1.8f, -1.6f), glm::vec3( 1.5f, 1.4f, -3.2f) };
    arcadeTargets[2] = { "Pinball",        glm::vec3(-1.5f, 0.0f, -3.2f), 1.8f, 30.0f, glm::vec3(-1.5f, 2.0f, -1.8f), glm::vec3(-1.5f, 0.9f, -3.2f) };
    arcadeTargets[3] = { "Neon sign",      glm::vec3( 5.8f, 2.5f,  0.0f), 3.5f, 40.0f, glm::vec3( 3.0f, 2.0f,  0.0f), glm::vec3( 5.8f, 2.5f,  0.0f) };
}

// called by the interaction system when the player presses E on target i
void startArcadeInteraction(int i) { arcadeActive[i] = true;  arcadeTimer[i] = 0.0f; }
// called when the interaction is over: back to the initial state
void resetArcadeInteraction(int i) { arcadeActive[i] = false; arcadeTimer[i] = 0.0f; }

// advance animations every frame
void updateArcade(float dt)
{
    for (int i = 0; i < 4; i++)
        if (arcadeActive[i]) arcadeTimer[i] += dt;
    // TODO (Member 1): if (horror) animate objects slowly on their own
}

// draw the scene (ground and walls included later)
void drawArcade(const Shader& s, float time)
{
    // TODO (Member 1): use arcadeTimer[i] to build the "extra" matrix or tint of each interactive part
    for (int i = 0; i < ARCADE_COUNT; i++)
        drawObject(s, arcade[i]);
}

#endif
