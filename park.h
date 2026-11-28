//aamalty el 4 models w wahd interactive
#ifndef PARK_H
#define PARK_H
#include <iostream>
#include <map>
#include "scene.h"

enum ParkModel { CAROUSEL, FERRIS_WHEEL, TICKET_BOOTH, CLOWN, POPCORN_CART, BENCH, TRASH_BIN, LAMP_POST, PARK_COUNT };
SceneObject park[PARK_COUNT];
Bounds parkBounds = { -15.0f, 15.0f, -10.0f, 10.0f };            // the walkable fenced lot (30 x 20)
Interactable parkTargets[4];                                    // 0 carousel, 1 ferris wheel, 2 ticket booth, 3 clown
bool  parkActive[4] = { false, false, false, false };
float parkTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };
std::vector<Surface> parkFlat, parkBooth;                       // flat quads: ground, fence, patches, signs, flags | the ticket booth
std::vector<SceneObject> parkProps;
std::vector<glm::vec3> parkCabin;                               // centre of every ferris wheel cabin                             // extra copies of the models
unsigned int tex(const std::string& f)                          // Lab 5 way: every image is loaded from a file, only once
{
    static std::map<std::string, unsigned int> cache;
    if (!cache.count(f)) cache[f] = TextureFromFile(f.c_str(), "models/park/textures");
    return cache[f];
}
Surface flat(const char* img, float w, float h, float ru, float rv, glm::vec3 pos, float rx, float ry)
{
    return makeSurface(makeQuad(w, h, ru, rv), tex(img), pos, rx, ry);   // quad -> texture -> placed surface
}

struct Place { int id; const char* fbx, *img, *img2; glm::vec3 pos, rot; float s; };   // a model, its texture(s) and where it stands
struct Copy  { int id; glm::vec3 pos, rot; };                                         // extra copy of a model
struct Part  { const char* img; float w, h; glm::vec3 pos; float rx, ry; };           // one wall of the ticket booth

//ba load kol model oncee
void loadPark()
{
    parkFlat.push_back(flat("grass.png", 30, 20, 15, 10, { 0, 0, 0 }, -90, 0));      //repeat texture kol 2m
    const float fx[] = { 0, 0, -15, 15 }, fz[] = { -10, 10, 0, 0 }, fr[] = { 0, 180, 90, -90 };   //walls front/end/right/left
    for (int i = 0; i < 4; i++)
        parkFlat.push_back(flat("fence.png", i < 2 ? 30.0f : 20.0f, 1.5f, i < 2 ? 15.0f : 10.0f, 1, { fx[i], 0.75f, fz[i] }, 0, fr[i]));

    const Place places[] = {
        { TRASH_BIN,     "trash_bin/source/trash_bin.fbx",           0,                                              0,                                { -2, 0.015f, 2.5f },  { 0, 0, 0 },   0.8f },
        { BENCH,         "bench/source/klupa.FBX",                   "../bench/textures/klupa2_BaseColor.png",       0,                                { -4, 0, 2.5f },       { -90, 180, 0 }, 0.01f },
        { LAMP_POST,     "lamp_post/source/lamp_post.fbx",           "../lamp_post/textures/lamp_post_BaseColor.png", 0,                               { -6, 0, 2.5f },       { -90, 0, 0 },  0.9f },
        { POPCORN_CART,  "popcorn_cart/source/popcorn_cart.fbx",     "../popcorn_cart/textures/popcorn_cart_BaseColor.png", 0,                         { 1.83f, -1.784f, -6.45f }, { 0, 0, 0 }, 0.03f },
        { FERRIS_WHEEL,  "ferris_wheel/source/FW_anim_forSF.fbx",    "../ferris_wheel/textures/Bake_cabine_atlas_color_alpha.png", 0,                  { 8, 0, -8.2f },       { -90, 0, 0 },  0.14f },
        { CAROUSEL,      "carousel/source/Ride.fbx",                 "../carousel/textures/Carousel_Base_Color.png", "../carousel/textures/Horse_Base_Color.png", { -8, 0.271f, -4 }, { -90, 0, 0 }, 0.8f },
        { CLOWN,         "clown/source/Pack_Clown_Animation.fbx",    "../clown/textures/Tex_Mesh_Clown.png",         0,                                { 0, 0, 0 },           { 0, 0, 0 },    7.0f },
    };
    for (const Place& p : places)
    {
        SceneObject& o = park[p.id];
        o.model = new Model(std::string("models/park/") + p.fbx);
        o.pos = p.pos;  o.rot = p.rot;  o.scale = glm::vec3(p.s);
        if (p.id == CLOWN) o.model->meshes.erase(o.model->meshes.begin(), o.model->meshes.begin() + 2);   // the file has 2 helper boxes
        for (unsigned int m = 0; m < o.model->meshes.size(); m++)       // give the mesh its image if the file lost it
            if (p.img && (o.model->meshes[m].textures.empty() || p.id == CLOWN))
            {
                const char* f = (m == 1 && p.img2) ? p.img2 : p.img;
                o.model->meshes[m].textures = { Texture{ tex(f), "texture_diffuse", f } };
            }
    }

    // the ferris wheel is one mesh: split it into legs (stay still) and the wheel (turns), and the cabins mesh into 15 cabins (24 degrees apart)
    std::vector<Mesh>& fm = park[FERRIS_WHEEL].model->meshes;
    Mesh body = fm[0], cabins = fm[1];
    auto centre = [](const Mesh& m, size_t i) { return (m.vertices[m.indices[i]].Position + m.vertices[m.indices[i + 1]].Position + m.vertices[m.indices[i + 2]].Position) / 3.0f; };
    std::vector<unsigned int> legs, wheel;
    for (size_t i = 0; i + 2 < body.indices.size(); i += 3)          // the wheel is the middle slice of the model (|y| < 2.5), the legs are outside it
        for (int k = 0; k < 3; k++) (fabs(centre(body, i).y) < 2.5f ? wheel : legs).push_back(body.indices[i + k]);
    std::map<int, std::vector<unsigned int>> part;                  // cabin number -> its triangles
    for (size_t i = 0; i + 2 < cabins.indices.size(); i += 3)
    {
        glm::vec3 c = centre(cabins, i);
        float ang = glm::degrees(atan2(c.z - 21.2f, c.x)) + 180.0f;  // angle around the axle of the wheel
        for (int k = 0; k < 3; k++) part[(int)(fmod(ang + 14.0f, 360.0f) / 24.0f)].push_back(cabins.indices[i + k]);
    }
    fm.clear();
    fm.push_back(Mesh(body.vertices, legs, body.textures));         // mesh 0: the legs
    fm.push_back(Mesh(body.vertices, wheel, body.textures));        // mesh 1: the wheel
    for (const auto& p : part)                                      // meshes 2...: the cabins
    {
        glm::vec3 c(0.0f);
        for (unsigned int v : p.second) c += cabins.vertices[v].Position / (float)p.second.size();
        parkCabin.push_back(c);                                     // centre of the cabin: it turns back around this point
        fm.push_back(Mesh(cabins.vertices, p.second, cabins.textures));
    }

    const Copy copies[] = {                                         // same model again: a neat row along z = 2.5, lamps in the corners
        { BENCH, { -8, 0, 2.5f }, { -90, 180, 0 } }, { BENCH, { 4, 0, 2.5f }, { -90, 180, 0 } }, { BENCH, { 8, 0, 2.5f }, { -90, 180, 0 } },
        { LAMP_POST, { 6, 0, 2.5f }, { -90, 0, 0 } }, { TRASH_BIN, { 2, 0.015f, 2.5f }, { 0, 0, 0 } },
        { LAMP_POST, { -13.5f, 0, -8.5f }, { -90, 0, 0 } }, { LAMP_POST, { 13.5f, 0, -8.5f }, { -90, 0, 0 } }, { LAMP_POST, { -13.5f, 0, 8.5f }, { -90, 0, 0 } },
        // things that are wrong: leaning lamp, bins on their side, lonely bench, bench facing the fence, tipped and upside-down benches/bin, fallen lamp
        { LAMP_POST, { 13.5f, 0, 8.5f }, { -68, 0, 0 } }, { TRASH_BIN, { 11, 0.7f, 6 }, { 0, 20, 90 } }, { TRASH_BIN, { -11, 0.7f, -8 }, { 0, -35, 90 } },
        { BENCH, { 0, 0, -3.5f }, { -90, 0, 0 } }, { BENCH, { -13.8f, 0, -1 }, { -90, 90, 0 } }, { BENCH, { -9, 0.25f, 6 }, { 0, 40, 0 } },
        { BENCH, { -1, 0.92f, 7.5f }, { 90, 0, 0 } }, { TRASH_BIN, { 3.5f, 1.05f, -3.5f }, { 0, 0, 180 } }, { LAMP_POST, { -5, 1.48f, 7 }, { 0, 60, 0 } },
    };
    for (const Copy& c : copies) { SceneObject o = park[c.id]; o.pos = c.pos; o.rot = c.rot; parkProps.push_back(o); }

    auto patch = [](const char* img, float x, float z) { parkFlat.push_back(flat(img, 2, 2, 1, 1, { x, 0.01f, z }, -90, 0)); };   // x and z ODD: sits on one ground tile
    for (int i = 0; i < 4; i++) patch("popcorn.png", i % 2 * 2 - 1.0f, -5.0f - 2 * (i / 2));    // popcorn around the cart
    for (int i = 0; i < 6; i++) patch("trail.png", -3.0f - 2 * i, -1.0f);                       // trail toward the bench at the fence
    for (int i = 0; i < 8; i++) patch("path.png", i % 2 * 2 - 1.0f, 9.0f - 2 * (i / 2));        // stone path from the entrance to the clown
    const float st[][2] = { { 7, -7 }, { 9, -7 }, { 11, 5 }, { 13, 5 }, { 13, 3 }, { 13, 1 }, { -13, -1 } };
    for (const auto& d : st) patch("stain.png", d[0], d[1]);                                    // dark stains

    const Part booth[] = {                                          // the ticket booth: 4 walls, roof, awning, 2 sides of the sign
        { "booth_front.png", 2.2f, 2.4f, { 0, 1.2f, 0.8f }, 0, 0 }, { "wood.png", 2.2f, 2.4f, { 0, 1.2f, -0.8f }, 0, 180 },
        { "wood.png", 1.6f, 2.4f, { -1.1f, 1.2f, 0 }, 0, -90 },      { "wood.png", 1.6f, 2.4f, { 1.1f, 1.2f, 0 }, 0, 90 },
        { "roof.png", 2.6f, 2.0f, { 0, 2.4f, 0 }, -90, 0 },          { "awning.png", 2.4f, 0.85f, { 0, 2.0f, 1.15f }, -70, 0 },
        { "tickets.png", 2.0f, 0.5f, { 0, 2.75f, 0.5f }, 0, 0 },     { "tickets.png", 2.0f, 0.5f, { 0, 2.75f, 0.46f }, 0, 180 },
        { "ticket.png", 0.5f, 0.25f, { 0, 0.95f, 0.78f }, 0, 0 },     // a ticket that slides out of the window
    };
    for (const Part& b : booth) parkBooth.push_back(flat(b.img, b.w, b.h, 1, 1, b.pos, b.rx, b.ry));

    parkFlat.push_back(flat("funland.png", 6, 1.5f, 1, 1, { 0, 3.3f, 9.8f }, 0, 180));            // entrance sign + its 2 posts
    for (int i = 0; i < 2; i++) parkFlat.push_back(flat("wood.png", 0.25f, 3.2f, 1, 1, { i ? 3.1f : -3.1f, 1.6f, 9.8f }, 0, 180));
    const char* fl[] = { "flag_red.png", "flag_yellow.png", "flag_blue.png" };                      // bunting along the front and back fence
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 40; i++)
        {
            Surface f = flat(fl[(i + s) % 3], 0.4f, 0.4f, 1, 1, { -14 + 0.7f * i, 2.5f - 0.45f * sin(3.14159f * fmod(i, 10.0f) / 10.0f), s ? 9.85f : -9.85f }, 0, s ? 180.0f : 0.0f);
            f.model = glm::rotate(f.model, glm::radians(45.0f), glm::vec3(0, 0, 1));                // turn the square into a diamond
            parkFlat.push_back(f);
        }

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
    // TEST ONLY (delete when views.h works): keys 1-4 play the 4 animations
    for (int i = 0; i < 4; i++)
    {
        if (glfwGetKey(glfwGetCurrentContext(), GLFW_KEY_1 + i) == GLFW_PRESS && !parkActive[i]) startParkInteraction(i);
        if (parkActive[i] && parkTimer[i] > INTERACT_TIME) resetParkInteraction(i);
    }
    // TODO (Member 2): if (horror) animate objects slowly on their own
}
void drawFerris(const Shader& s, float a)
{
    glm::mat4 base = objectMatrix(park[FERRIS_WHEEL]), I(1.0f);
    glm::vec3 axle(0.0f, 0.0f, 21.2f), up(0, 1, 0);                 // the wheel turns around this point of the model, not around the model's origin
    glm::mat4 turn = glm::translate(I, axle) * glm::rotate(I, a, up) * glm::translate(I, -axle);
    s.setVec3("tint", glm::vec3(1.0f));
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

void drawPark(const Shader& s, float time)
{
    for (const Surface& q : parkFlat) drawSurface(s, q);
    glm::mat4 b = glm::rotate(glm::translate(glm::mat4(1.0f), glm::vec3(4.5f, 0, 8)), glm::radians(-90.0f), glm::vec3(0, 1, 0));
    float out = sin(3.14159f * glm::clamp(parkTimer[2] / INTERACT_TIME, 0.0f, 1.0f));
    for (size_t k = 0; k < parkBooth.size(); k++)
    {
        Surface q = parkBooth[k];
        if (k == 5) q.model = q.model * glm::rotate(glm::mat4(1.0f), glm::radians(10.0f * out * sin(25.0f * parkTimer[2])), glm::vec3(1, 0, 0));   // awning flaps
        if (k == 8) q.model = glm::translate(glm::mat4(1.0f), glm::vec3(0, 0, 0.55f * out)) * q.model;                                            // ticket slides out
        q.model = b * q.model;
        drawSurface(s, q);
    }
    for (const SceneObject& o : parkProps) drawObject(s, o);
    for (int i = 0; i < PARK_COUNT; i++)
    {
        float p = i < 4 ? glm::clamp(parkTimer[i] / INTERACT_TIME, 0.0f, 1.0f) : 0.0f;   // 0 -> 1 during the interaction
        glm::mat4 e(1.0f);                                                              // "extra" movement of the model
        if (i == CAROUSEL)     e = glm::rotate(e, glm::radians(360.0f * p), glm::vec3(0, 0, 1));
        if (i == FERRIS_WHEEL) { drawFerris(s, glm::radians(360.0f * p * p * (3 - 2 * p))); continue; }   // slow start, slow stop
        if (i == CLOWN)        e = glm::rotate(e, glm::radians(180.0f * sin(3.14159f * p)), glm::vec3(0, 1, 0));   // turns and back
        drawObject(s, park[i], e, i == CAROUSEL ? glm::vec3(0.72f, 0.68f, 0.62f) : glm::vec3(1.0f));
    }
}

#endif
