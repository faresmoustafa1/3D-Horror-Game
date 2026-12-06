// =============================================================================
// SceneFactory.cpp - Example placements for both scenes.
//
// Each prop is ONE line in a table: name, model file, texture override,
// position, yaw (degrees), and real-world height in meters. The height is
// used to auto-scale the model (so it doesn't matter if the file is in cm or m),
// and the prop is then dropped so it stands on its floor height (position.y).
// Set height to 0 to keep the model's original scale.
// =============================================================================
#include "world/SceneFactory.h"

#include "core/Paths.h"
#include "graphics/Model.h"
#include "graphics/ModelLibrary.h"
#include "graphics/Primitives.h"
#include "graphics/Texture.h"
#include "world/AssetPaths.h"

#include <iostream>
#include <string>

namespace {

constexpr float WALL_HEIGHT = 3.2f;     // meters
constexpr float WALL_THICKNESS = 0.2f;  // meters
constexpr float FLOOR_TILE_SIZE = 1.0f; // one texture copy per 1 m
constexpr float WALL_TILE_SIZE = 2.0f;

// One row of a placement table.
struct PropDef {
    const char* name;
    const char* modelPath;       // relative to assets/
    const char* textureOverride; // "" = use the model's own texture
    glm::vec3 position;          // y = height of the surface it stands on
    float yawDeg;
    float heightMeters;          // 0 = keep original scale
};

void placeProps(Scene& scene, ModelLibrary& library, const PropDef* props, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        const PropDef& p = props[i];
        Model* model = library.get(p.modelPath, p.textureOverride);
        GameObject& obj = scene.addObject(p.name, model, p.position, glm::vec3(0.0f, p.yawDeg, 0.0f));
        if (p.heightMeters > 0.0f) {
            obj.scaleToHeight(p.heightMeters);
        }
        obj.placeOnFloor(p.position.y);
    }
}

// Builds the floor, 4 walls and a ceiling around scene.bounds.
void buildRoomShell(Scene& scene, ModelLibrary& library, const std::string& key,
                    const char* floorModelPath, const char* floorTexture,
                    const char* wallTexture, const char* ceilingTexture)
{
    const SceneBounds& b = scene.bounds;
    const float t = WALL_THICKNESS;
    const float width = b.width() + 2.0f * t;  // floor reaches under the walls
    const float depth = b.depth() + 2.0f * t;
    const glm::vec3 center = b.center();

    // ---- Floor: imported model if it exists, otherwise a tiled plane ------
    if (floorModelPath && Paths::fileExists(Paths::asset(floorModelPath))) {
        Model* floorModel = library.get(floorModelPath);
        scene.ground = GameObject(key + "_floor", floorModel, center);
        const glm::vec3 size = floorModel->size();
        if (size.x > 0.0001f && size.z > 0.0001f) {
            // Stretch the floor model to cover the room; keep it thin.
            scene.ground.scale = glm::vec3(width / size.x, 1.0f, depth / size.z);
        }
        // Put the TOP of the floor model at y = 0.
        scene.ground.position.y = -floorModel->boundsMax().y * scene.ground.scale.y;
        std::cout << "[SceneFactory] " << scene.name << ": using imported floor model.\n";
    } else {
        std::vector<Mesh> meshes;
        meshes.push_back(Primitives::makePlane(width, depth, FLOOR_TILE_SIZE,
                                               TextureCache::load(Paths::asset(floorTexture))));
        Model* floorModel = library.add(key + "_floor",
            std::make_unique<Model>(std::move(meshes), key + "_floor",
                                    glm::vec3(-width * 0.5f, 0.0f, -depth * 0.5f),
                                    glm::vec3(width * 0.5f, 0.0f, depth * 0.5f)));
        scene.ground = GameObject(key + "_floor", floorModel, center);
    }

    // ---- Walls (two box shapes: along X and along Z) ----------------------
    const GLuint wallTex = TextureCache::load(Paths::asset(wallTexture));
    std::vector<Mesh> xMeshes;
    xMeshes.push_back(Primitives::makeBox({ width, WALL_HEIGHT, t }, WALL_TILE_SIZE, wallTex, true));
    Model* wallX = library.add(key + "_wall_x",
        std::make_unique<Model>(std::move(xMeshes), key + "_wall_x",
                                glm::vec3(-width * 0.5f, 0.0f, -t * 0.5f),
                                glm::vec3(width * 0.5f, WALL_HEIGHT, t * 0.5f)));
    std::vector<Mesh> zMeshes;
    zMeshes.push_back(Primitives::makeBox({ t, WALL_HEIGHT, b.depth() }, WALL_TILE_SIZE, wallTex, true));
    Model* wallZ = library.add(key + "_wall_z",
        std::make_unique<Model>(std::move(zMeshes), key + "_wall_z",
                                glm::vec3(-t * 0.5f, 0.0f, -b.depth() * 0.5f),
                                glm::vec3(t * 0.5f, WALL_HEIGHT, b.depth() * 0.5f)));

    scene.walls.push_back(std::make_unique<GameObject>(
        "wall_north", wallX, glm::vec3(center.x, 0.0f, b.minZ - t * 0.5f)));
    scene.walls.push_back(std::make_unique<GameObject>(
        "wall_south", wallX, glm::vec3(center.x, 0.0f, b.maxZ + t * 0.5f)));
    scene.walls.push_back(std::make_unique<GameObject>(
        "wall_west", wallZ, glm::vec3(b.minX - t * 0.5f, 0.0f, center.z)));
    scene.walls.push_back(std::make_unique<GameObject>(
        "wall_east", wallZ, glm::vec3(b.maxX + t * 0.5f, 0.0f, center.z)));

    // ---- Ceiling: a plane flipped upside down (rotated 180 deg around X) ---
    std::vector<Mesh> ceilingMeshes;
    ceilingMeshes.push_back(Primitives::makePlane(width, depth, WALL_TILE_SIZE,
                                                  TextureCache::load(Paths::asset(ceilingTexture))));
    Model* ceiling = library.add(key + "_ceiling",
        std::make_unique<Model>(std::move(ceilingMeshes), key + "_ceiling",
                                glm::vec3(-width * 0.5f, 0.0f, -depth * 0.5f),
                                glm::vec3(width * 0.5f, 0.0f, depth * 0.5f)));
    scene.walls.push_back(std::make_unique<GameObject>(
        "ceiling", ceiling, glm::vec3(center.x, WALL_HEIGHT, center.z), glm::vec3(180.0f, 0.0f, 0.0f)));
}

// One light of each type the PDF asks for: directional, point and spot.
// These are DATA ONLY for the Lighting member; nothing in Part A reads them.
void addPlaceholderLights(Scene& scene, const glm::vec3& pointPos, const glm::vec3& spotPos)
{
    LightPlaceholder moon;
    moon.type = LightPlaceholder::Type::Directional;
    moon.direction = glm::normalize(glm::vec3(-0.3f, -1.0f, -0.4f));
    moon.color = glm::vec3(0.6f, 0.65f, 0.9f);
    moon.intensity = 0.3f;
    scene.lights.push_back(moon);

    LightPlaceholder lamp;
    lamp.type = LightPlaceholder::Type::Point;
    lamp.position = pointPos;
    lamp.color = glm::vec3(1.0f, 0.9f, 0.7f);
    scene.lights.push_back(lamp);

    LightPlaceholder spot;
    spot.type = LightPlaceholder::Type::Spot;
    spot.position = spotPos;
    spot.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    spot.color = glm::vec3(1.0f);
    scene.lights.push_back(spot);
}

} // namespace

namespace SceneFactory {

std::unique_ptr<Scene> buildWard(ModelLibrary& library)
{
    auto scene = std::make_unique<Scene>("Ward");

    // Walkable area: 14 m (X) x 18 m (Z)
    scene->bounds = { -7.0f, 7.0f, -9.0f, 9.0f };
    scene->playerStart = glm::vec3(0.0f, 0.0f, 7.5f);
    scene->playerStartYaw = -90.0f; // facing into the room (-Z)
    scene->clearColor = glm::vec3(0.02f, 0.02f, 0.03f);

    buildRoomShell(*scene, library, "ward", AssetPaths::WARD_FLOOR_MODEL,
                   AssetPaths::WARD_FLOOR_TEXTURE, AssetPaths::WARD_WALL_TEXTURE,
                   AssetPaths::WARD_CEILING_TEXTURE);

    using namespace AssetPaths;
    const PropDef props[] = {
        // name               model                 texture override         position (y = floor)      yaw     height
        { "hospital_bed",     WARD_BED,            WARD_BED_TEX,            { -4.5f, 0.00f, -6.0f },   90.0f,  1.00f },
        { "wheelchair",       WARD_WHEELCHAIR,     WARD_WHEELCHAIR_TEX,     {  3.5f, 0.00f,  2.5f }, -150.0f,  0.95f },
        { "iv_stand",         WARD_IV_STAND,       WARD_IV_STAND_TEX,       { -2.6f, 0.00f, -7.2f },    0.0f,  1.90f },
        { "curtain",          WARD_CURTAIN,        WARD_CURTAIN_TEX,        { -1.8f, 0.00f, -4.0f },   90.0f,  2.20f },
        { "cabinet",          WARD_CABINET,        WARD_CABINET_TEX,        {  6.3f, 0.00f, -7.5f },  -90.0f,  1.90f },
        { "bedside_table",    WARD_BEDSIDE_TABLE,  WARD_BEDSIDE_TABLE_TEX,  { -6.2f, 0.00f, -3.2f },   90.0f,  0.75f },
        // The heart monitor stands ON the bedside table (y = table height).
        { "heart_monitor",    WARD_HEART_MONITOR,  WARD_HEART_MONITOR_TEX,  { -6.2f, 0.75f, -3.2f },   90.0f,  0.45f },
        { "visitor_chair",    WARD_VISITOR_CHAIR,  WARD_VISITOR_CHAIR_TEX,  { -3.0f, 0.00f, -2.0f },  -60.0f,  0.90f },
    };
    placeProps(*scene, library, props, sizeof(props) / sizeof(props[0]));

    // Interaction member: mark objects as interactive here, e.g.
    //   if (auto* bed = scene->find("hospital_bed")) { bed->interactive = true; ... }

    // Lighting/Horror member: placeholder lights only (the Part A shader does
    // not use them). PDF: at least 3 lights, each of a different type.
    addPlaceholderLights(*scene,
                         glm::vec3(0.0f, WALL_HEIGHT - 0.2f, -3.0f),   // ceiling lamp (point)
                         glm::vec3(-4.5f, WALL_HEIGHT - 0.2f, -6.0f)); // lamp over the bed (spot)

    scene->finishSetup();
    return scene;
}

std::unique_ptr<Scene> buildOperatingRoom(ModelLibrary& library)
{
    auto scene = std::make_unique<Scene>("Operating Room");

    // Walkable area: 12 m (X) x 16 m (Z)
    scene->bounds = { -6.0f, 6.0f, -8.0f, 8.0f };
    scene->playerStart = glm::vec3(0.0f, 0.0f, 6.5f);
    scene->playerStartYaw = -90.0f;
    scene->clearColor = glm::vec3(0.01f, 0.03f, 0.02f);

    buildRoomShell(*scene, library, "or", AssetPaths::OR_FLOOR_MODEL,
                   AssetPaths::OR_FLOOR_TEXTURE, AssetPaths::OR_WALL_TEXTURE,
                   AssetPaths::OR_CEILING_TEXTURE);

    using namespace AssetPaths;
    const PropDef props[] = {
        // name               model            texture override      position (y = floor)      yaw     height
        { "operating_table",  OR_TABLE,        OR_TABLE_TEX,         {  0.0f, 0.0f, -2.0f },    0.0f,  1.00f },
        { "surgical_lamp",    OR_LAMP,         OR_LAMP_TEX,          {  1.7f, 0.0f, -2.6f },  -45.0f,  2.30f },
        { "tool_tray",        OR_TOOL_TRAY,    OR_TOOL_TRAY_TEX,     { -1.5f, 0.0f, -1.2f },   90.0f,  1.00f },
        { "oxygen_tank",      OR_OXYGEN_TANK,  OR_OXYGEN_TANK_TEX,   { -5.0f, 0.0f, -6.8f },    0.0f,  1.30f },
        { "sink",             OR_SINK,         OR_SINK_TEX,          {  5.3f, 0.0f, -6.5f },  -90.0f,  1.00f },
        { "stretcher",        OR_STRETCHER,    OR_STRETCHER_TEX,     { -3.6f, 0.0f,  3.0f },   90.0f,  0.95f },
        // The X-ray board hangs on the north wall, 1.2 m above the floor.
        { "xray_board",       OR_XRAY_BOARD,   OR_XRAY_BOARD_TEX,    {  0.0f, 1.2f, -7.85f },   0.0f,  0.90f },
        { "trolley",          OR_TROLLEY,      OR_TROLLEY_TEX,       {  3.0f, 0.0f,  0.5f },  -30.0f,  0.95f },
    };
    placeProps(*scene, library, props, sizeof(props) / sizeof(props[0]));

    // Interaction member: mark objects as interactive here.

    // Lighting/Horror member: placeholder lights only (3 different types).
    addPlaceholderLights(*scene,
                         glm::vec3(3.0f, WALL_HEIGHT - 0.2f, 3.0f),    // ceiling lamp (point)
                         glm::vec3(0.0f, WALL_HEIGHT - 0.3f, -2.0f));  // surgical light (spot)

    scene->finishSetup();
    return scene;
}

std::vector<std::unique_ptr<Scene>> buildAll(ModelLibrary& library)
{
    std::vector<std::unique_ptr<Scene>> scenes;
    scenes.push_back(buildWard(library));          // key 1
    scenes.push_back(buildOperatingRoom(library)); // key 2
    return scenes;
}

} // namespace SceneFactory
