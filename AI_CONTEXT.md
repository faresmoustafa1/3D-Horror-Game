# AI CONTEXT — "Abandoned Hospital" (DMET 502 Project 2)

> **For every teammate, and for the AI assistant helping them. Read the WHOLE file before writing code.**
>
> | Part | Owner | Status | Section |
> |---|---|---|---|
> | A — Core & Player | Member A | ✅ done | [PART A](#part-a--core--player-written-by-member-a) |
> | B — Camera | Member B | ✅ done | [PART B](#part-b--camera-written-by-member-b) |
> | C — Scenes & Interactions | Member C | ⏳ next | see "How to start" in PART B |
> | D — Lighting, Horror & Video | Member D | ⏳ next | see "How to start" in PART B |
>
> * Each part is written by the member who built it. **Later parts are newer: if PART A and
>   PART B disagree, PART B wins** (see B10 "What changed since PART A").
> * **New to the project? Jump to [B11 "How to start (Part C / Part D)"](#b11-how-to-start-part-c--part-d).**
> * When you finish your part, add your own section at the END of this file in the same style
>   (`# PART C — ...` with what you built, your API, your keys, what you changed).

---

<!-- ======================================================================= -->
<!-- PART A — Core & Player. Written by Member A. Describes the original      -->
<!-- core code (window, loop, input, models, scenes, player). Kept unchanged; -->
<!-- where PART B changed something, PART B (below) is the newer truth.       -->
<!-- ======================================================================= -->

# PART A — Core & Player (written by Member A)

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

<!-- ======================================================================= -->
<!-- END OF PART A                                                            -->
<!-- ======================================================================= -->

---

<!-- ======================================================================= -->
<!-- PART B — Camera. Written by Member B. Everything the camera does, its    -->
<!-- exact API for Parts C and D, what changed compared to PART A, and a      -->
<!-- step-by-step "how to start" guide for the next members.                  -->
<!-- ======================================================================= -->

# PART B — Camera (written by Member B)

> **For the AI assistant helping Member C or D:** the camera is finished. Do **not** rewrite
> `src/camera/`. Use the API in B6 and the recipes in B7 / B8. All rules from PART A
> (sections 4, 7, 11) still apply.

## B1. What Part B delivers (PDF checklist)

| PDF requirement | How | Key / button |
|---|---|---|
| First-person camera (player's eyes) | `CameraMode::FirstPerson`, nurse body hidden | **V** toggles |
| Third-person (behind / over the shoulder, upper body visible) | `CameraMode::ThirdPerson`, 2.2 m behind, 0.45 m right, never leaves the room | **V** toggles |
| 4 separate on-screen buttons + keys | ImGui panel top-left: **Top (T)**, **Front (F)**, **Side (G)**, **Perspective (V)**; active one is red | click or key |
| Each view frames the whole scene | distance computed from `scene.bounds`, ceiling height, FOV and window aspect, every frame (works after resize) | T / F / G |
| Player can move in every view + return to normal navigation | movement always uses the player's yaw; **V** / Perspective returns from Top/Front/Side to the last first/third-person mode | V |
| Camera moves to an object on interaction and back | focus API (B6), smooth 0.8 s glide in and out, from ANY mode | used by Part C |
| Horror: camera movement | shake while `game.isHorrorActive()`: jolt + slow sway + tremble, fades in/out | used by Part D |
| Time-based | follow smoothing, focus glide and shake all use `dt` | — |

## B2. Where the code is

| File | What it is |
|---|---|
| `src/camera/Camera.h/.cpp` | the camera: modes, framing, focus, shake, wall hiding. **Read the comment at the top of `Camera.h`** — it is the short manual. |
| `src/camera/CameraUI.h/.cpp` | NEW. ImGui panel with the 4 buttons + status lines ("Focus: …", "Camera shake: …"). |
| `src/core/Game.h` | added `CameraUI m_cameraUI;` (+ include). |
| `src/core/Game.cpp` | the "Camera member" hooks are now filled (see B4). |
| `CMakeLists.txt` | added `src/camera/CameraUI.cpp` to `HORROR_SOURCES`. |

Git: Part B was developed on the branch **`part-b-camera`**. It must be merged into `main`
(or you branch off `part-b-camera`) before you start Part C / D.

## B3. Keys — full list now in use (do NOT reuse)

| Key | Used by | Action |
|---|---|---|
| W A S D, arrows, 1, 2, B, F1, F2, F5, Esc | Part A | see PART A section 7 |
| **V** | Part B | Perspective: first ↔ third person; from Top/Front/Side → back to walking |
| **T** / **F** / **G** | Part B | Top / Front / Side view |
| **J** | Part B (DEBUG) | focus camera on the nearest object / back. **Remove when Part C's E works.** |
| **K** | Part B (DEBUG) | horror flag on/off to test the shake. **Remove when Part D's H works.** |

Still free (suggested): **E** interact (Part C), **H** horror toggle (Part D), **L**, **[ ]** light
intensity (Part D), **C**, **N**, **M**, **R**, **Y**, **U**, **I**, **O**, **P**.

## B4. What runs each frame (Game.cpp, camera parts)

```
processInput():
    ... Part A keys, PlayerInput from WASD/arrows ...
    T/F/G -> m_camera.setMode(Top/Front/Side),  V -> m_camera.perspectiveButton()
    J (debug) -> focus nearest object,  K (debug) -> toggle horror flag
    if (m_camera.isFocusing()) m_playerInput = PlayerInput{};   // player frozen during a focus
    // Interaction member: hook here   (E key goes here)
update():
    player.update -> scene.update(dt)
    // Interaction member: hook here   <- runs BEFORE the camera, so startFocus() acts this frame
    m_camera.setHorrorMode(m_horrorActive);
    m_camera.update(m_player, scene, dt);
    // Lighting/Horror member: hook here
render():
    ... scene + player ...
    m_cameraUI.draw(m_camera);          // ImGui, drawn LAST
switchScene():  m_camera.snapNextFrame(); m_camera.cancelFocus();
init():         m_cameraUI.init(m_window);      shutdown(): m_cameraUI.shutdown();
```

Inside `Camera::update(player, scene, dt)`, in this order:
1. normal camera of the current mode (first person / third person / Top / Front / Side),
2. focus glide on top of it (if a focus is active),
3. shake on top of that,
4. **nurse body visibility** (hidden in first person, mid-focus, or when a wall pushes the third-person camera into her head; shown otherwise),
5. **wall visibility**: any wall / the ceiling that the camera is OUTSIDE of is hidden (so Top/Front/Side and focus glides are never blocked).

## B5. Camera behaviour you should know

* **Mode is kept on scene switch.** Third person snaps behind the nurse at the new spawn; a running focus is cancelled.
* **Third person never leaves the room.** A wall behind the nurse shortens the distance (the shoulder offset stays); if the camera gets closer than 0.6 m to her head, she is hidden.
* **Top view**: north (−Z) is the top of the screen. **Front**: from the south (+Z) looking north, 25° down. **Side**: from the east (+X) looking west, 25° down.
* **The camera owns `body().visible` and every wall's `visible`, every frame.** Don't set those yourself — they will be overwritten. (Part A's B debug key still works in first person only.)
* Tuning constants are at the top of `Camera.h` (`TP_*`, `OV_*`, `FOCUS_*`, `SHAKE_*`, `HORROR_*`).

## B6. Camera API reference (exact signatures, `camera/Camera.h`)

```cpp
Camera& cam = Game::get()->camera();

// ---- modes
enum class CameraMode { FirstPerson, ThirdPerson, Top, Front, Side };
void setMode(CameraMode);              CameraMode getMode() const;   const char* getModeName() const;
bool isOverview() const;               // Top / Front / Side
void toggleFirstThirdPerson();         void perspectiveButton();      // what V does
void snapNextFrame();                  // after teleporting the player (no third-person glide)

// ---- focus (Part C)
void startFocus(const glm::vec3& eye, const glm::vec3& target);
void startFocus(const GameObject& obj);   // uses obj.focusCamPos / obj.focusCamTarget
void endFocus();                          // glide back to the current mode
void cancelFocus();                       // stop at once, no glide
bool isFocusing() const;                  // true from startFocus() until fully back
bool hasArrived() const;                  // the camera reached the focus pose
bool isReturning() const;                 // gliding back
void autoFocusPose(const GameObject& obj, const glm::vec3& viewerPos,
                   const SceneBounds& bounds, glm::vec3& outEye, glm::vec3& outTarget) const;
                                          // suggests a pose where obj fills most of the view

// ---- shake (Part D)
void setHorrorMode(bool on);              // Game calls it every frame with isHorrorActive()
bool isHorrorMode() const;
void shake(float strength, float seconds);// one-off jolt (1 = strong, 2 = violent)
float getShakeStrength() const;           // current total shake, 0 = still

// ---- kept from Part A (Game relies on these)
void setViewportSize(int w, int h);  const glm::mat4& getView() const;  glm::mat4 getProjection() const;
const glm::vec3& getPosition() const;  glm::vec3 getFront() const;  void followFirstPerson(const Player&);
void lookAt(const glm::vec3& eye, const glm::vec3& target);   // + overload with an up vector
```

## B7. Recipe for Part C (interactions)

1. In `SceneFactory.cpp`, for each of the 4 interactive objects per scene: `interactive = true`,
   `interactRange`, `interactAngleDeg`, and **`focusCamPos` / `focusCamTarget`** (world positions,
   eye INSIDE the room, looking at the object so it fills most of the view). To get good starting
   numbers, call `autoFocusPose(obj, somePointInFrontOfIt, scene.bounds, eye, target)` and print them.
2. In the **processInput** interaction hook: `if (input.wasPressed(GLFW_KEY_E))` → find the nearest
   interactive object that is within its `interactRange` AND within `interactAngleDeg` of
   `player.getFlatFront()`. If none → do nothing (PDF: out of range must not trigger).
   If found → `camera.startFocus(*obj);` and remember `obj` as "the active interaction".
3. In the **update** interaction hook, for the active interaction:
   * wait until `camera.hasArrived()`, then run the object's animation (time-based, `dt`),
   * when the animation is finished → `camera.endFocus();`
   * when `!camera.isFocusing()` (camera fully back) → `obj->resetToInitial();` and clear "active".
4. **Do NOT freeze the player yourself** — the camera already ignores movement keys while focusing.
5. In the `switchScene` interaction hook: reset the active object and clear it (the camera already cancels its focus).
6. Delete the **J** debug block in `Game::processInput` (search `debug J`) and its line in `printHelp()`.

## B8. Recipe for Part D (lighting & horror)

1. Horror key (e.g. **H**) in `processInput`: `setHorrorActive(!isHorrorActive());` — that is ALL the camera
   needs: it shakes automatically while the flag is on (jolt on start, sway + tremble, fades out when off).
2. Extra jump-scare shake anytime: `Game::get()->camera().shake(1.5f, 0.6f);`
3. `camera.getShakeStrength()` can drive a sound volume or a screen effect.
4. Lights: the camera does not touch lights. `uViewPos` is still set from `camera.getPosition()`
   (it includes the shake — that is fine for specular).
5. **Don't hide walls/ceiling or the nurse yourself** (camera overwrites `visible` every frame). If you need a
   wall to disappear for an effect, talk to Member B first.
6. Sound bonus "camera views": the camera mode change is detected in `processInput`
   (`if (m_camera.getMode() != cameraBefore)` prints `[Camera] ...`) — play your sound there.
7. Delete the **K** debug block in `Game::processInput` (search `debug K`) and its line in `printHelp()`.

## B9. Known issues / still to do

* **No 3D models in `assets/` yet** → everything (including the nurse) is a checker cube. The nurse cube is
  1.7 m WIDE, so in third person it covers much of the screen. Once `models/player/nurse/nurse.fbx` exists,
  check the third-person framing and tune `TP_DISTANCE` / `TP_SHOULDER` / `TP_HEIGHT` in `Camera.h` if needed.
* **CMake 4.x** rejects the downloaded GLAD (`cmake_minimum_required` < 3.5). Configure with
  `-DCMAKE_POLICY_VERSION_MINIMUM=3.5` (see B11) or add `set(CMAKE_POLICY_VERSION_MINIMUM 3.5)` to
  `CMakeLists.txt` before the `FetchContent` calls. If the TA has CMake 4 and this is missing, the build fails.
* Tested with MinGW g++ 15 + Ninja (FetchContent). **Not yet tested with Visual Studio 2022 / vcpkg** — do a
  clean build there before submitting (PART A section 9).
* Remove the **J** and **K** debug keys before the final build.

## B10. What changed since PART A (PART B wins)

* PART A section 3 / 6: the camera is **no longer temporary**. `Game::update()` calls
  `m_camera.update(m_player, scene, dt)` instead of `followFirstPerson()` (which still exists).
* PART A section 5: the Camera hooks in `init`, `processInput`, `update`, `render`, `switchScene` and
  `shutdown` are filled (see B4). `startSpeedTest()` (F5) also calls `m_camera.snapNextFrame()`.
* PART A section 7: keys **V, T, F, G, J, K** are now taken (B3). The suggested "C = first/third person"
  was merged into **V** (the PDF's Perspective button toggles the two perspective views).
* PART A section 8 "Part C" item 6: the player is **already frozen during a camera focus** — no need to do it again.
* PART A section 8 "Part B": all items done (B1).
* `body().visible` and the walls' `visible` are controlled by the camera every frame (B5).
* The window title also shows the camera mode.

## B11. How to start (Part C / Part D)

Step by step, for a teammate starting now (Windows, PowerShell):

1. **Get the code** (Part B must be merged into `main`, or use the `part-b-camera` branch):
   ```powershell
   git clone https://github.com/faresmoustafa1/3D-Horror-Game.git
   cd 3D-Horror-Game
   git checkout -b part-c-interactions      # or part-d-lighting; never work directly on main
   ```
2. **Build** (needs CMake ≥ 3.20, Ninja, a C++17 compiler e.g. MinGW g++, git, Python 3).
   The first configure downloads and builds the libraries (Assimp takes a few minutes, once):
   ```powershell
   cmake --preset ninja-fetch -DCMAKE_POLICY_VERSION_MINIMUM=3.5
   cmake --build --preset ninja-release
   ```
   (Visual Studio + vcpkg: see README.md. After the first time, only the second command is needed.)
3. **Run** and check that everything already works:
   ```powershell
   .\build\ninja\AbandonedHospital.exe
   ```
   Click inside the game window first (otherwise the PowerShell window gets your keys). Try WASD,
   arrows, 1/2, V, T/F/G, the 4 buttons, J (focus) and K (shake). Press F1 for the key list.
4. **Put your models in `assets/`** (not submitted) and their paths in `src/world/AssetPaths.h`
   (PART A "Adding an object" in HANDOFF.md).
5. **Find your hooks:** search `src/core/Game.cpp` for `Interaction member: hook here` (Part C) or
   `Lighting/Horror member: hook here` (Part D). Follow the recipe in B7 (C) or B8 (D).
6. **Rules:** register every new `.cpp` in `HORROR_SOURCES` in `CMakeLists.txt`; don't reuse keys from B3;
   multiply every movement by `dt`; no legacy OpenGL; comment at the top of every file.
7. **Test** in both scenes and in every camera view (first, third, Top, Front, Side) — the PDF requires
   that everything works in every view.
8. **Before you push:** the build has zero errors and no new warnings; remove debug keys you replaced;
   then add your **`# PART C — ...` / `# PART D — ...`** section at the end of this file.

<!-- ======================================================================= -->
<!-- END OF PART B                                                            -->
<!-- ======================================================================= -->
