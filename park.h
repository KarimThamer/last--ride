// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  park.h  (OWNER: Member 2)
//  Scene 2, the abandoned amusement park lot: its 8 models, their
//  placement, its 4 interaction animations and horror object animations.
// =====================================================================
#ifndef PARK_H
#define PARK_H

#include "scene.h"

// the 8 models of this scene (index names)
enum ParkModel { CAROUSEL, FERRIS_WHEEL, TICKET_BOOTH, BUMPER_CAR, POPCORN_CART, BENCH, TRASH_BIN, LAMP_POST, PARK_COUNT };
SceneObject park[PARK_COUNT];

// the walkable fenced lot (30 x 20)
Bounds parkBounds = { -15.0f, 15.0f, -10.0f, 10.0f };

// the 4 interactive objects, in this order: 0 carousel, 1 ferris wheel, 2 ticket booth, 3 bumper car
Interactable parkTargets[4];
bool  parkActive[4] = { false, false, false, false };
float parkTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };

// load every model ONCE (called by main.cpp after glad is ready)
void loadPark()
{
    // placeholder: the test cube stands where the trash bin will go.
    // TODO (Member 2): replace with the real trash bin, then add the other 7 models
    park[TRASH_BIN].model = new Model("models/test_cube/cube.obj");
    park[TRASH_BIN].pos   = glm::vec3(0.0f, 0.3f, 0.0f);
    park[TRASH_BIN].rot   = glm::vec3(0.0f, 45.0f, 0.0f);
    park[TRASH_BIN].scale = glm::vec3(0.6f);

    // interaction zones (name, position, range, max angle, focus camera position, focus target)
    // TODO (Member 2): set real positions once the models are placed
    parkTargets[0] = { "Carousel",     glm::vec3(-6.0f, 0.0f, -2.0f), 7.0f, 40.0f, glm::vec3(-6.0f, 4.0f,  6.0f), glm::vec3(-6.0f, 1.5f, -2.0f) };
    parkTargets[1] = { "Ferris wheel", glm::vec3( 6.0f, 0.0f, -7.0f), 9.0f, 35.0f, glm::vec3( 6.0f, 5.0f,  5.0f), glm::vec3( 6.0f, 5.0f, -7.0f) };
    parkTargets[2] = { "Ticket booth", glm::vec3(-11.0f, 0.0f, 7.0f), 3.0f, 30.0f, glm::vec3(-8.5f, 1.8f,  7.0f), glm::vec3(-11.0f, 1.4f, 7.0f) };
    parkTargets[3] = { "Bumper car",   glm::vec3( 7.0f, 0.0f,  3.0f), 4.0f, 35.0f, glm::vec3( 7.0f, 2.5f,  7.5f), glm::vec3( 7.0f, 0.5f,  3.0f) };
}

// called by the interaction system when the player presses E on target i
void startParkInteraction(int i) { parkActive[i] = true;  parkTimer[i] = 0.0f; }
// called when the interaction is over: back to the initial state
void resetParkInteraction(int i) { parkActive[i] = false; parkTimer[i] = 0.0f; }

// advance animations every frame
void updatePark(float dt)
{
    for (int i = 0; i < 4; i++)
        if (parkActive[i]) parkTimer[i] += dt;
    // TODO (Member 2): if (horror) animate objects slowly on their own
}

// draw the scene (ground and fence included later)
void drawPark(const Shader& s, float time)
{
    // TODO (Member 2): use parkTimer[i] to build the "extra" matrix of each interactive part
    for (int i = 0; i < PARK_COUNT; i++)
        drawObject(s, park[i]);
}

#endif
