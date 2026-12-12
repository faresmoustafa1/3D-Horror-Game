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

#include <array>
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

void setInteraction(Scene& scene, const char* name, Interaction interaction,
                    glm::vec3 motion, float range, float angle, glm::vec3 focusOffset,
                    glm::vec3 horrorDrift = glm::vec3(0), glm::vec3 horrorSway = glm::vec3(0))
{
    GameObject* object = scene.find(name);
    if (!object || !object->model->loadedFromFile()) {
        return;
    }
    object->interactive = true;
    object->interaction = interaction;
    object->motion = motion;
    object->interactRange = range;
    object->interactAngleDeg = angle;
    object->horrorDrift = horrorDrift;
    object->horrorSway = horrorSway;
    const glm::vec3 center = (object->model->boundsMin() + object->model->boundsMax()) * 0.5f;
    object->focusCamTarget = glm::vec3(object->getModelMatrix() * glm::vec4(center, 1));
    object->focusCamPos = object->focusCamTarget + focusOffset;
}

// The name the player sees (window title, "E Inspect ..." prompt, console).
void setDisplayName(Scene& scene, const char* name, const char* displayName)
{
    if (GameObject* object = scene.find(name)) {
        object->displayName = displayName;
    }
}

// Horror mode: how far a prop slides (meters) and how much it rocks / tilts /
// swivels (degrees, x pitch, y yaw, z roll) on its own while horror is on.
// Works for ANY prop (interactive or not); Interactions::update animates it.
// Call it AFTER setInteraction() for the same prop (that one resets these values).
void setHorrorMotion(Scene& scene, const char* name, glm::vec3 drift, glm::vec3 sway)
{
    if (GameObject* object = scene.find(name)) {
        object->horrorDrift = drift;
        object->horrorSway = sway;
    }
}

// All pieces share the east wall's visibility rule in overview cameras.
void addWindowedWall(Scene& scene, ModelLibrary& library, const std::string& key, GLuint wallTex)
{
    const glm::vec3 window = scene.moonWindowCenter;
    const glm::vec2 half = scene.moonWindowHalfSize;
    const float bottom = window.y - half.x;
    const float top = window.y + half.x;
    const float nearEnd = window.z - half.y;
    const float farEnd = window.z + half.y;
    const float wallX = window.x + WALL_THICKNESS * 0.5f;

    auto addPiece = [&](const char* part, glm::vec3 size, glm::vec3 center, GLuint texture) -> GameObject& {
        std::vector<Mesh> meshes;
        meshes.push_back(Primitives::makeBox(size, WALL_TILE_SIZE, texture, false));
        const std::string modelKey = key + "_east_" + part;
        Model* model = library.add(modelKey,
            std::make_unique<Model>(std::move(meshes), modelKey, -size * 0.5f, size * 0.5f));
        auto& piece = scene.walls.emplace_back(std::make_unique<GameObject>("wall_east", model, center));
        return *piece;
    };
    auto addWall = [&](const char* part, float y0, float y1, float z0, float z1) {
        addPiece(part, {WALL_THICKNESS, y1 - y0, z1 - z0},
                 {wallX, (y0 + y1) * 0.5f, (z0 + z1) * 0.5f}, wallTex);
    };

    addWall("lower", 0.0f, bottom, scene.bounds.minZ, scene.bounds.maxZ);
    addWall("upper", top, WALL_HEIGHT, scene.bounds.minZ, scene.bounds.maxZ);
    addWall("north_jamb", bottom, top, scene.bounds.minZ, nearEnd);
    addWall("south_jamb", bottom, top, farEnd, scene.bounds.maxZ);

    // Frosted glass showing the cool night outside, recessed behind the frame.
    constexpr int resolution = 16;
    std::array<unsigned char, resolution * resolution * 4> pixels{};
    for (int y = 0; y < resolution; ++y) {
        for (int x = 0; x < resolution; ++x) {
            const int offset = (y * resolution + x) * 4;
            const int grain = (x * 37 + y * 29 + x * y * 11) % 30;
            const int shade = 68 + (resolution - y) * 5 + grain;
            pixels[offset] = pixels[offset + 1] = pixels[offset + 2] = static_cast<unsigned char>(shade);
            pixels[offset + 3] = 255;
        }
    }
    const GLuint glassTexture = TextureCache::loadFromRGBA("night_window_glass", pixels.data(),
                                                           resolution, resolution);
    auto& glass = addPiece("glass", {0.025f, half.x * 2.0f, half.y * 2.0f},
                           {window.x + 0.16f, window.y, window.z}, glassTexture);
    glass.tintColor = {0.15f, 0.24f, 0.32f};
    glass.emission = {0.16f, 0.34f, 0.54f};

    constexpr float frameWidth = 0.065f;
    auto addFrame = [&](const char* part, float y, float z, float height, float width) {
        auto& bar = addPiece(part, {0.14f, height, width}, {window.x + 0.015f, y, z}, wallTex);
        bar.tintColor = {0.44f, 0.48f, 0.49f};
    };
    addFrame("sill", bottom, window.z, frameWidth, half.y * 2.0f + frameWidth);
    addFrame("lintel", top, window.z, frameWidth, half.y * 2.0f + frameWidth);
    addFrame("left_frame", window.y, nearEnd, half.x * 2.0f, frameWidth);
    addFrame("right_frame", window.y, farEnd, half.x * 2.0f, frameWidth);
    addFrame("middle_frame", window.y, window.z, half.x * 2.0f, frameWidth);
    addFrame("cross_frame", window.y, window.z, frameWidth, half.y * 2.0f);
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
    addWindowedWall(scene, library, key, wallTex);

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

// One light of each type, shared by normal and horror lighting.
void addRoomLights(Scene& scene, ModelLibrary& library, const glm::vec3& pointPos)
{
    LightPlaceholder moon;
    moon.type = LightPlaceholder::Type::Directional;
    moon.direction = glm::normalize(glm::vec3(-0.81f, -0.50f, -0.25f));
    moon.color = glm::vec3(0.50f, 0.70f, 1.0f);
    moon.intensity = 1.08f;
    scene.lights.push_back(moon);

    LightPlaceholder lamp;
    lamp.type = LightPlaceholder::Type::Point;
    lamp.position = pointPos;
    lamp.color = glm::vec3(1.0f, 0.9f, 0.7f);
    lamp.intensity = 1.05f;
    scene.lights.push_back(lamp);

    constexpr unsigned char diffuser[] = {218, 213, 197, 255};
    const GLuint lens = TextureCache::loadFromRGBA("ceiling_diffuser", diffuser, 1, 1);
    const glm::vec3 size(0.58f, 0.11f, 0.33f);
    std::vector<Mesh> fixtureMeshes;
    fixtureMeshes.push_back(Primitives::makeBox(size, 1.0f, lens, false));
    const std::string modelKey = scene.name + "_ceiling_fixture";
    Model* fixture = library.add(modelKey,
        std::make_unique<Model>(std::move(fixtureMeshes), modelKey, -size * 0.5f, size * 0.5f));
    scene.walls.push_back(std::make_unique<GameObject>(
        "ceiling_fixture", fixture, glm::vec3(pointPos.x, WALL_HEIGHT - size.y * 0.5f, pointPos.z)));
    scene.ceilingFixture = scene.walls.back().get();
    scene.ceilingFixture->tintColor = {0.31f, 0.30f, 0.28f};

    LightPlaceholder spot;
    spot.type = LightPlaceholder::Type::Spot;
    // Game attaches the flashlight to the player before uploading the light.
    spot.color = glm::vec3(0.84f, 0.93f, 1.0f);
    spot.intensity = 2.2f;
    spot.innerCutoffDeg = 13.0f;
    spot.outerCutoffDeg = 23.0f;
    scene.lights.push_back(spot);
}

} // namespace

namespace SceneFactory {

std::unique_ptr<Scene> buildWard(ModelLibrary& library)
{
    auto scene = std::make_unique<Scene>("Ward");

    // Patient bay, central aisle and waiting area.
    // Compact ward (10 x 10.4 m): the old room had a big empty floor in the middle.
    scene->bounds = { -5.6f, 5.0f, -6.8f, 3.6f };
    // ~1.2 m from the south wall, so the third-person camera has room behind the nurse.
    scene->playerStart = glm::vec3(0.0f, 0.0f, 2.4f);
    scene->playerStartYaw = -90.0f; // facing into the room (-Z)
    scene->clearColor = glm::vec3(0.02f, 0.02f, 0.03f);

    scene->moonWindowCenter = {scene->bounds.maxX, 2.14f, 1.8f};
    scene->moonWindowHalfSize = {0.65f, 1.13f};
    buildRoomShell(*scene, library, "ward", AssetPaths::WARD_FLOOR_MODEL,
                   AssetPaths::WARD_FLOOR_TEXTURE, AssetPaths::WARD_WALL_TEXTURE,
                   AssetPaths::WARD_CEILING_TEXTURE);

    using namespace AssetPaths;
    const PropDef props[] = {
        { "hospital_bed",  WARD_BED,           WARD_BED_TEX,           { -3.45f, 0.0f, -3.45f },  90.0f, 1.05f },
        { "wheelchair",    WARD_WHEELCHAIR,    WARD_WHEELCHAIR_TEX,    {  1.6f, 0.0f,  0.6f },  -25.0f, 1.00f },
        { "iv_stand",      WARD_IV_STAND,      WARD_IV_STAND_TEX,      { -3.55f, 0.0f, -5.15f },  15.0f, 1.95f },
        { "curtain",       WARD_CURTAIN,       WARD_CURTAIN_TEX,       { -3.65f, 0.0f, -3.65f },  90.0f, 2.60f },
        { "cabinet",       WARD_CABINET,       WARD_CABINET_TEX,       {  4.3f, 0.0f, -6.27f },  -90.0f, 1.85f },
        // At the head of the bed on the room side, so it is visible (it used to
        // be hidden behind the curtain in the corner).
        { "bedside_table", WARD_BEDSIDE_TABLE, WARD_BEDSIDE_TABLE_TEX, { -4.3f, 0.0f, -2.5f },   90.0f, 0.87f },
        { "heart_monitor", WARD_HEART_MONITOR, WARD_HEART_MONITOR_TEX, { -1.6f, 0.0f, -4.15f },  15.0f, 1.36f },
        { "visitor_chair", WARD_VISITOR_CHAIR, WARD_VISITOR_CHAIR_TEX, {  2.6f, 0.0f,  3.1f },  -90.0f, 0.89f },
    };
    placeProps(*scene, library, props, sizeof(props) / sizeof(props[0]));

    setInteraction(*scene, "wheelchair", Interaction::Translate, { -0.9f, 0, 0.08f },
                   2.65f, 29.0f, { -1.6f, 0.65f, 1.7f }, { -0.36f, 0, 0 });
    setInteraction(*scene, "iv_stand", Interaction::Rotate, { 0, 21, 8 },
                   2.55f, 24.0f, { 2.28f, 0.21f, -1.34f });
    setInteraction(*scene, "heart_monitor", Interaction::Color, { 0.97f, 0.09f, 0.10f },
                   2.4f, 25.0f, { 1.45f, 0.77f, 0.94f });
    setInteraction(*scene, "visitor_chair", Interaction::Scale, { 0.15f, 0.26f, 0.12f },
                   2.6f, 30.0f, { 0.6f, 0.75f, -2.3f });

    setDisplayName(*scene, "hospital_bed", "Hospital bed");
    setDisplayName(*scene, "wheelchair", "Wheelchair");
    setDisplayName(*scene, "iv_stand", "IV stand");
    setDisplayName(*scene, "curtain", "Privacy curtain");
    setDisplayName(*scene, "cabinet", "Medicine cabinet");
    setDisplayName(*scene, "bedside_table", "Bedside table");
    setDisplayName(*scene, "heart_monitor", "Heart monitor");
    setDisplayName(*scene, "visitor_chair", "Waiting bench");

    // Horror: the ward comes alive (the wheelchair's creep is set above).
    //                                      drift (m)                 sway (deg)
    setHorrorMotion(*scene, "hospital_bed",  { 0.12f, 0.0f, 0.0f },   { 0.0f, 1.5f, 0.0f });
    setHorrorMotion(*scene, "bedside_table", { 0.0f, 0.0f, 0.10f },   { 0.0f, 4.0f, 0.0f });

    // The bed's cloth texture is the same green as the walls: a cool, pale
    // tint makes it stand out (set before finishSetup so resets keep it).
    if (GameObject* bed = scene->find("hospital_bed")) {
        bed->tintColor = glm::vec3(0.85f, 0.95f, 1.15f);
    }
    setHorrorMotion(*scene, "curtain",       { 0.0f, 0.0f, 0.0f },    { 0.0f, 0.0f, 1.5f });
    setHorrorMotion(*scene, "iv_stand",      { 0.0f, 0.0f, 0.0f },    { 3.0f, 0.0f, 5.0f });
    setHorrorMotion(*scene, "heart_monitor", { 0.18f, 0.0f, 0.12f },  { 0.0f, 8.0f, 0.0f });
    setHorrorMotion(*scene, "cabinet",       { 0.0f, 0.0f, 0.0f },    { 0.0f, 0.0f, 1.5f });
    setHorrorMotion(*scene, "visitor_chair", { 0.0f, 0.0f, -0.15f },  { 0.0f, 2.0f, 0.0f });

    addRoomLights(*scene, library, glm::vec3(0.0f, WALL_HEIGHT - 0.2f, -3.0f));

    scene->finishSetup();
    return scene;
}

std::unique_ptr<Scene> buildOperatingRoom(ModelLibrary& library)
{
    auto scene = std::make_unique<Scene>("Operating Room");

    // Central surgical bay with a clear approach from the south.
    // The south half used to be ~5 m of empty floor: the south wall now sits
    // closer to the equipment (all props and the window are unchanged).
    scene->bounds = { -4.65f, 4.65f, -5.5f, 3.6f };
    scene->playerStart = glm::vec3(0.0f, 0.0f, 2.7f);
    scene->playerStartYaw = -90.0f;
    scene->clearColor = glm::vec3(0.01f, 0.03f, 0.02f);

    scene->moonWindowCenter = {scene->bounds.maxX, 2.12f, -0.85f};
    scene->moonWindowHalfSize = {0.57f, 1.0f};
    buildRoomShell(*scene, library, "or", AssetPaths::OR_FLOOR_MODEL,
                   AssetPaths::OR_FLOOR_TEXTURE, AssetPaths::OR_WALL_TEXTURE,
                   AssetPaths::OR_CEILING_TEXTURE);

    using namespace AssetPaths;
    const PropDef props[] = {
        { "operating_table",    OR_TABLE,          OR_TABLE_TEX,          {  0.0f, 0.0f, -2.0f },   0.0f, 0.92f },
        { "surgical_lamp",      OR_LAMP,           OR_LAMP_TEX,           {  0.6f, 2.04f,-2.0f },   0.0f, 1.16f },
        { "instrument_trolley", OR_INSTRUMENT_TROLLEY,      OR_INSTRUMENT_TROLLEY_TEX,      { -1.7f, 0.0f, -0.9f },  30.0f, 0.96f },
        { "anaesthesia",       OR_ANAESTHESIA,    OR_ANAESTHESIA_TEX,    { -1.6f, 0.0f, -3.6f }, -15.0f, 1.48f },
        // In the moonlight patch from the window, so the directional light visibly hits a prop.
        { "kick_bucket",       OR_KICK_BUCKET,    OR_KICK_BUCKET_TEX,    {  1.3f, 0.0f, -1.75f },  0.0f, 0.31f },
        { "surgical_stool",    OR_STOOL,          OR_STOOL_TEX,          {  3.55f, 0.0f, -4.15f },  10.0f, 0.62f },
        { "supply_pendant",    OR_SUPPLY_PENDANT, OR_SUPPLY_PENDANT_TEX, { -3.0f, 0.54f,-4.5f },   0.0f, 2.66f },
        { "equipment_cart",    OR_TROLLEY,        OR_TROLLEY_TEX,        {  2.7f, 0.0f, -2.1f }, -18.0f, 1.04f },
    };
    placeProps(*scene, library, props, sizeof(props) / sizeof(props[0]));

    setInteraction(*scene, "instrument_trolley", Interaction::Translate, { -0.62f, 0, 0.16f },
                   2.6f, 29.0f, { 0.2f, 0.75f, 1.85f }, { -0.25f, 0, 0.08f });
    setInteraction(*scene, "surgical_lamp", Interaction::Rotate, { 0, 12, 9 },
                   2.85f, 29.0f, { 0.42f, -0.86f, 2.03f }, {}, { 0, 4, 4 });
    setInteraction(*scene, "anaesthesia", Interaction::Color, { 0.78f, 0.12f, 0.12f },
                   2.5f, 25.0f, { 0.57f, 0.70f, 2.03f });
    setInteraction(*scene, "kick_bucket", Interaction::Scale, { 0.16f, 0.5f, 0.16f },
                   2.25f, 21.0f, { 0.48f, 0.55f, 0.66f });

    setDisplayName(*scene, "operating_table", "Operating table");
    setDisplayName(*scene, "surgical_lamp", "Surgical lamp");
    setDisplayName(*scene, "instrument_trolley", "Instrument trolley");
    setDisplayName(*scene, "anaesthesia", "Anaesthesia machine");
    setDisplayName(*scene, "kick_bucket", "Kick bucket");
    setDisplayName(*scene, "surgical_stool", "Surgical stool");
    setDisplayName(*scene, "supply_pendant", "Supply pendant");
    setDisplayName(*scene, "equipment_cart", "Equipment cart");

    // Horror: every piece of equipment moves a little on its own.
    //                                           drift (m)                 sway (deg)
    setHorrorMotion(*scene, "operating_table",    { 0.0f, 0.0f, 0.0f },    { 0.0f, 1.2f, 0.0f });
    setHorrorMotion(*scene, "instrument_trolley", { -0.25f, 0.0f, 0.08f }, { 0.0f, 6.0f, 0.0f });
    setHorrorMotion(*scene, "anaesthesia",        { 0.12f, 0.0f, 0.10f },  { 0.0f, 3.0f, 0.0f });
    setHorrorMotion(*scene, "kick_bucket",        { 0.25f, 0.0f, 0.10f },  { 0.0f, 0.0f, 0.0f });
    setHorrorMotion(*scene, "surgical_stool",     { -0.20f, 0.0f, 0.15f }, { 0.0f, 35.0f, 0.0f });
    setHorrorMotion(*scene, "supply_pendant",     { 0.0f, 0.0f, 0.0f },    { 0.0f, 6.0f, 0.0f });
    setHorrorMotion(*scene, "equipment_cart",     { 0.0f, 0.0f, 0.25f },   { 0.0f, 0.0f, 0.0f });
    // (surgical_lamp keeps its own sway from setInteraction above)

    addRoomLights(*scene, library, glm::vec3(2.4f, WALL_HEIGHT - 0.2f, -0.3f));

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
