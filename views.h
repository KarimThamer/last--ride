// =====================================================================
//  DMET502 - Project 2 : The Last Ride
//  views.h  (OWNER: Member 3)
//  Cameras (first person, third person, top, front, side), the
//  interaction system (range + angle test, focus camera, reset),
//  the 4 on-screen buttons and the horror camera shake.
// =====================================================================
#ifndef VIEWS_H
#define VIEWS_H

#include "scene.h"
#include "player.h"
#include "arcade.h"
#include "park.h"

enum ViewMode { VIEW_FIRST_PERSON, VIEW_THIRD_PERSON, VIEW_TOP, VIEW_FRONT, VIEW_SIDE };
int viewMode = VIEW_THIRD_PERSON;
bool thirdPerson = true;           // what button 4 returns to

// the camera of this frame: read by lighting (viewPos, flashlight)
glm::vec3 camEye   = glm::vec3(0.0f, 1.5f, 4.0f);
glm::vec3 camFront = glm::vec3(0.0f, 0.0f, -1.0f);

// keys 1-4 and the on-screen buttons call this
void setViewMode(int button)
{
    if (button == 1) viewMode = VIEW_TOP;
    if (button == 2) viewMode = VIEW_FRONT;
    if (button == 3) viewMode = VIEW_SIDE;
    if (button == 4)
    {
        // back to normal navigation; pressing it again toggles first <-> third person
        if (viewMode == VIEW_FIRST_PERSON || viewMode == VIEW_THIRD_PERSON) thirdPerson = !thirdPerson;
        viewMode = thirdPerson ? VIEW_THIRD_PERSON : VIEW_FIRST_PERSON;
    }
}

// build this frame's view matrix and fill camEye / camFront
glm::mat4 buildView(float time)
{
    // TEMPORARY fixed camera, so everyone can see their models until the real cameras exist
    // TODO (Member 3): first person  -> eye = playerPos + (0, 1.7, 0), look along playerLookDir()
    // TODO (Member 3): third person  -> eye behind and above the player, target = upper body
    // TODO (Member 3): top / front / side -> fixed cameras that frame the whole current scene
    // TODO (Member 3): during an interaction -> glm::mix towards the target's camPos / camTarget
    // TODO (Member 3): if (horror) add a small sin() shake to camEye
    glm::vec3 target = glm::vec3(0.0f, 0.0f, 0.0f);
    camEye   = glm::vec3(0.0f, 1.5f, 4.0f);
    camFront = glm::normalize(target - camEye);
    return glm::lookAt(camEye, target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 buildProjection(float aspect)
{
    return glm::perspective(glm::radians(45.0f), aspect, 0.1f, 100.0f);
}

// E key: find the nearest object in range AND within its viewing angle, then start it
void tryInteract()
{
    Interactable* targets = (currentScene == 0) ? arcadeTargets : parkTargets;
    // TODO (Member 3): for each of the 4 targets: distance + angle test against playerFrontXZ()
    // TODO (Member 3): pick the nearest valid one, lock the player, start the camera focus,
    //                  then call startArcadeInteraction(i) or startParkInteraction(i)
    (void)targets;
}

// every frame: run the focus-in -> animate -> focus-out state machine
void updateInteractions(float dt)
{
    // TODO (Member 3): after INTERACT_TIME call resetArcadeInteraction(i) / resetParkInteraction(i)
    //                  and set playerLocked = false
}

// the 4 on-screen buttons (Top, Front, Side, Perspective), drawn last, in screen space
void loadButtons()
{
    // TODO (Member 3): button shader + quad VAO (+ label textures)
}

void drawButtons()
{
    // TODO (Member 3): draw 4 quads, highlight the active view
}

#endif
