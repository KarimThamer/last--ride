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

// the room: floor, ceiling and 4 walls (12 wide, 8 deep, 3.5 high)
const float ROOM_W = 12.0f, ROOM_D = 8.0f, ROOM_H = 3.5f;
Surface arcadeRoom[6];

// ---------------------------------------------------------------------
// room textures, drawn in code like Lab 5's container (256 x 256 pixels each)
// ---------------------------------------------------------------------
// floor: worn black-and-white checker tiles with dirt stains (one texture = 2 x 2 m)
unsigned int makeArcadeFloorTexture()
{
    const int size = 256, tile = 64;                  // 4 x 4 tiles of 50 cm
    unsigned char* data = new unsigned char[size * size * 3];
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            bool dark = ((x / tile) + (y / tile)) % 2 == 1;
            glm::vec3 c = dark ? glm::vec3(0.07f, 0.07f, 0.08f) : glm::vec3(0.72f, 0.70f, 0.64f);
            c *= 0.9f + 0.1f * noise(x, y);                                    // fine grain
            if (x % tile < 2 || y % tile < 2) c = glm::vec3(0.18f, 0.17f, 0.15f); // grout lines
            float dirt = smoothNoise(x, y, 32, size, 1);                       // big dark stains
            c *= 1.0f - 0.45f * glm::smoothstep(0.45f, 0.9f, dirt);
            c = glm::mix(c, c * glm::vec3(0.85f, 0.75f, 0.6f), 0.5f * smoothNoise(x, y, 64, size, 2)); // yellowed
            setPixel(data, size, x, y, c);
        }
    return uploadTexture(data, size);
}

// wall: dark maroon panel at the bottom, faded arcade stripes at waist height,
// dark painted wall above, with grime streaks running down and peeling paint.
// the texture covers the full wall height (v = 0 floor, v = 1 ceiling)
unsigned int makeArcadeWallTexture()
{
    const int size = 256;
    unsigned char* data = new unsigned char[size * size * 3];
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            float v = y / (float)size;                                   // height on the wall, 0..1
            glm::vec3 c;
            if (v < 0.26f)      c = glm::vec3(0.20f, 0.06f, 0.12f);     // lower panel
            else if (v < 0.30f)                                         // three faded stripes
            {
                float s = (v - 0.26f) / 0.04f;
                c = s < 0.33f ? glm::vec3(0.8f, 0.1f, 0.5f) : s < 0.66f ? glm::vec3(0.1f, 0.7f, 0.7f) : glm::vec3(0.85f, 0.75f, 0.1f);
                c *= 0.55f;
            }
            else                c = glm::vec3(0.16f, 0.16f, 0.20f);     // painted upper wall
            c *= 0.9f + 0.1f * noise(x, y);
            float streak = smoothNoise(x, 0, 8, size, 3);               // varies across only -> vertical streaks
            c *= 1.0f - 0.5f * glm::smoothstep(0.5f, 1.0f, streak) * v; // stronger near the ceiling
            c *= 1.0f - 0.35f * glm::smoothstep(0.55f, 0.9f, smoothNoise(x, y, 32, size, 4));
            if (v > 0.3f && smoothNoise(x, y, 16, size, 5) > 0.8f)      // peeled paint shows concrete
                c = glm::vec3(0.33f, 0.32f, 0.30f) * (0.8f + 0.2f * noise(x, y));
            setPixel(data, size, x, y, c);
        }
    return uploadTexture(data, size);
}

// ceiling: grid of 50 cm tiles, some water-stained, a few missing (one texture = 2 x 2 m)
unsigned int makeArcadeCeilingTexture()
{
    const int size = 256, tile = 64;
    unsigned char* data = new unsigned char[size * size * 3];
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            int tx = x / tile, ty = y / tile;
            float pick = noise(tx + 50, ty + 90);                       // one random value per tile
            glm::vec3 c = glm::vec3(0.50f, 0.49f, 0.45f) * (0.85f + 0.15f * noise(x / 2, y / 2));
            if (pick > 0.7f)                                            // brown water stain
            {
                float d = glm::length(glm::vec2(x % tile, y % tile) - glm::vec2(tile / 2.0f)) / tile;
                c = glm::mix(c, glm::vec3(0.35f, 0.27f, 0.15f), 0.7f * glm::smoothstep(0.45f, 0.1f, d));
            }
            if (pick < 0.1f) c = glm::vec3(0.03f);                      // missing tile: dark hole
            if (x % tile < 3 || y % tile < 3) c = glm::vec3(0.30f, 0.30f, 0.32f); // metal grid
            setPixel(data, size, x, y, c);
        }
    return uploadTexture(data, size);
}

void loadArcadeRoom()
{
    unsigned int floorTex   = makeArcadeFloorTexture();
    unsigned int wallTex    = makeArcadeWallTexture();
    unsigned int ceilingTex = makeArcadeCeilingTexture();

    // one rectangle per size; floor and ceiling repeat every 2 m,
    // walls repeat every 2.5 m across and show the texture once from floor to ceiling
    unsigned int floorQuad = makeQuad(ROOM_W, ROOM_D, ROOM_W / 2.0f, ROOM_D / 2.0f);
    unsigned int longWall  = makeQuad(ROOM_W, ROOM_H, ROOM_W / 2.5f, 1.0f);
    unsigned int shortWall = makeQuad(ROOM_D, ROOM_H, ROOM_D / 2.5f, 1.0f);

    float halfW = ROOM_W / 2.0f, halfD = ROOM_D / 2.0f, midH = ROOM_H / 2.0f;
    // quads face +z; turn each one so it faces INTO the room
    arcadeRoom[0] = makeSurface(floorQuad, floorTex,   glm::vec3(0.0f, 0.0f, 0.0f),     -90.0f,   0.0f);  // floor, faces up
    arcadeRoom[1] = makeSurface(floorQuad, ceilingTex, glm::vec3(0.0f, ROOM_H, 0.0f),    90.0f,   0.0f);  // ceiling, faces down
    arcadeRoom[2] = makeSurface(longWall,  wallTex,    glm::vec3(0.0f, midH, -halfD),     0.0f,   0.0f);  // back wall
    arcadeRoom[3] = makeSurface(longWall,  wallTex,    glm::vec3(0.0f, midH,  halfD),     0.0f, 180.0f);  // front wall (entrance side)
    arcadeRoom[4] = makeSurface(shortWall, wallTex,    glm::vec3(-halfW, midH, 0.0f),     0.0f,  90.0f);  // left wall
    arcadeRoom[5] = makeSurface(shortWall, wallTex,    glm::vec3( halfW, midH, 0.0f),     0.0f, -90.0f);  // right wall
}

// the 4 interactive objects, in this order: 0 arcade machine, 1 claw, 2 pinball, 3 neon sign
Interactable arcadeTargets[4];
bool  arcadeActive[4] = { false, false, false, false };
float arcadeTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };

// load every model ONCE (called by main.cpp after glad is ready)
void loadArcade()
{
    loadArcadeRoom();

    // vending machine ("Cat Vending Machine", Sketchfab)
    // TODO (Member 1): add the other 7 models the same way
    arcade[VENDING].model = new Model("models/arcade/vending_machine/source/Vending_Machine_01.fbx");
    // file is Z-up (size 0.95 x 0.72 x 2.17): rotate -90 around x to stand it up,
    // then 90 around y so its front faces +x (into the room, away from the left wall).
    // scale 0.85 -> 1.85 m tall; its lowest point (z = -0.393) * 0.85 = -0.334, so lift by 0.334.
    // depth 0.72 * 0.85 = 0.61 -> centre 0.36 m from the wall (x = -6 + 0.36 + small gap)
    arcade[VENDING].pos   = glm::vec3(-5.55f, 0.334f, -1.0f);
    arcade[VENDING].rot   = glm::vec3(-90.0f, 90.0f, 0.0f);
    arcade[VENDING].scale = glm::vec3(0.85f);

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
    for (int i = 0; i < 6; i++)
        drawSurface(s, arcadeRoom[i]);

    // TODO (Member 1): use arcadeTimer[i] to build the "extra" matrix or tint of each interactive part
    for (int i = 0; i < ARCADE_COUNT; i++)
        drawObject(s, arcade[i]);
}

#endif
