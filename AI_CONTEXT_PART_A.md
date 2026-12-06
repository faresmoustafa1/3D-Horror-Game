# AI CONTEXT — Part A (Core & Player) of "Abandoned Hospital"

> **For the AI assistant helping a teammate.** Read this whole file before writing code.
> It describes the code that ALREADY EXISTS (Part A), its exact API, the rules it follows,
> and what each remaining part must deliver to meet the course PDF.
> Do **not** rewrite Part A. Extend it through the hooks described below.

---

## 1. Project summary

* Course: DMET 502 Computer Graphics, GUC, Winter 2026 — Project 2 "3D World Navigation" + horror effect.
* Deadline: **Saturday, December 12, 2026, 11:59 PM**. A compilation error = grade **zero**.
* Theme: **Abandoned Hospital**. Two scenes, switched with keys **1** and **2**:
  * Scene 0 "Ward": hospital bed, wheelchair, IV stand, curtain, cabinet, bedside table, heart monitor, visitor chair (+ optional imported tiled-floor model).
  * Scene 1 "Operating Room": operating table, surgical lamp, tool tray, oxygen tank, sink, stretcher, X-ray board, trolley.
* Player: a **nurse** (human model), first-person by default.
* Tech: C++17, OpenGL **3.3 core profile** (own shaders, no legacy GL), GLFW, GLAD (v1 API: `gladLoadGLLoader`), GLM, Assimp, stb_image, Dear ImGui (linked, not used yet).
* Team: Part A = core & player (done). Part B = camera system. Part C = interactions. Part D = lighting + horror effect.

## 2. Build

* `CMakeLists.txt` at the root. Two dependency modes:
  * vcpkg (`cmake --preset vs2022-vcpkg`), packages in `vcpkg.json`;
  * FetchContent (`cmake --preset ninja-fetch`, needs git + Python). **Verified building with MinGW g++ 14.**
* Libraries available to link (already linked into the `AbandonedHospital` target):
  `glfw`, `glm::glm`, `glad` / `glad::glad`, `assimp::assimp`, `stb_headers`, ImGui (`imgui_lib` with FetchContent, `imgui::imgui` with vcpkg). ImGui backends `imgui_impl_glfw.h` and `imgui_impl_opengl3.h` are available.
* **Adding a .cpp file: append it to `HORROR_SOURCES` in `CMakeLists.txt`**, otherwise you get linker errors.
* Include paths are relative to `src/`, e.g. `#include "player/Player.h"`.
* `GLFW_INCLUDE_NONE` is defined globally. In a .cpp that uses GL, include `<glad/glad.h>` before `<GLFW/glfw3.h>`.
* For audio (bonus), add a library yourself (e.g. miniaudio, single header) — "any additional libraries" are allowed.

## 3. Folder layout

```
CMakeLists.txt  CMakePresets.json  vcpkg.json
shaders/basic.vert  shaders/basic.frag        <- test shaders (Part D replaces)
assets/models/...   assets/textures/...       <- NOT submitted
src/main.cpp
src/core/      Game (owns everything, main loop, hooks), Input (key edge detection), Paths
src/graphics/  Shader, Texture (TextureCache), Mesh, Model, ModelLibrary, Primitives
src/world/     GameObject, Scene (+SceneBounds, LightPlaceholder), SceneFactory, AssetPaths.h
src/player/    Player (+PlayerInput)
src/camera/    Camera (TEMPORARY first-person camera; Part B replaces/extends)
```

## 4. Conventions (follow them exactly)

| Topic | Convention |
|---|---|
| Units | meters, seconds, **degrees** in all public APIs (convert with `glm::radians` internally) |
| World axes | +Y up. Floor at y = 0. Scenes are rooms centered roughly on the origin. |
| Yaw | `yaw = -90°` looks toward −Z, `yaw = 0°` looks toward +X. Right arrow increases yaw (turn right). |
| Pitch | clamped to [−89°, +89°]; +pitch looks up |
| Front vector | `(cos yaw · cos pitch, sin pitch, sin yaw · cos pitch)` |
| Model matrix | `T · Ry(yaw) · Rx(pitch) · Rz(roll) · S`, from `GameObject::rotation` = (x pitch, y yaw, z roll) in degrees |
| Time | **everything that moves is multiplied by `Game::get()->deltaTime()`** (seconds, capped at 0.1) |
| Ownership | `ModelLibrary` owns `Model`s, `TextureCache` owns textures, `Scene` owns `GameObject`s (`unique_ptr`). Never `delete` a `Model*`. |
| GL lifetime | create GL objects only after `Game::init()` has made the context; free them before the window is destroyed (see `Game::shutdown`). |
| Textures | stb_image flips images on load; **do not** add `aiProcess_FlipUVs`. Sampler uniform is `uDiffuse` on texture unit 0. |
| Missing assets | never crash: models fall back to a 1×1×1 checker cube, textures to a magenta/black checker, with a console `WARNING`. |
| Asset paths | always relative to `assets/` and listed in `src/world/AssetPaths.h`; resolve with `Paths::asset("models/...")`. Shaders: `Paths::shader("x.frag")`. |
| Keyboard | read keys via `game.input()`: `isDown(key)` (held) / `wasPressed(key)` (once per press) / `wasReleased(key)`. Don't install GLFW key callbacks (ImGui needs them). |

## 5. Main loop (Game::run) and where hooks are

```
each frame:
  deltaTime = now - lastFrame (capped 0.1 s)
  glfwPollEvents()
  processInput()   -> Esc, 1/2 scene switch, F1/F2/F5/B debug, fills PlayerInput from W/A/S/D/arrows
                      // Camera member: hook here      // Interaction member: hook here
  update()         -> player.update(input, dt, scene.bounds)   (move + clamp)
                      scene.update(dt)                          (GameObject::update on every object)
                      // Interaction member: hook here
                      // Camera member: hook here   (currently: m_camera.followFirstPerson(m_player))
                      // Lighting/Horror member: hook here
  render()         -> clear (scene.clearColor), shader.use, uView/uProjection/uViewPos,
                      // Lighting/Horror member: hook here (placeholder uLightDir/uAmbient)
                      scene.draw(shader); player.draw(shader)
                      // Lighting/Horror member: hook here (post-processing)
                      // Camera member: hook here (ImGui, drawn last)
  swapBuffers; window title; optional FPS cap
switchScene(i)     -> // Camera / Interaction / Lighting hooks (reset modes per scene)
Game::init()       -> // Camera member: hook here (ImGui init)   // Lighting/Horror member: hook here
```

Search `src/core/Game.cpp` for `hook here` to find every spot.

## 6. Public API reference (exact signatures)

### Game (`core/Game.h`) — global access: `Game& game = *Game::get();`
```cpp
GLFWwindow* window() const;        float deltaTime() const;      double time() const;
const Input& input() const;        Player& player();             Camera& camera();
Shader& shader();                  ModelLibrary& models();
Scene& activeScene();              int activeSceneIndex() const; int sceneCount() const;
Scene& sceneAt(int index);         void switchScene(int index);  // 0 Ward, 1 OR; same index = ignored
bool isHorrorActive() const;       void setHorrorActive(bool);   // shared flag, Part A never sets it
int framebufferWidth() const;      int framebufferHeight() const;
```

### Player (`player/Player.h`)
```cpp
static constexpr float MOVE_SPEED=3, TURN_SPEED=90, PITCH_SPEED=60, PITCH_LIMIT=89,
                       EYE_HEIGHT=1.6f, BODY_RADIUS=0.3f, BODY_HEIGHT=1.7f;
void setModel(Model*, float modelYawOffsetDeg = 0);   // nurse auto-scaled to 1.7 m
void placeAt(const glm::vec3& feet, float yawDeg);    // resets pitch
void update(const PlayerInput&, float dt, const SceneBounds&);
void draw(const Shader&) const;                       // draws body if body().visible
const glm::vec3& getPosition() const;   // feet, y = 0
glm::vec3 getEyePosition() const;       // feet + 1.6
glm::vec3 getFront() const;             // with pitch
glm::vec3 getFlatFront() const;         // XZ only
glm::vec3 getRight() const;             // XZ only
glm::vec3 getUp() const;
float getYaw() const;  float getPitch() const;
bool isMovingThisFrame() const;         // footstep sound
bool hitBoundaryThisFrame() const;      // pushing a wall this frame
bool justHitBoundary() const;           // first frame only -> boundary sound
GameObject& body();                     // nurse; visible=false by default (first person)
```
`struct PlayerInput { float moveForward, moveRight, turn, look; }` (−1..+1).
Movement uses the **player's** yaw, never the camera, so the player moves normally in every camera view.
The body is rotated so a +Z-facing model faces the yaw direction (`rotation.y = 90 − yaw + offset`).

### GameObject (`world/GameObject.h`)
```cpp
std::string name; Model* model; glm::vec3 position, rotation /*deg*/, scale, tintColor; bool visible;
// placeholders for teammates:
bool interactive=false; float interactRange=2; float interactAngleDeg=30;
glm::vec3 focusCamPos, focusCamTarget;
glm::mat4 getModelMatrix() const;
GameObject& scaleToHeight(float meters);  GameObject& placeOnFloor(float floorY = 0);
void saveInitialState(); void resetToInitial();          // position, rotation, scale, tint
const glm::vec3& initialPosition()/initialRotation()/initialScale()/initialTint() const;
virtual void update(float dt);                           // override for animations
virtual void draw(const Shader&) const;                  // sets uModel + uTint, draws model
```

### Scene (`world/Scene.h`)
```cpp
std::string name;
std::vector<std::unique_ptr<GameObject>> objects;  // the imported props (8 per scene)
GameObject ground;                                  // floor
std::vector<std::unique_ptr<GameObject>> walls;     // 4 walls + ceiling (procedural)
SceneBounds bounds;  // minX,maxX,minZ,maxZ; width(), depth(), center(); clamp(p, margin, bool&)
glm::vec3 playerStart; float playerStartYaw; glm::vec3 clearColor;
std::vector<LightPlaceholder> lights;  // 3 per scene: Directional, Point, Spot (data only)
GameObject& addObject(name, Model*, pos, rotDeg = {}, scale = {1,1,1});
GameObject& addObject(std::unique_ptr<GameObject>);   // subclasses
void finishSetup();   GameObject* find(const std::string&);
void update(float dt); void draw(const Shader&) const; void resetAllObjects();
```
`struct LightPlaceholder { Type type /*Point,Spot,Directional*/; vec3 position, direction, color; float intensity, innerCutoffDeg, outerCutoffDeg; bool enabled; }`

Room sizes: Ward bounds x[−7,7] z[−9,9], start (0,0,7.5) yaw −90. OR bounds x[−6,6] z[−8,8], start (0,0,6.5) yaw −90. Walls 3.2 m high.

### Camera (`camera/Camera.h`) — temporary, Part B owns it
```cpp
Camera(float fovDeg=45, float near=0.05f, float far=200);
void setViewportSize(int w, int h);          // called on resize; ignores 0
void followFirstPerson(const Player&);
void lookAt(const glm::vec3& eye, const glm::vec3& target);
const glm::mat4& getView() const; glm::mat4 getProjection() const;
const glm::vec3& getPosition() const; glm::vec3 getFront() const;
float getFov() const; void setFov(float); float getAspect() const;
```
Game depends only on `setViewportSize`, `followFirstPerson`, `getView`, `getProjection`, `getPosition` — keep those working.

### Others
* `Shader(vertPath, fragPath)`: `use()`, `isValid()`, `id()`, `setBool/setInt/setFloat/setVec3/setVec4/setMat4(name, value)`. Unknown uniforms are silently ignored.
* `ModelLibrary::get(relPath, textureOverrideRelPath = "")` → `Model*` (cached), `add(name, unique_ptr<Model>)`.
* `Model`: `draw`, `loadedFromFile()`, `boundsMin()`, `boundsMax()`, `size()`, `meshCount()`.
* `TextureCache::load(fullPath)`, `checker()`, `isChecker(id)`, `clear()`.
* `Primitives::makePlane(w, d, tile, tex)`, `makeBox(size, tile, tex, baseAtZero)` → `Mesh`.

### Current shader interface (`shaders/basic.vert/.frag`)
Attributes: location 0 `aPos`, 1 `aNormal`, 2 `aTexCoords`.
Uniforms: `uModel`, `uView`, `uProjection`, `uDiffuse` (unit 0), `uTint`, `uViewPos`, placeholder `uLightDir`, `uAmbient`.
Varyings: `vFragPos` (world), `vNormal` (world), `vTexCoords`. Back faces flip the normal; alpha < 0.1 is discarded.

## 7. Keys already used — do NOT reuse

| Key | Used by Part A |
|---|---|
| W A S D | move |
| Arrow keys | turn / look |
| 1, 2 (and keypad 1, 2) | switch scene |
| B | debug: show/hide nurse body |
| F1, F2, F5 | debug: help, FPS cap, speed test |
| Esc | quit |

Suggested free keys: **E** interact (PDF), **C** first/third person, **T / F / G / V** top / front / side / perspective-toggle view buttons, **H** horror toggle, **L**, **[ ]** light intensity.

## 8. What each remaining part must deliver (from the course PDF)

### Part B — Camera
1. **First-person** (camera = player's eyes) and **third-person** (behind / over the shoulder, upper body of the nurse visible). Toggle with a key. In third person set `game.player().body().visible = true`; in first person `false`.
2. **Four on-screen buttons** (ImGui is fine), each also triggerable by keyboard: **Top** (directly above), **Front**, **Side**, **Perspective** (toggles between two perspective views). Each view must **frame the whole scene** — use `scene.bounds` (`center()`, `width()`, `depth()`) to compute camera distance.
3. The player must **still move normally in every view** (already true: movement uses player yaw, not the camera) and the user must be able to **return to normal navigation**.
4. Provide an API for Part C, e.g. `camera.startFocus(eye, target)` / `camera.endFocus()` that smoothly moves to an object's `focusCamPos` / `focusCamTarget` and back.
5. Horror: **camera shake** when `game.isHorrorActive()` (time-based).
6. Replace `m_camera.followFirstPerson(m_player);` in `Game::update()`. Keep the projection correct on resize.

### Part C — Interactions
1. **4 interactive imported objects** (choose among the existing props, e.g. heart monitor, curtain, surgical lamp, trolley). Set `interactive = true`, own `interactRange`, `interactAngleDeg`, `focusCamPos`, `focusCamTarget` in `SceneFactory.cpp`.
2. Trigger only when **E** is pressed (`wasPressed`) **and** the player is within that object's distance **and** viewing angle (angle between `player.getFlatFront()` and the direction to the object ≤ `interactAngleDeg`). Outside range → nothing happens.
3. The object must **visibly respond**, using **multiple animation types** (translation, rotation, scaling, color change via `tintColor`). Implement as `GameObject` subclasses overriding `update(dt)`, or an interaction system in the hook; all time-based.
4. On trigger, the camera moves to the object's predefined position/angle so the object **fills most of the view** (call Part B's focus API).
5. Afterwards, camera returns to normal navigation and the object **returns to its initial state** (`resetToInitial()`).
6. Freeze or ignore `PlayerInput` during an interaction if needed (fill `m_playerInput` with zeros in the hook).

### Part D — Lighting & Horror
1. Replace `shaders/basic.frag` (and vert if needed) with a real lighting shader: **≥ 3 lights, each a different type: directional, point, spot**, calculated in the shader, clearly visible on the textured models. Keep `uDiffuse`, `uTint`, the varyings and attribute locations.
2. Use `scene.lights` (already contains one of each type per scene) — upload them in the `render()` hook; remove the placeholder `uLightDir` / `uAmbient`.
3. Light color/intensity must **change via keys or automatically** (flicker, pulse).
4. **Horror toggle key** (e.g. H): `game.setHorrorActive(!game.isHorrorActive())`. Must work in any scene at any time and show all three: **camera movement** (Part B's shake), **light effects** (dim, flicker, move creepily), **object animations** (objects move slowly by themselves — loop over `scene.objects` or subclass `update`).
5. Bonus (optional): **5 different sound effects**. Ready-made triggers: `player.isMovingThisFrame()` (footsteps), `player.justHitBoundary()` (boundary), the `switchScene` hook (scene change), horror toggle, interactions, camera view changes.

## 9. Submission rules that affect everyone

* Zip name: `[Team name]-[Name of one team member].zip`. Assets are NOT submitted.
* Include **all .h/.cpp files, `CMakeLists.txt`, `vcpkg.json`, `CMakePresets.json` and the `shaders/` folder** (the shaders are source code; the program needs them).
* Must compile on a clean machine — re-test a clean build before submitting.
* Video 2–5 min with voice-over (university, course, project name, students' names, content, thank you).

## 10. Verified behaviour of Part A (automated self-test, MinGW build)

* Distance walked in 1 s at 30 / 60 / 144 FPS: 3.0000 m each.
* Walking into each of the 4 walls stops exactly 0.3 m from the boundary; `hitBoundaryThisFrame()` = true.
* Pitch clamps at ±89°; Right arrow turns right (yaw −90 → 0 in 1 s).
* 1000 consecutive scene switches: no crash, player at the scene's start.
* Both scenes render (checker fallback when assets are missing).

## 11. Rules for the AI writing the next part

* Do not change Part A's public API or conventions; add to it. If something must change, keep the old function working.
* Keep every new feature **time-based** and **frame-rate independent**.
* No legacy OpenGL (`glBegin`, `glMatrixMode`, `glLight*`, fixed-function). Core profile only.
* Keep code beginner-readable: short comment at the top of every file, clear names, no clever tricks.
* Register every new .cpp in `CMakeLists.txt` and make sure the project **compiles with zero errors**.
