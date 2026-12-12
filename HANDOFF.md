# HANDOFF — Part A (Core & Player) → Camera, Interaction, Lighting/Horror

> Using an AI? Give it **AI_CONTEXT.md** — it has the full API, rules and the PDF
> requirements for each part (PART A = core & player, PART B = camera, more parts added at the end).
>
> **Part B (camera) is done.** Its API, the keys it uses and a step-by-step "how to start" guide
> for Parts C and D are in **AI_CONTEXT.md → PART B** (sections B7 / B8 / B11). Where this file
> and PART B disagree (e.g. "Camera member" below), PART B is newer.

Keys already used by Part A (don't reuse): W A S D, arrows, 1, 2, B, F1, F2, F5, Esc.
Keys used by Part B (camera): V, T, F, G. Parts C/D: E (interact), H (horror), L (flashlight),
[ / ] and N (ceiling lamp brightness / color). The J / K debug keys were removed.

Everything is owned by one `Game` object. From any `.cpp` file:

```cpp
#include "core/Game.h"
Game& game = *Game::get();
```

Search `Game.cpp` for **`hook here`** — every place your code plugs in is marked:
`// Camera member: hook here`, `// Interaction member: hook here`,
`// Lighting/Horror member: hook here`.

## Frame order (Game::run)

`deltaTime` → `glfwPollEvents` → `processInput()` → `update()` → `render()` → swap.
Inside `update()`: player moves + boundary clamp → `scene.update(dt)` → **interaction hook**
→ **camera hook** → **lighting/horror hook**. Always multiply motion by `game.deltaTime()`.

## Adding an object

1. Put the file under `assets/models/...` and add its path to `src/world/AssetPaths.h`.
2. Add one line to the prop table in `src/world/SceneFactory.cpp`:

```cpp
// name         model                texture override   position (y = floor)   yaw   height (m)
{ "crash_cart", AssetPaths::OR_CART, "",                { 2.0f, 0.0f, 3.0f },  45.0f, 1.0f },
```

Or by hand (anywhere you have a `Scene&` and the `ModelLibrary`):

```cpp
Model* m = game.models().get("models/or/cart/cart.obj");          // loaded once, cached
GameObject& cart = scene.addObject("crash_cart", m, {2, 0, 3}, {0, 45, 0});
cart.scaleToHeight(1.0f).placeOnFloor(0.0f);
cart.saveInitialState();   // only needed if added AFTER SceneFactory finished
```

Animated object: derive from `GameObject`, override `update(float dt)`, add it with
`scene.addObject(std::make_unique<MyDoor>(...))`.

`GameObject` fields: `position`, `rotation` (Euler **degrees**: x pitch, y yaw, z roll),
`scale`, `tintColor` (multiplied in the shader), `visible`,
`getModelMatrix()` = T · Ry · Rx · Rz · S, `resetToInitial()`, `initialPosition()` etc.

## Reading the player

```cpp
Player& p = game.player();
p.getPosition();      // feet, y = 0
p.getEyePosition();   // feet + 1.6 m
p.getFront();         // look direction incl. pitch (unit)
p.getFlatFront();     // walking direction on XZ (unit)
p.getRight();         // XZ (unit)
p.getYaw();  p.getPitch();          // degrees; yaw -90 = facing -Z
p.hitBoundaryThisFrame();           // true while pushing a wall
p.justHitBoundary();                // true only on the first frame (play a sound)
p.isMovingThisFrame();              // footstep sound
p.body();                           // the nurse GameObject (visible = false by default)
```

Tuning constants are at the top of `Player.h` (`MOVE_SPEED`, `TURN_SPEED`, `PITCH_SPEED`,
`EYE_HEIGHT`, `BODY_RADIUS`). The nurse model is auto-scaled to 1.7 m; if it faces the wrong
way, change the yaw offset in `player.setModel(model, offsetDeg)` in `Game::init`.

## Camera member

* `src/camera/Camera.*` is temporary. Keep `setViewportSize()`, `getView()`,
  `getProjection()`, `getPosition()`; everything else can change.
* `Camera::lookAt(eye, target)` already exists for third-person / inspect views.
* Replace `m_camera.followFirstPerson(m_player);` in `Game::update()`.
* Show the nurse in third person: `game.player().body().visible = true;`
  (the body already rotates to face the yaw).
* Inspect view targets: `obj->focusCamPos`, `obj->focusCamTarget`.
* ImGui is already linked (`imgui::imgui` / `imgui_lib`). Init in `Game::init` hook,
  draw at the end of `Game::render`. `Input` polls keys, so it does not fight ImGui callbacks.

## Interaction member

* Placeholders on every `GameObject`: `interactive`, `interactRange`, `interactAngleDeg`,
  `focusCamPos`, `focusCamTarget`, `tintColor`. Set them in `SceneFactory.cpp`
  (look for `// Interaction member: mark objects as interactive here`).
* Key edge detection: `game.input().wasPressed(GLFW_KEY_E)` (once per press),
  `isDown()` (held).
* Find an object: `game.activeScene().find("hospital_bed")`. Loop: `scene.objects`.
* Reset after the interaction: `obj->resetToInitial()` or `scene.resetAllObjects()`.

## Lighting / Horror member

* Replace `shaders/basic.frag` (keep `vFragPos`, `vNormal`, `vTexCoords`, `uDiffuse`, `uTint`).
  `uViewPos` is already set every frame.
* Each scene has `std::vector<LightPlaceholder> lights` (`world/Scene.h`) — extend or replace
  the struct, fill it in `SceneFactory.cpp`, upload it in the `render()` hook (remove the
  placeholder `uLightDir`/`uAmbient`).
* Each scene already has 3 placeholder lights: directional, point, spot (PDF minimum).
* Horror toggle: bind a key and call `game.setHorrorActive(!game.isHorrorActive())`;
  camera shake and object animations read `game.isHorrorActive()`.
* Per-scene background: `scene.clearColor`.
* Boundary sound bonus: `if (game.player().justHitBoundary()) { /* play sound */ }` in the
  `update()` hook.
* Scene-switch hook in `Game::switchScene` for changing ambience.

## Rules to keep

* Asset paths are relative to `assets/` — only `.h/.cpp` are submitted.
* Never `delete` a `Model*`; `ModelLibrary` owns models, `TextureCache` owns textures.
* Create GL objects only after `Game::init` (the context must exist).
* No legacy OpenGL (`glBegin`, `glMatrixMode`, ...) — we are in a 3.3 **core** context.
