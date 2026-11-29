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
enum ArcadeModel { VENDING, ARCADE_MACHINE, CLAW_MACHINE, PRIZE_WHEEL, AIR_HOCKEY, BOXING_MACHINE, SOFA, BASKETBALL, ARCADE_COUNT };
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

// claw: scratched, slightly rusty grey metal (its real texture was not included)
unsigned int makeClawMetalTexture()
{
    const int size = 128;
    unsigned char* data = new unsigned char[size * size * 3];
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
        {
            glm::vec3 c = glm::vec3(0.55f, 0.56f, 0.58f);                      // steel grey
            c *= 0.85f + 0.15f * noise(x, y);                                  // fine grain
            if (noise(x / 2, y * 3) > 0.97f) c *= 1.3f;                        // thin bright scratches
            float rust = smoothNoise(x, y, 16, size, 7);
            c = glm::mix(c, glm::vec3(0.40f, 0.22f, 0.10f), 0.6f * glm::smoothstep(0.6f, 0.9f, rust)); // rust spots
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

// the 4 interactive objects, in this order: 0 arcade machine, 1 claw, 2 prize wheel, 3 neon sign
Interactable arcadeTargets[4];
bool  arcadeActive[4] = { false, false, false, false };
float arcadeTimer[4]  = { 0.0f, 0.0f, 0.0f, 0.0f };

// give mesh number `mesh` of a model an image as its diffuse texture
// (for files that do not link their textures, same idea as Alia's bench in park.h)
void addTexture(SceneObject& o, int mesh, const char* file, const std::string& folder)
{
    Texture t;
    t.id   = TextureFromFile(file, folder);
    t.type = "texture_diffuse";
    t.path = file;
    o.model->meshes[mesh].textures.push_back(t);
}

// split ONE piece out of a mesh: every triangle whose centre is closer than `radius`
// to `centre` goes into a NEW mesh (added at the end of the list); the rest stay.
// returns the number of the new mesh
int BALL_MESH = 0;   // the thrown basketball's mesh number (set in loadArcade)

int splitMesh(SceneObject& o, int mesh, glm::vec3 centre, float radius)
{
    std::vector<Vertex>       vertices = o.model->meshes[mesh].vertices;   // copies
    std::vector<unsigned int> indices  = o.model->meshes[mesh].indices;
    std::vector<Texture>      textures = o.model->meshes[mesh].textures;

    std::vector<unsigned int> piece, rest;
    for (size_t i = 0; i + 2 < indices.size(); i += 3)   // one triangle = 3 indices
    {
        glm::vec3 c = (vertices[indices[i]].Position + vertices[indices[i + 1]].Position
                     + vertices[indices[i + 2]].Position) / 3.0f;
        std::vector<unsigned int>& dst = (glm::length(c - centre) < radius) ? piece : rest;
        dst.push_back(indices[i]);
        dst.push_back(indices[i + 1]);
        dst.push_back(indices[i + 2]);
    }
    o.model->meshes[mesh] = Mesh(vertices, rest, textures);       // the mesh without the piece
    o.model->meshes.push_back(Mesh(vertices, piece, textures));   // the piece on its own
    return (int)o.model->meshes.size() - 1;
}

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

    // arcade machine ("Cat Arcade Machine (4K)" by Minh Nguyen, Sketchfab)
    // "true" = bake each part's position from the file (otherwise the glass is out of place)
    arcade[ARCADE_MACHINE].model = new Model("models/arcade/arcade_machine/source/arcade2 Mesh Official.fbx", true);
    // the file has no texture links: give each of its 2 meshes its image ourselves
    addTexture(arcade[ARCADE_MACHINE], 0, "arcade2_BaseColor)_1.jpg", "models/arcade/arcade_machine/textures");  // cabinet body
    addTexture(arcade[ARCADE_MACHINE], 1, "arcade2_BaseColor).jpg",   "models/arcade/arcade_machine/textures");  // glass + screen
    // the file is Y-up, in centimetres: 109.5 x 209 x 92 cm, but NOT centred at 0:
    // its centre is at x = -166.7, z = 170.5 (bottom already at y = 0).
    // scale 0.009 -> 1.88 m tall, 0.99 m wide, 0.83 m deep.
    // we want its centre at (-4, 0, -3.535) (back wall at z = -4, half depth 0.415, gap 0.05),
    // so pos = wanted centre - scale * file centre = (-4 + 1.500, 0, -3.535 - 1.534)
    arcade[ARCADE_MACHINE].pos   = glm::vec3(-2.5f, 0.0f, -5.069f);
    arcade[ARCADE_MACHINE].scale = glm::vec3(0.009f);

    arcade[CLAW_MACHINE].model = new Model("models/arcade/claw_machine/source/Claw_FBX.fbx");
    arcade[CLAW_MACHINE].pos = glm::vec3(0.259f, 0.003f, 0.108f);
    arcade[CLAW_MACHINE].scale = glm::vec3(0.442f);

    // claw: replace the missing .psd with the metal texture
    Texture metal;
    metal.id = makeClawMetalTexture();
    metal.type = "texture_diffuse";
    metal.path = "generated_claw_metal";
    arcade[CLAW_MACHINE].model->meshes[1].textures.clear();     // remove the broken .psd entry first!
    arcade[CLAW_MACHINE].model->meshes[1].textures.push_back(metal);

    // toys: the file does not link their texture, so we add it ourselves
    int toyMeshes[5] = { 11, 12, 14, 15, 16 };
    for (int t = 0; t < 5; t++)
        addTexture(arcade[CLAW_MACHINE], toyMeshes[t], "Claw_Machine_Toys_Diffuse_1.png", "models/arcade/claw_machine/textures");

    // prize wheel ("Wheel of Fortune" by nyu_grad_alley_2020, Sketchfab, CC BY)
    arcade[PRIZE_WHEEL].model = new Model("models/arcade/prize_wheel/scene.gltf", true);
    arcade[PRIZE_WHEEL].pos = glm::vec3(-1.5f, 0.02f, -0.35f);
    arcade[PRIZE_WHEEL].scale = glm::vec3(0.26f);

    // basketball arcade ("Basketball Arcade" by LordSamueliSolo / Lady Lion Studios, Sketchfab, CC BY)
    arcade[BASKETBALL].model = new Model("models/arcade/basketball/scene.gltf", true);
    arcade[BASKETBALL].pos = glm::vec3(4.156f, -0.009f, -0.033f);
    arcade[BASKETBALL].rot = glm::vec3(0.0f, 180.0f, 0.0f);
    arcade[BASKETBALL].scale = glm::vec3(0.016f);
    // mesh 0 holds all 4 balls (each 11.3 wide). Take out the front one (centre below,
    // radius 7 > 11.3 / 2) as its own mesh, so only that ball gets thrown
    BALL_MESH = splitMesh(arcade[BASKETBALL], 0, glm::vec3(76.28f, 48.35f, 3.08f), 7.0f);

    // boxing machine ("boxing machine" by ikkakadoen / L-Scripts, Sketchfab, CC BY)
    arcade[BOXING_MACHINE].model = new Model("models/arcade/boxing_machine/scene.gltf");
    arcade[BOXING_MACHINE].pos = glm::vec3(-5.39f, 1.0f, 2.0f);
    arcade[BOXING_MACHINE].rot = glm::vec3(0.0f, 90.0f, 0.0f);
    arcade[BOXING_MACHINE].scale = glm::vec3(2.0f);

    // air hockey table ("Air Hockey Arcade" by Lady Lion Studios, Sketchfab, CC BY)
    arcade[AIR_HOCKEY].model = new Model("models/arcade/air_hockey/scene.gltf", true);
    arcade[AIR_HOCKEY].pos = glm::vec3(-0.10f, 0.0f, 0.72f);
    arcade[AIR_HOCKEY].scale = glm::vec3(0.47f);

    // sofa ("Old Couch" by oisougabo, Sketchfab, CC BY)
    arcade[SOFA].model = new Model("models/arcade/sofa/source/Couch_low.fbx");
    for (int m = 0; m < (int)arcade[SOFA].model->meshes.size(); m++)   // the file links no texture
        addTexture(arcade[SOFA], m, "Couch_Base_Color.png", "models/arcade/sofa/textures");  
  
    arcade[SOFA].pos = glm::vec3(-4.0f, -0.006f, 3.53f);
    arcade[SOFA].rot = glm::vec3(0.0f, 180.0f, 0.0f);
    arcade[SOFA].scale = glm::vec3(0.0085f);
 

    // interaction zones: { name, centre on the floor, range, max angle, focus camera position, what it looks at }
// 0 arcade machine: player stands in front (+z); camera looks at the screen
    arcadeTargets[0] = { "Arcade machine", glm::vec3(-4.0f, 0.0f, -3.54f), 1.8f, 35.0f,
                         glm::vec3(-4.0f, 1.6f, -2.0f),  glm::vec3(-4.0f, 1.35f, -3.5f) };
    // 1 claw machine: camera looks down through the glass at the claw
    arcadeTargets[1] = { "Claw machine",   glm::vec3(1.5f, 0.0f, -3.44f), 1.8f, 30.0f,
                         glm::vec3(1.5f, 1.75f, -2.1f), glm::vec3(1.5f, 1.2f, -3.45f) };
    // 2 prize wheel: camera faces the axle (-1.5, 1.07, -3.44), far enough to see the whole wheel
    arcadeTargets[2] = { "Prize wheel",    glm::vec3(-1.5f, 0.0f, -3.53f), 2.0f, 35.0f,
                         glm::vec3(-1.5f, 1.2f, -1.2f),  glm::vec3(-1.5f, 1.07f, -3.44f) };
    // 3 basketball: player stands at the ball pit (-x end); camera behind the pit, looking towards the hoop
    arcadeTargets[3] = { "Basketball",     glm::vec3(3.79f, 0.0f, 0.0f),  2.3f, 35.0f,
                         glm::vec3(1.4f, 2.0f, 0.0f),   glm::vec3(4.4f, 1.5f, 0.0f) };
}

// called by the interaction system when the player presses E on target i
void startArcadeInteraction(int i) { arcadeActive[i] = true;  arcadeTimer[i] = 0.0f; }
// called when the interaction is over: back to the initial state
void resetArcadeInteraction(int i) { arcadeActive[i] = false; arcadeTimer[i] = 0.0f; }

// horror mode (key H, the shared `horror` flag): how strong the horror effects are right now.
// 0 = normal, 1 = full horror. It eases in over 2 s when H is pressed and back out when it is
// pressed again, so every object glides back to its normal state instead of jumping
float horrorFade = 0.0f;

// advance animations every frame
void updateArcade(float dt)
{
    for (int i = 0; i < 4; i++)
        if (arcadeActive[i])
        {
            arcadeTimer[i] += dt;
            if (arcadeTimer[i] > INTERACT_TIME)   // animation over -> back to the initial state
                resetArcadeInteraction(i);
        }

    // move horrorFade towards 1 (horror on) or 0 (off), by at most 0.5 per second
    float goal = horror ? 1.0f : 0.0f;
    horrorFade += glm::clamp(goal - horrorFade, -0.5f * dt, 0.5f * dt);
}

// draw only ONE mesh of a model (e.g. just the screen), with its own extra matrix and tint
void drawMesh(const Shader& s, const SceneObject& o, int mesh,
              const glm::mat4& extra = glm::mat4(1.0f), const glm::vec3& tint = glm::vec3(1.0f))
{
    if (o.model == nullptr) return;
    s.setMat4("model", objectMatrix(o) * extra);
    s.setVec3("tint", tint);
    o.model->meshes[mesh].Draw(s);
}

// ---------------------------------------------------------------------
// interaction 0: the arcade machine's screen turns on and cycles colours
// ---------------------------------------------------------------------
const int ARCADE_SCREEN_MESH = 1;   // mesh 1 = glass + screen, mesh 0 = cabinet

glm::vec3 arcadeScreenTint(float t)
{
    // 4 colours, each shown for 0.5 s, blending smoothly into the next
    glm::vec3 colours[4] = {
        glm::vec3(1.0f, 0.15f, 0.15f),   // red
        glm::vec3(0.15f, 1.0f, 0.3f),    // green
        glm::vec3(0.2f, 0.4f, 1.0f),     // blue
        glm::vec3(1.0f, 0.2f, 1.0f),     // magenta
    };
    float step  = t / 0.5f;                       // which colour we are on (with fraction)
    int   a     = (int)step % 4;                  // current colour
    int   b     = (a + 1) % 4;                    // next colour
    float blend = step - (int)step;               // 0..1 between them
    glm::vec3 c = glm::mix(colours[a], colours[b], blend);

    float flicker  = 0.8f + 0.2f * sin(t * 40.0f);               // fast CRT flicker
    float fadeIn   = glm::clamp(t / 0.3f, 0.0f, 1.0f);           // switch on over 0.3 s
    float fadeOut  = glm::clamp((INTERACT_TIME - t) / 0.3f, 0.0f, 1.0f);  // switch off at the end
    float strength = 6.0f * flicker * fadeIn * fadeOut;          // the screen texture is very dark -> boost

    // strength 0 -> tint 1 (normal); full strength -> bright colour
    return glm::mix(glm::vec3(1.0f), c * 6.0f, strength / 6.0f);
}

// ---------------------------------------------------------------------
// interaction 1: the claw drops into the toys, grabs, and rises again
// ---------------------------------------------------------------------
const int   CLAW_MESH = 1;
const float CLAW_DROP = 0.55f;   // in the FILE's units (x 0.442 scale = about 24 cm)

glm::mat4 clawAnimation(float t)
{
    float down;                                                        // 0 = top, 1 = fully down
    if (t < 1.5f) down = glm::smoothstep(0.0f, 1.5f, t);          // lowering
    else if (t < 2.2f) down = 1.0f;                                    // grabbing
    else if (t < 3.7f) down = 1.0f - glm::smoothstep(2.2f, 3.7f, t);  // rising
    else               down = 0.0f;                                    // back at the top

    float shake = (t > 1.5f && t < 2.2f) ? 0.02f * sin(t * 60.0f) : 0.0f;   // small side shake while grabbing
    return glm::translate(glm::mat4(1.0f), glm::vec3(shake, -CLAW_DROP * down, 0.0f));
}
// ---------------------------------------------------------------------
// interaction 2: the prize wheel spins fast, slows down and stops
// ---------------------------------------------------------------------
const int       WHEEL_MESH = 0;
const glm::vec3 WHEEL_AXLE = glm::vec3(0.0f, 4.03f, -11.87f);   // centre of the wheel, in FILE units

glm::mat4 wheelSpin(float t)
{
    float p = glm::clamp(t / 3.5f, 0.0f, 1.0f);   // progress 0..1 over 3.5 s
    float eased = 1.0f - pow(1.0f - p, 3.0f);          // fast at the start, slow at the end
    float angle = eased * 3.0f * 360.0f;               // exactly 3 full turns -> ends where it started

    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, WHEEL_AXLE);                                       // 3. move back
    m = glm::rotate(m, glm::radians(-angle), glm::vec3(0.0f, 0.0f, 1.0f));   // 2. spin around z
    m = glm::translate(m, -WHEEL_AXLE);                                      // 1. centre at the origin
    return m;
}
// ---------------------------------------------------------------------
// interaction 3: a ball flies in an arc into the hoop, drops through the net,
// squashes when it lands and rolls back to the pit
// ---------------------------------------------------------------------
// BALL_MESH is declared near the top of the file (set by splitMesh in loadArcade)
const glm::vec3 BALL_CENTRE = glm::vec3(76.28f, 48.35f, 3.08f);   // centre of the thrown ball, FILE units
const glm::vec3 TO_HOOP     = glm::vec3(-31.0f, 101.5f, -2.0f) - BALL_CENTRE;   // hoop - ball = (-107.28, 53.15, -5.08)
const float     ARC_HEIGHT = 40.0f;                              // how much higher than a straight line

glm::mat4 ballThrow(float t)
{
    glm::vec3 offset(0.0f);                 // where the ball is, relative to its start
    glm::vec3 squash(1.0f);                 // its scale (1,1,1 = round)

    if (t < 1.2f)                           // 1. flying: straight line to the hoop + a bump upwards
    {
        float p = t / 1.2f;
        offset = TO_HOOP * p;
        offset.y += ARC_HEIGHT * 4.0f * p * (1.0f - p);
    }
    else if (t < 1.5f)                      // 2. dropping through the net
    {
        float p = (t - 1.2f) / 0.3f;
        offset = TO_HOOP + glm::vec3(0.0f, -20.0f * p, 0.0f);
    }
    else if (t < 1.75f)                     // 3. squash on landing, then back to round
    {
        offset = TO_HOOP + glm::vec3(0.0f, -20.0f, 0.0f);
        float k = sin(3.14159f * (t - 1.5f) / 0.25f);          // 0 -> 1 -> 0
        squash = glm::vec3(1.0f + 0.25f * k, 1.0f - 0.35f * k, 1.0f + 0.25f * k);
    }
    else if (t < 3.6f)                      // 4. rolling back to the pit
    {
        float p = glm::smoothstep(1.75f, 3.6f, t);
        offset = (TO_HOOP + glm::vec3(0.0f, -20.0f, 0.0f)) * (1.0f - p);
    }
    // after 3.6 s: offset 0, squash 1 -> exactly the starting state

    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, offset);                  // 3. move along the path
    m = glm::translate(m, BALL_CENTRE);             // 2b. back to its place
    m = glm::scale(m, squash);                      // 2a. squash around its own centre
    m = glm::translate(m, -BALL_CENTRE);            // 1. centre at the origin
    return m;
}

// ---------------------------------------------------------------------
// HORROR MODE: objects move slowly on their own.
// every function gets h = horrorFade: with h = 0 it returns "no change"
// (identity matrix / white tint), so the objects are back in their normal state
// ---------------------------------------------------------------------
// apply m around `pivot` instead of the origin: move pivot to origin, transform, move back
glm::mat4 aroundPivot(const glm::vec3& pivot, const glm::mat4& m)
{
    return glm::translate(glm::mat4(1.0f), pivot) * m * glm::translate(glm::mat4(1.0f), -pivot);
}

// a random-looking on/off switch that changes 12 times per second.
// same idea as noise() for pixels: the same step number always gives the same "random" value
float flicker(float time, float onChance)
{
    float step = floor(time * 12.0f);
    float r = glm::fract(sin(step * 12.9898f) * 43758.5453f);   // pseudo-random 0..1 for this step
    return (r < onChance) ? 1.0f : 0.0f;
}

// arcade screen: a dim red glow that glitches on and off
glm::vec3 horrorScreenTint(float time, float h)
{
    glm::vec3 red = glm::vec3(4.0f, 0.4f, 0.4f) * (0.3f + 0.7f * flicker(time, 0.6f));
    return glm::mix(glm::vec3(1.0f), red, h);
}

// claw: creeps down and back up about every 10 s, with sudden sideways twitches
glm::mat4 horrorClaw(float time, float h)
{
    float down   = 0.5f - 0.5f * cos(time * 0.6f);                   // 0 -> 1 -> 0, smoothly
    float twitch = 0.03f * sin(time * 40.0f) * flicker(time, 0.25f); // short jerks, 25% of the time
    return glm::translate(glm::mat4(1.0f), h * glm::vec3(twitch, -CLAW_DROP * 0.7f * down, 0.0f));
}

// prize wheel: rocks back and forth (+-25 degrees) around its axle
glm::mat4 horrorWheel(float time, float h)
{
    float angle = h * 25.0f * sin(time * 0.5f);
    return aroundPivot(WHEEL_AXLE, glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 0.0f, 1.0f)));
}

// air hockey: the red pusher slides across the table by itself (FILE units, table is 4.4 long)
const int HOCKEY_PUSHER_MESH = 7;
glm::mat4 horrorPusher(float time, float h)
{
    float x = -1.6f * (0.5f - 0.5f * cos(time * 0.9f));   // towards the middle and back
    float z = 0.4f * sin(time * 1.3f);                     // and from side to side
    return glm::translate(glm::mat4(1.0f), h * glm::vec3(x, 0.0f, z));
}

// sofa: the 4 cushions "breathe", each scaled around its own centre (FILE units, from the inspector)
const int       SOFA_CUSHIONS[4]       = { 1, 2, 4, 5 };   // seat right, seat left, back right, back left
const glm::vec3 SOFA_CUSHION_CENTRE[4] = { glm::vec3( 44.1f, 36.5f,  17.7f), glm::vec3(-43.7f, 35.2f,  19.7f),
                                           glm::vec3( 51.2f, 60.2f, -28.6f), glm::vec3(-49.9f, 60.8f, -25.1f) };
glm::mat4 horrorBreath(float time, float h, int c)
{
    float b = h * sin(time * 1.2f + c);                     // + c: each cushion a little out of step
    glm::vec3 grow(1.0f + 0.02f * b, 1.0f + 0.07f * b, 1.0f + 0.02f * b);   // mostly taller/flatter
    return aroundPivot(SOFA_CUSHION_CENTRE[c], glm::scale(glm::mat4(1.0f), grow));
}

// draw the scene
void drawArcade(const Shader& s, float time)
{
    float h = horrorFade;   // 0 = normal, 1 = full horror

    for (int i = 0; i < 6; i++)
        drawSurface(s, arcadeRoom[i]);

    for (int i = 0; i < ARCADE_COUNT; i++)
    {
        if (i == ARCADE_MACHINE)
        {
            // screen: interaction 0 colours first; otherwise the horror glitch (white = normal when h = 0)
            glm::vec3 screen = arcadeActive[0] ? arcadeScreenTint(arcadeTimer[0]) : horrorScreenTint(time, h);
            drawMesh(s, arcade[i], 0);
            drawMesh(s, arcade[i], ARCADE_SCREEN_MESH, glm::mat4(1.0f), screen);
        }
        else if (i == CLAW_MACHINE)
        {
            drawMesh(s, arcade[i], 2);                       // cabinet
            glm::mat4 claw = arcadeActive[1] ? clawAnimation(arcadeTimer[1]) : horrorClaw(time, h);
            drawMesh(s, arcade[i], CLAW_MESH, claw);         // the claw: interaction 1, or horror creeping
            int toys[5] = { 11, 12, 14, 15, 16 };            // the toys inside
            for (int t = 0; t < 5; t++)
                drawMesh(s, arcade[i], toys[t]);
            // not drawn: 0 and 13 (glass), 3-10 (extra toys from the showcase)
        }
        else if (i == PRIZE_WHEEL)
        {
            drawMesh(s, arcade[i], 16);    // stand
            glm::mat4 spin = arcadeActive[2] ? wheelSpin(arcadeTimer[2]) : horrorWheel(time, h);
            drawMesh(s, arcade[i], WHEEL_MESH, spin);   // wheel: interaction 2, or horror rocking
            drawMesh(s, arcade[i], 15);    // needle
            // not drawn: 1-14 (text labels, their font texture is not included)
        }
        else if (i == BASKETBALL)
        {
            int parts[6] = { 1, 5, 2, 3, 4, 6 };            // frame, wood, backboard, hoop, net, netting
            for (int p = 0; p < 6; p++)
                drawMesh(s, arcade[i], parts[p]);
            glm::mat4 ball = arcadeActive[3] ? ballThrow(arcadeTimer[3]) : glm::mat4(1.0f);
            drawMesh(s, arcade[i], 0);                       // the other 3 balls, resting in the pit
            drawMesh(s, arcade[i], BALL_MESH, ball);         // the front ball, thrown during interaction 3
            // not drawn: 7 (Sketchfab's huge background sphere)
        }
        else if (i == AIR_HOCKEY)
        {
            for (int m = 1; m < (int)arcade[i].model->meshes.size(); m++)
            {
                if (m == 5) continue;                        // 5 = glass divider (transparent)
                glm::mat4 extra = (m == HOCKEY_PUSHER_MESH) ? horrorPusher(time, h) : glm::mat4(1.0f);
                drawMesh(s, arcade[i], m, extra);            // the red pusher slides by itself in horror mode
            }
            // not drawn: 0 (Sketchfab's background sphere), 5 (glass)
        }
        else if (i == SOFA)
        {
            for (int m = 0; m < (int)arcade[i].model->meshes.size(); m++)
            {
                glm::mat4 extra = glm::mat4(1.0f);
                for (int c = 0; c < 4; c++)                  // is this mesh one of the 4 cushions?
                    if (m == SOFA_CUSHIONS[c]) extra = horrorBreath(time, h, c);
                drawMesh(s, arcade[i], m, extra);            // cushions breathe in horror mode
            }
        }
        else
            drawObject(s, arcade[i]);
    }
}

#endif
