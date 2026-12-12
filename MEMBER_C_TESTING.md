# Member C evaluation

The local checkout is on `member-c` at the same starting revision as GitHub `main` (`2547e85`). The supplied source ZIP matched the checkout file for file before edits. Run these checks before authorizing any commit.

## Build and launch on this Windows machine

Run these commands from PowerShell in the repository root.

```powershell
git branch --show-current
$toolRoot = "$env:USERPROFILE\devtools"
$cmake = "$toolRoot\cmake\cmake-3.31.6-windows-x86_64\bin\cmake.exe"
$env:Path = "$toolRoot\mingw\mingw64\bin;$env:Path"
$env:CCACHE_DISABLE = "1"
$env:PYTHONUTF8 = "1"
& $cmake --build --preset ninja-release
.\build\ninja\AbandonedHospital.exe --root .
```

For a fresh checkout with CMake, Ninja, MinGW and Python on PATH, first run `cmake --preset ninja-fetch`. The first configure fetches the project dependencies. The `horror` branch includes the prepared assets and shaders. Each GLB here contains its own color images, and the room shell JPGs belong under `assets/textures/ward/` and `assets/textures/or/`.

## Asset inventory

| Directory | Prepared files | Source |
|---|---|---|
| `assets/models/ward/` | `hospital_bed.glb`, `wheelchair.glb`, `iv_stand.glb`, `curtain.glb`, `cabinet.glb`, `bedside_table.glb`, `heart_monitor.glb`, `visitor_chair.glb` | Supplied hospital ZIP |
| `assets/models/or/` | `operating_table.glb`, `surgical_lamp.glb`, `instrument_trolley.glb`, `anaesthesia_machine.glb`, `kick_bucket.glb`, `stool.glb`, `supply_pendant.glb`, `equipment_cart.glb` | [tevy Operating Theatre v2, CC0](https://tevy.dev/models/operating-theatre) |
| `assets/models/player/` | `nurse.glb` | [Mint Low Poly Nurse, CC0](https://mint.gg/free-3d-models/low-poly-nurse) |
| `assets/textures/ward/`, `assets/textures/or/` | `floor_tiles.jpg`, shared filename `ceiling.jpg` per room, `wall_paint.jpg` in Ward, `wall_tiles.jpg` in Operating Room | Local weathered surfaces |

The Ward curtain contains the rail and one curtain side from the combined curtain-and-monitor model. The cabinet comes from the office collection. The smaller standalone monitor uses a new rubber texture for its untextured wheel material. The untextured hospital bed uses enamel and cloth color maps. The larger monitor, office furniture outside the selected cabinet, and the heavier cabinet and shock-therapy models were left out. The Ward visitor prop is a four-seat waiting bench.

The operating-room source required meshopt and KTX2 decoders during preparation. Each delivered prop now uses ordinary glTF vertex data and an embedded, weathered JPEG so the game can load it with its existing Assimp and stb_image pipeline. The two downloaded model sources are CC0. The prepared Ward models come from the supplied archive. The original source files are stored separately.

## Playtest in order

1. **Imports and layout.** Launch from the repo root. Use `1` for the Ward and `2` for the Operating Room. Use `T`, `F`, `G`, and `V` to check top, front, side, and navigation views. Count eight separate props per room and check that every prop has a texture. Toggle to third person with `V` to see the nurse. Use WASD to walk and the arrow keys to turn and pitch.
2. **Interaction gating.** Start with the Ward wheelchair in the waiting area. Press `E` from spawn, then step close and look away before pressing again. Both attempts should leave the camera and prop alone. Face it from close range. The window title shows `E: wheelchair` when it is eligible. The closest eligible object wins if two are in range.
3. **All eight actions.** Approach the objects below in either order. On `E`, check that the camera glides to its preset, the prop animates while in view, and the prop and camera return. Hold `E` across an animation to check that it fires once per press. For the suspended lamp aim upward. For the kick bucket aim down.

   | Scene | Prop | Expected response | Range | Half-angle |
   |---|---|---|---:|---:|
   | Ward | Wheelchair | Rolls toward the aisle and back | 2.65 m | 29° |
   | Ward | Teddy IV stand | Twists and rocks | 2.55 m | 24° |
   | Ward | Heart monitor | Pulses red | 2.40 m | 25° |
   | Ward | Waiting bench | Grows and shrinks | 2.60 m | 30° |
   | Operating Room | Instrument trolley | Slides and returns | 2.60 m | 29° |
   | Operating Room | Ceiling surgical lamp | Swings from above | 2.85 m | 29° |
   | Operating Room | Anaesthesia machine | Pulses red | 2.50 m | 25° |
   | Operating Room | Kick bucket | Swells and shrinks | 2.25 m | 21° |

4. **Scene switch during an action.** Trigger an action, switch rooms with `1` or `2` before it ends, then return. The prop should be undisturbed and available again.
5. **Horror.** Press `H` while looking toward the props with movement. In the Ward the wheelchair creeps. In the Operating Room the trolley drifts and the lamp sways. The camera shakes, the ceiling light flickers red, and the nurse's flashlight flickers and wavers. Switch rooms while horror is on, then press `H` again and verify the props return to rest and the camera shake fades.

## Lighting checks

1. In each room, turn right toward the four-pane window. Look down and inward for the cool patch of moonlight and the frame pattern on the floor. Use `L` to lower the flashlight if it is washing out the window light.
2. Aim at a textured prop, then turn or look up and down. The flashlight follows the nurse's aim. Press `L` to compare the high and low levels, and move closer to inspect the specular highlights.
3. Press `H` while looking toward the ceiling fixture and an animated prop. The fixture glows red and flickers, the flashlight wavers, and the props and camera move. Press `H` again to restore normal lighting.

## Where to adjust the implementation

| File | What to edit |
|---|---|
| `src/world/AssetPaths.h` | Asset filenames relative to `assets/`. |
| `src/world/SceneFactory.cpp` | Prop positions, yaw, physical heights, interaction ranges and angles, focus offsets, animation amounts, and three light placements per room. |
| `src/world/Interactions.h`, `src/world/Interactions.cpp`, `src/world/GameObject.h` | Selection, animation timing, exact reset values, and the per-prop interaction settings. |
| `src/core/Game.h`, `src/core/Game.cpp`, `CMakeLists.txt` | Controller integration, input, cancellation on room switch, and build target. |
| `shaders/basic.frag` | Diffuse shading from the directional, point, and spot lights. |
