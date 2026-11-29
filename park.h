
#ifndef PARK_H
#define PARK_H
#include <iostream>
#include <map>
#include "scene.h"
enum ParkModel { CAROUSEL, FERRIS_WHEEL, TICKET_BOOTH, CLOWN, POPCORN_CART, BENCH, TRASH_BIN, LAMP_POST, PARK_COUNT };
SceneObject park[PARK_COUNT];
Bounds parkBounds = { -15.0f, 15.0f, -10.0f, 10.0f };            // the walkable fenced lot (30 x 20)
Interactable parkTargets[4];
bool  parkActive[4] = { false, false, false, false };
float parkTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };//seconds since it starss
std::vector<Surface> parkFlat, parkBooth;                       //  ground, fence, patches, signs, flags & the ticket booth walls
std::vector<SceneObject> parkProps; //el extra copies
extern glm::vec3 playerPos;                                     // declared in player.h
size_t parkFlagStart = 0;                                       // index of the first flag in parkFlat
float parkClownYaw = 0.0f;                                      // where the clown is looking now (degrees)
float parkHorrorTime = 0.0f;                                    // seconds spent in horror mode (0 in normal mode, so every horror movement is 0)
std::vector<glm::vec3> parkCabin;            // centre point of ferris wheelll
//load image file ka texture oncee and reuses it
unsigned int tex(const std::string& f)
{
    static std::map<std::string, unsigned int> cache;//byftker loaded images
    if (!cache.count(f)) cache[f] = TextureFromFile(f.c_str(), "models/park/textures");
    return cache[f];
}
//flat pic in the scenee
Surface flat(const char* img, float w, float h, float ru, float rv, glm::vec3 pos, float rx, float ry)
{
    return makeSurface(makeQuad(w, h, ru, rv), tex(img), pos, rx, ry);   //rectangle baaden bt load image and then moves it anf tutns it
}
float progress(int i) { return glm::clamp(parkTimer[i] / INTERACT_TIME, 0.0f, 1.0f); }   // 0 -> 1 while interaction i is playing
float goAndBack(float p) { return sin(3.14159f * p); }                                     // 0 -> 1 -> 0 : goes and comes back
bool lightsOut() { return sin(13.0f * parkHorrorTime) * sin(7.0f * parkHorrorTime) > 0.8f; }   // horror: true for a split second now and then (a flicker)
glm::vec3 horrorTint()                                          // white normally, slowly red in horror mode, darker while the lights are out
{
    glm::vec3 tint = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.75f, 0.7f), glm::min(parkHorrorTime / 4.0f, 1.0f));   // red fades in over 4 seconds
    return lightsOut() ? tint * 0.4f : tint;
}
void addGroundPatch(const char* img, float x, float z) { parkFlat.push_back(flat(img, 2, 2, 1, 1, { x, 0.01f, z }, -90, 0)); }   // 2 x 2 m picture on the ground (x and z must be ODD)
glm::vec3 triangleCentre(const Mesh& m, size_t first)           // the middle point of one triangle of a mesh
{
    return (m.vertices[m.indices[first]].Position + m.vertices[m.indices[first + 1]].Position + m.vertices[m.indices[first + 2]].Position) / 3.0f;
}
struct Place { int id; const char* fbx, *img, *img2; glm::vec3 pos, rot; float s; };   // model wel info btaato
struct Copy  { int id; glm::vec3 pos, rot; };                                         // id btaa el extra copyy
struct Part  { const char* img; float w, h; glm::vec3 pos; float rx, ry; };           // one wall of the ticket booth
//split it into legs  and the wheel aashan kol part ytharak lwahdoo
void splitFerrisWheel()
{
    std::vector<Mesh>& meshes = park[FERRIS_WHEEL].model->meshes;
    Mesh body = meshes[0], cabins = meshes[1];
    std::vector<unsigned int> legs, wheel;
    for (size_t i = 0; i + 2 < body.indices.size(); i += 3)
    {
        glm::vec3 c = triangleCentre(body, i);
        for (int k = 0; k < 3; k++)
        {
            if (fabs(c.y) < 2.5f) wheel.push_back(body.indices[i + k]);   //  y<2.5 belongs to the wheel
            else                  legs.push_back(body.indices[i + k]);    // the rest are the legs
        }
    }
    std::map<int, std::vector<unsigned int>> cabinTriangles;        // cabin number -> its triangles
    for (size_t i = 0; i + 2 < cabins.indices.size(); i += 3)
    {
        glm::vec3 c = triangleCentre(cabins, i);
        float angle = glm::degrees(atan2(c.z - 21.2f, c.x)) + 180.0f;   // angle around the axle of the wheel
        int number = (int)(fmod(angle + 14.0f, 360.0f) / 24.0f);        // 15 cabins, 24 degrees apart
        for (int k = 0; k < 3; k++) cabinTriangles[number].push_back(cabins.indices[i + k]);
    }
    meshes.clear();
    meshes.push_back(Mesh(body.vertices, legs, body.textures));     // mesh 0: the legs
    meshes.push_back(Mesh(body.vertices, wheel, body.textures));    // mesh 1: the wheel
    for (const auto& cabin : cabinTriangles)                        // meshes 2...: the cabins
    {
        glm::vec3 centre(0.0f);
        for (unsigned int v : cabin.second) centre += cabins.vertices[v].Position / (float)cabin.second.size();
        parkCabin.push_back(centre);                                // centre of the cabin: it turns back around this point
        meshes.push_back(Mesh(cabins.vertices, cabin.second, cabins.textures));
    }
}
void addFlags()
{
    const char* colours[] = { "flag_red.png", "flag_yellow.png", "flag_blue.png" };
    parkFlagStart = parkFlat.size();
    for (int side = 0; side < 2; side++)                            // side 0 = back fence, side 1 = front fence
        for (int i = 0; i < 40; i++)
        {
            float x = -14 + 0.7f * i;
            float sag = 0.45f * sin(3.14159f * fmod(i, 10.0f) / 10.0f);   // the string sags between every 10 flags
            float z = -9.85f, turn = 0.0f;
            if (side == 1) { z = 9.85f; turn = 180.0f; }
            Surface flag = flat(colours[(i + side) % 3], 0.4f, 0.4f, 1, 1, { x, 2.5f - sag, z }, 0, turn);
            flag.model = glm::rotate(flag.model, glm::radians(45.0f), glm::vec3(0, 0, 1));    // turn the square into a diamond
            parkFlat.push_back(flag);
        }
}
//ba load kol model oncee
void loadPark()
{
    parkFlat.push_back(flat("grass.png", 30, 20, 15, 10, { 0, 0, 0 }, -90, 0));      //repeat texture kol 2m
    const float fx[] = { 0, 0, -15, 15 }, fz[] = { -10, 10, 0, 0 }, fr[] = { 0, 180, 90, -90 };   //walls front/end/right/left
    for (int i = 0; i < 4; i++)                                     // the first two walls are the long ones (30 m), the others are 20 m
        parkFlat.push_back(flat("fence.png", i < 2 ? 30.0f : 20.0f, 1.5f, i < 2 ? 15.0f : 10.0f, 1, { fx[i], 0.75f, fz[i] }, 0, fr[i]));
    const Place places[] = {
        { TRASH_BIN,     "trash_bin/source/trash_bin.fbx",           0,                                              0,                                { -2, 0.015f, 2.5f },  { 0, 0, 0 },   0.8f },
        { BENCH,         "bench/source/klupa.FBX",                   "../bench/textures/klupa2_BaseColor.png",       0,                                { -4, 0, 2.5f },       { -90, 180, 0 }, 0.01f },
        { LAMP_POST,     "lamp_post/source/lamp_post.fbx",           "../lamp_post/textures/lamp_post_BaseColor.png", 0,                               { -6, 0, 2.5f },       { -90, 0, 0 },  0.9f },
        { POPCORN_CART,  "popcorn_cart/source/popcorn_cart.fbx",     "../popcorn_cart/textures/popcorn_cart_BaseColor.png", 0,                         { 1.83f, -1.784f, -6.45f }, { 0, 0, 0 }, 0.03f },
        { FERRIS_WHEEL,  "ferris_wheel/source/FW_anim_forSF.fbx",    "../ferris_wheel/textures/Bake_cabine_atlas_color_alpha.png", 0,                  { 8, 0, -8.2f },       { -90, 0, 0 },  0.14f },
        { CAROUSEL,      "carousel/source/Ride.fbx",                 "../carousel/textures/Carousel_Base_Color.png", "../carousel/textures/Horse_Base_Color.png", { -8, 0.271f, -4 }, { -90, 0, 0 }, 0.8f },
        { CLOWN,         "clown/source/Pack_Clown_Animation.fbx",    "../clown/textures/Tex_Mesh_Clown.png",         0,                                { 0, 0, 0 },           { 0, 0, 0 },    7.0f },
    };//one row l kol model bel pos w rotation w scalee
    for (const Place& p : places)
    {
        SceneObject& o = park[p.id];
        o.model = new Model(std::string("models/park/") + p.fbx);
        o.pos = p.pos;  o.rot = p.rot;  o.scale = glm::vec3(p.s);
        std::vector<Mesh>& meshes = o.model->meshes;
        if (p.id == CLOWN) meshes.erase(meshes.begin(), meshes.begin() + 2);     // the clown file has 2 helper boxes, remove them
        for (unsigned int m = 0; m < meshes.size(); m++)            // give the mesh its image if the file lost it
        {
            if (p.img == 0 || !(meshes[m].textures.empty() || p.id == CLOWN)) continue;
            const char* img = (m == 1 && p.img2 != 0) ? p.img2 : p.img;   // the carousel's horses have their own image
            meshes[m].textures = { Texture{ tex(img), "texture_diffuse", img } };
        }
    }
    splitFerrisWheel();
    const Copy copies[] = {
        { BENCH, { -8, 0, 2.5f }, { -90, 180, 0 } }, { BENCH, { 4, 0, 2.5f }, { -90, 180, 0 } }, { BENCH, { 8, 0, 2.5f }, { -90, 180, 0 } },
        { LAMP_POST, { 6, 0, 2.5f }, { -90, 0, 0 } }, { TRASH_BIN, { 2, 0.015f, 2.5f }, { 0, 0, 0 } },
        { LAMP_POST, { -13.5f, 0, -8.5f }, { -90, 0, 0 } }, { LAMP_POST, { 13.5f, 0, -8.5f }, { -90, 0, 0 } }, { LAMP_POST, { -13.5f, 0, 8.5f }, { -90, 0, 0 } },
        //el hagat el ma2lobaa
        { LAMP_POST, { 13.5f, 0, 8.5f }, { -68, 0, 0 } }, { TRASH_BIN, { 11, 0.7f, 6 }, { 0, 20, 90 } }, { TRASH_BIN, { -11, 0.7f, -8 }, { 0, -35, 90 } },
        { BENCH, { 0, 0, -3.5f }, { -90, 0, 0 } }, { BENCH, { -13.8f, 0, -1 }, { -90, 90, 0 } }, { BENCH, { -9, 0.25f, 6 }, { 0, 40, 0 } },
        { BENCH, { -1, 0.92f, 7.5f }, { 90, 0, 0 } }, { TRASH_BIN, { 3.5f, 1.05f, -3.5f }, { 0, 0, 180 } }, { LAMP_POST, { -5, 1.48f, 7 }, { 0, 60, 0 } },
    };
    for (const Copy& c : copies)
    {
        SceneObject o = park[c.id];                                 // the same model, only its place and turn change
        o.pos = c.pos;  o.rot = c.rot;
        parkProps.push_back(o);
    }
    for (int i = 0; i < 4; i++) addGroundPatch("popcorn.png", i % 2 == 0 ? -1.0f : 1.0f, i < 2 ? -5.0f : -7.0f);   // popcorn around the cart: 2 x 2 tiles
    for (int i = 0; i < 6; i++) addGroundPatch("trail.png", -3.0f - 2 * i, -1.0f);   // trail toward the bench
    for (int i = 0; i < 8; i++) addGroundPatch("path.png", i % 2 == 0 ? -1.0f : 1.0f, 9.0f - 2 * (i / 2));   // stone path: 2 tiles wide, 4 long
    const float stains[][2] = { { 7, -7 }, { 9, -7 }, { 11, 5 }, { 13, 5 }, { 13, 3 }, { 13, 1 }, { -13, -1 } };
    for (int i = 0; i < 7; i++) addGroundPatch("stain.png", stains[i][0], stains[i][1]);   // dark stains
    const Part booth[] = {                                          // booth parts
        { "booth_front.png", 2.2f, 2.4f, { 0, 1.2f, 0.8f }, 0, 0 }, { "wood.png", 2.2f, 2.4f, { 0, 1.2f, -0.8f }, 0, 180 },
        { "wood.png", 1.6f, 2.4f, { -1.1f, 1.2f, 0 }, 0, -90 },      { "wood.png", 1.6f, 2.4f, { 1.1f, 1.2f, 0 }, 0, 90 },
        { "roof.png", 2.6f, 2.0f, { 0, 2.4f, 0 }, -90, 0 },          { "awning.png", 2.4f, 0.85f, { 0, 2.0f, 1.15f }, -70, 0 },
        { "tickets.png", 2.0f, 0.5f, { 0, 2.75f, 0.5f }, 0, 0 },     { "tickets.png", 2.0f, 0.5f, { 0, 2.75f, 0.46f }, 0, 180 },
        { "ticket.png", 0.5f, 0.25f, { 0, 0.95f, 0.78f }, 0, 0 },     //  ticket that slides out of the window
    };
    for (const Part& b : booth) parkBooth.push_back(flat(b.img, b.w, b.h, 1, 1, b.pos, b.rx, b.ry));
    parkFlat.push_back(flat("funland.png", 6, 1.5f, 1, 1, { 0, 3.3f, 9.8f }, 0, 180));            // entrance sign + its 2 posts
    parkFlat.push_back(flat("wood.png", 0.25f, 3.2f, 1, 1, { -3.1f, 1.6f, 9.8f }, 0, 180));
    parkFlat.push_back(flat("wood.png", 0.25f, 3.2f, 1, 1, {  3.1f, 1.6f, 9.8f }, 0, 180));
    addFlags();
    parkTargets[0] = { "Carousel",     glm::vec3(-8, 0, -4),   7.0f, 40.0f, glm::vec3(-8, 3.5f, 5),  glm::vec3(-8, 1.5f, -4) };
    parkTargets[1] = { "Ferris wheel", glm::vec3(8, 0, -8.2f), 9.0f, 35.0f, glm::vec3(8, 3.5f, 4),   glm::vec3(8, 3, -8.2f) };
    parkTargets[2] = { "Ticket booth", glm::vec3(4.5f, 0, 8),  3.5f, 30.0f, glm::vec3(1.2f, 1.7f, 8), glm::vec3(4.5f, 1.5f, 8) };
    parkTargets[3] = { "Clown",        glm::vec3(0, 0, 0),     6.0f, 35.0f, glm::vec3(0, 2.6f, 6.5), glm::vec3(0, 1.9f, 0) };
}
void startParkInteraction(int i) { parkActive[i] = true;  parkTimer[i] = 0.0f; }
void resetParkInteraction(int i) { parkActive[i] = false; parkTimer[i] = 0.0f; }
void updatePark(float dt)
{
    for (int i = 0; i < 4; i++)
        if (parkActive[i]) parkTimer[i] += dt;
    parkHorrorTime = horror ? parkHorrorTime + dt : 0.0f;          // horror mode: the objects move slowly on their own, normal mode: back to normal
    glm::vec3 toPlayer = playerPos - park[CLOWN].pos;               // the clown slowly turns to look at the player
    float wanted = glm::degrees(atan2(toPlayer.x, toPlayer.z));
    float difference = fmod(wanted - parkClownYaw + 540.0f, 360.0f) - 180.0f;   // the short way round, -180 .. 180
    parkClownYaw = horror ? parkClownYaw + glm::clamp(difference, -45.0f * dt, 45.0f * dt) : 0.0f;   // 45 degrees per second at most
}
void drawFerris(const Shader& s, float a)
{
    glm::mat4 base = objectMatrix(park[FERRIS_WHEEL]), I(1.0f);
    glm::vec3 axle(0.0f, 0.0f, 21.2f), up(0, 1, 0);                 // the wheel turns around this point of the model, not around the model's origin
    glm::mat4 turn = glm::translate(I, axle) * glm::rotate(I, a, up) * glm::translate(I, -axle);
    s.setVec3("tint", horrorTint());
    std::vector<Mesh>& m = park[FERRIS_WHEEL].model->meshes;
    s.setMat4("model", base);
    m[0].Draw(s);                                                   // the legs stay still
    s.setMat4("model", base * turn);
    m[1].Draw(s);                                                   // the wheel turns
    for (size_t k = 0; k < parkCabin.size(); k++)                   // each cabin: turns with the wheel, then turns back around its own hook
    {
        s.setMat4("model", base * turn * glm::translate(I, parkCabin[k]) * glm::rotate(I, -a, up) * glm::translate(I, -parkCabin[k]));
        m[2 + k].Draw(s);
    }
}
void drawCarousel(const Shader& s, float angle, float bobbing)  // bobbing: how high the horses go up and down (0 = they stay still)
{
    glm::mat4 base = objectMatrix(park[CAROUSEL]), I(1.0f);
    glm::mat4 spin = glm::rotate(I, angle, glm::vec3(0, 0, 1));    // the file is Z-up, so z is the up axis
    float bob = 0.25f * bobbing * sin(4.0f * (parkTimer[0] + parkHorrorTime));
    std::vector<Mesh>& m = park[CAROUSEL].model->meshes;
    s.setVec3("tint", glm::vec3(0.72f, 0.68f, 0.62f) * horrorTint());
    s.setMat4("model", base * spin);
    m[0].Draw(s);                                                   // the roof and the floor just turn
    s.setMat4("model", base * spin * glm::translate(I, glm::vec3(0, 0, bob)));
    m[1].Draw(s);                                                   // the horses turn and go up and down
}
void drawFlatPictures(const Shader& s)
{
    for (size_t k = 0; k < parkFlat.size(); k++)
    {
        Surface q = parkFlat[k];
        if (k >= parkFlagStart && parkHorrorTime > 0)               // horror: a wind nobody feels swings the flags
        {
            float swing = 25.0f * sin(2.0f * parkHorrorTime + 0.7f * k);
            q.model = q.model * glm::rotate(glm::mat4(1.0f), glm::radians(swing), glm::vec3(0, 1, 0));
        }
        drawSurface(s, q);
    }
}
void drawTicketBooth(const Shader& s)
{
    glm::mat4 place = glm::translate(glm::mat4(1.0f), glm::vec3(4.5f, 0, 8));
    place = glm::rotate(place, glm::radians(-90.0f), glm::vec3(0, 1, 0));
    float interactionOut = goAndBack(progress(2));                  // E: the ticket slides out and back
    float horrorOut = 0.35f * glm::max(0.0f, sin(0.7f * parkHorrorTime));   // horror: it peeks out a little now and then
    float out = glm::max(interactionOut, horrorOut);
    float flap = 10.0f * out * sin(25.0f * parkTimer[2]) + 4.0f * sin(3.0f * parkHorrorTime);   // how much the awning moves
    for (size_t k = 0; k < parkBooth.size(); k++)
    {
        if ((k == 6 || k == 7) && lightsOut()) continue;            // horror: the TICKETS sign flickers out
        Surface q = parkBooth[k];
        if (k == 5) q.model = q.model * glm::rotate(glm::mat4(1.0f), glm::radians(flap), glm::vec3(1, 0, 0));   // awning flaps
        if (k == 8) q.model = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, 0.55f * out)) * q.model;          // ticket slides out
        q.model = place * q.model;
        drawSurface(s, q);
    }
}
void drawMainModels(const Shader& s)
{
    for (int i = 0; i < PARK_COUNT; i++)
    {
        float p = (i < 4) ? progress(i) : 0.0f;                     // 0 -> 1 during the interaction (only the first 4 models have one)
        glm::mat4 extra(1.0f);                                      // "extra" movement of the model
        if (i == CAROUSEL)                                          // E: one turn. horror: turns by itself, 20 degrees per second
        {
            drawCarousel(s, glm::radians(360.0f * p + 20.0f * parkHorrorTime), parkHorrorTime > 0 ? 1.0f : goAndBack(p));   // the horses go up and down (always in horror)
            continue;
        }
        if (i == FERRIS_WHEEL)                                      // slow start, slow stop. horror: creeps and rocks a little
        {
            drawFerris(s, glm::radians(360.0f * p * p * (3 - 2 * p) + 6.0f * parkHorrorTime + 2.0f * sin(1.7f * parkHorrorTime)));
            continue;
        }
        if (i == CLOWN)                                             // E: turns and back. horror: follows the player and trembles
            extra = glm::rotate(extra, glm::radians(180.0f * goAndBack(p) + parkClownYaw + 3.0f * sin(23.0f * parkHorrorTime)), glm::vec3(0, 1, 0));
        drawObject(s, park[i], extra, horrorTint());
    }
}
void drawPark(const Shader& s, float time)
{
    drawFlatPictures(s);
    drawTicketBooth(s);
    for (const SceneObject& o : parkProps) drawObject(s, o, glm::mat4(1.0f), horrorTint());
    drawMainModels(s);
}
#endif