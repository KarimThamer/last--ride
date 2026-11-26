//aamalty el 4 models w wahd interactive 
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

Surface parkGround;

unsigned int makeParkGroundTexture()
{
    const int size = 256;//size of pic
    unsigned char* data = new unsigned char[size * size * 3]; //kol pixel 3 no(RGB)
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            float patch = smoothNoise(x, y, 32, size, 11);
            glm::vec3 c = glm::mix(glm::vec3(0.16f, 0.22f, 0.08f),
                                   glm::vec3(0.30f, 0.30f, 0.12f), patch);
            c *= 0.8f + 0.2f * noise(x, y);                                // lighter aw darker randomly
            setPixel(data, size, x, y, c);//ba save el color fel array
        }
    return uploadTexture(data, size);//btrgaa texture id 
}

void loadParkGround()//runs once at the beg (grounde exists abl ay frame)
{
    unsigned int tex  = makeParkGroundTexture();
    unsigned int quad = makeQuad(30.0f, 20.0f, 15.0f, 10.0f);//repeat texture kol 2m
    parkGround = makeSurface(quad, tex, glm::vec3(0.0f), -90.0f, 0.0f);
}

Surface parkFence[4];//walls front/end/right/left

unsigned int makeFenceTexture()
{
    const int size = 256;
    unsigned char* data = new unsigned char[size * size * 3];
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            bool metal = x % 32 < 8 || y < 16 || y > size - 16;//vertical bar(every pic covers 2m)8 pixels out of 32 (el 16 to add rail fo2 w taht)
            glm::vec3 c = metal ? glm::vec3(0.35f, 0.20f, 0.10f) : glm::vec3(0.03f);
            setPixel(data, size, x, y, c * (0.7f + 0.3f * noise(x, y)));
        }
    return uploadTexture(data, size);
}
//
void loadParkFence() //builds the 4 walls once
{
    unsigned int tex    = makeFenceTexture();
    unsigned int longQ  = makeQuad(30.0f, 1.5f, 15.0f, 1.0f);//long side makes a wall 30 m long and 1.5 m high //The texture repeats 15 times kol 2m w  once up
    unsigned int shortQ = makeQuad(20.0f, 1.5f, 10.0f, 1.0f);//short side
    parkFence[0] = makeSurface(longQ,  tex, glm::vec3(  0.0f, 0.75f, -10.0f), 0.0f,   0.0f); //z=-10(back wall) w 10 front w ba turn b 80 to face inward 
    parkFence[1] = makeSurface(longQ,  tex, glm::vec3(  0.0f, 0.75f,  10.0f), 0.0f, 180.0f);
    parkFence[2] = makeSurface(shortQ, tex, glm::vec3(-15.0f, 0.75f,   0.0f), 0.0f,  90.0f);//right w left w ba turn b 90
    parkFence[3] = makeSurface(shortQ, tex, glm::vec3( 15.0f, 0.75f,   0.0f), 0.0f, -90.0f);
}

//ba load kol model oncee 
void loadPark()
{
    loadParkGround();
    loadParkFence();

    // placeholder: the test cube stands where the trash bin will go.
    // TODO (Member 2): replace with the real trash bin, then add the other 7 models
    park[TRASH_BIN].model = new Model("models/park/trash_bin/source/trash_bin.fbx");
    park[TRASH_BIN].pos   = glm::vec3(1.0f, 0.015f, 0.5f);
    park[TRASH_BIN].rot   = glm::vec3(0.0f, 0.0f, 0.0f);
    park[TRASH_BIN].scale = glm::vec3(0.8f);

    park[BENCH].model = new Model("models/park/bench/source/klupa.FBX");
    park[BENCH].pos   = glm::vec3(-1.5f, 0.0f, 0.5f);
    park[BENCH].rot   = glm::vec3(-90.0f, 0.0f, 0.0f);
    park[BENCH].scale = glm::vec3(0.01f);
    Texture benchTex;
    benchTex.id   = TextureFromFile("klupa2_BaseColor.png", "models/park/bench/textures");
    benchTex.type = "texture_diffuse";
    benchTex.path = "klupa2_BaseColor.png";
    park[BENCH].model->meshes[0].textures.push_back(benchTex);

    park[LAMP_POST].model = new Model("models/park/lamp_post/source/lamp_post.fbx");
    park[LAMP_POST].pos   = glm::vec3(2.5f, 0.0f, 0.5f);
    park[LAMP_POST].rot   = glm::vec3(-90.0f, 0.0f, 0.0f);
    park[LAMP_POST].scale = glm::vec3(0.9f);
    Texture lampTex;
    lampTex.id   = TextureFromFile("lamp_post_BaseColor.png", "models/park/lamp_post/textures");
    lampTex.type = "texture_diffuse";
    lampTex.path = "lamp_post_BaseColor.png";
    park[LAMP_POST].model->meshes[0].textures.push_back(lampTex);

    park[POPCORN_CART].model = new Model("models/park/popcorn_cart/source/popcorn_cart.fbx");
    park[POPCORN_CART].pos   = glm::vec3(-1.16f, -1.784f, 0.053f);
    park[POPCORN_CART].rot   = glm::vec3(0.0f, 0.0f, 0.0f);
    park[POPCORN_CART].scale = glm::vec3(0.03f);
    Texture cartTex;
    cartTex.id   = TextureFromFile("popcorn_cart_BaseColor.png", "models/park/popcorn_cart/textures");
    cartTex.type = "texture_diffuse";
    cartTex.path = "popcorn_cart_BaseColor.png";
    for (unsigned int m = 0; m < park[POPCORN_CART].model->meshes.size(); m++)
        park[POPCORN_CART].model->meshes[m].textures.push_back(cartTex);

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
    drawSurface(s, parkGround);
    for (int i = 0; i < 4; i++) drawSurface(s, parkFence[i]);

    // TODO (Member 2): use parkTimer[i] to build the "extra" matrix of each interactive part
    for (int i = 0; i < PARK_COUNT; i++)
        drawObject(s, park[i]);
}

#endif
