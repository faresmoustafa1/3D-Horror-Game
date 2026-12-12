# Abandoned Hospital — DMET 502 Project 2 (Part A: Core & Player)

C++17 · OpenGL 3.3 **core** · GLFW · GLAD · GLM · Assimp · stb_image · Dear ImGui (linked for later)

## Folder layout

```
3D-Horror-Game/
├── CMakeLists.txt          build script (vcpkg OR automatic download)
├── CMakePresets.json       ready-made configs: "vs2022-vcpkg" and "ninja-fetch"
├── vcpkg.json              library list for vcpkg manifest mode
├── README.md               this file
├── HANDOFF.md              guide for teammates (camera / interaction / lighting)
├── AI_CONTEXT.md           full API + rules per part (PART A core, PART B camera, ...) - give it to an AI
├── shaders/                basic.vert, basic.frag (test shaders)
├── assets/                 game-ready models and room textures
│   ├── models/             player/, ward/, or/ (.glb files)
│   └── textures/           ward/, or/  (floor, wall, ceiling images)
└── src/
    ├── main.cpp
    ├── core/      Game (main loop, owns everything), Input (edge detection), Paths
    ├── graphics/  Shader, Texture (cache + checker), Mesh, Model, ModelLibrary, Primitives
    ├── world/     GameObject, Scene, SceneFactory, AssetPaths (all file names)
    ├── player/    Player (movement, yaw/pitch, boundaries)
    ├── camera/    Camera (first/third person, Top/Front/Side views, focus, shake), CameraUI (buttons)
    └── audio/     SoundEffects (generated effects + horror music, miniaudio)
```

## Clone the playable branch

```cmd
git clone --branch horror https://github.com/faresmoustafa1/3D-Horror-Game.git
cd 3D-Horror-Game
```

The branch includes the prepared assets and shaders. Follow a build option below
to compile the executable. See [the asset inventory and credits](MEMBER_C_TESTING.md#asset-inventory)
for the original sources. The 3D models were downloaded from Sketchfab.

## Asset paths

* Every file name used by the game is in **`src/world/AssetPaths.h`**, relative to `assets/`.
* The project root (folder with `assets/` and `shaders/`) is found in this order:
  `--root <dir>` → env var `HOSPITAL_ROOT` → the CMake source folder → current folder.
* A missing model shows a magenta/black **checker cube**, a missing texture shows the
  **checker texture**; both print a `WARNING` in the console. The game never crashes on assets.
* Expected default files (change them in `AssetPaths.h`):

| Scene | Object | Default path (under `assets/`) |
|---|---|---|
| Player | Nurse | `models/player/nurse.glb` |
| Ward | Bed, wheelchair, IV stand, curtain, cabinet, bedside table, heart monitor, visitor chair | `models/ward/<name>.glb` |
| Ward | Tiled floor (optional model) | `models/ward/tiled_floor/tiled_floor.obj` |
| Ward | Floor / wall / ceiling images | `textures/ward/floor_tiles.jpg`, `wall_paint.jpg`, `ceiling.jpg` |
| OR | Operating table, surgical lamp, instrument trolley, anaesthesia machine, kick bucket, stool, supply pendant, equipment cart | `models/or/<name>.glb` |
| OR | Floor / wall / ceiling images | `textures/or/floor_tiles.jpg`, `wall_tiles.jpg`, `ceiling.jpg` |

Textures referenced by a model are searched: relative to the model → next to the model →
`<model folder>/textures/` → `assets/textures/`.

## Build — Windows, Visual Studio 2022 + vcpkg (recommended)

One-time vcpkg install (PowerShell):

```powershell
git clone https://github.com/microsoft/vcpkg C:\vcpkg
C:\vcpkg\bootstrap-vcpkg.bat
setx VCPKG_ROOT C:\vcpkg
```

Close and reopen Visual Studio / the terminal so `VCPKG_ROOT` is visible. Then either:

**A. Inside Visual Studio:** *File → Open → Folder…* → pick `3D-Horror-Game`. VS reads
`CMakePresets.json`; choose the **"Visual Studio 2022 + vcpkg (x64)"** preset in the toolbar.
The first configure installs the libraries from `vcpkg.json` (takes several minutes once).
Select `AbandonedHospital.exe` as the startup item and press **F5**.

**B. From a "Developer PowerShell for VS 2022":**

```powershell
cmake --preset vs2022-vcpkg
cmake --build --preset vs2022-release
.\build\vs2022\Release\AbandonedHospital.exe
```

## Build — plain CMake without vcpkg (MinGW, VS Code, Linux, macOS)

Needs git, Python 3 (GLAD generates its loader with it), CMake ≥ 3.20, Ninja, and a C++17 compiler. The Ninja build was verified on Windows with CMake 4.2.3.
The libraries are downloaded and compiled automatically the first time (Assimp takes a few minutes). Both build options fetch miniaudio for playback.

```powershell
cmake --preset ninja-fetch
cmake --build --preset ninja-release
.\build\ninja\AbandonedHospital.exe
```

Equivalent without presets:

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DHORROR_FETCH_DEPS=ON
cmake --build build
```

## Running

```powershell
.\build\ninja\AbandonedHospital.exe --root "C:\path\to\3D-Horror-Game" --fps 30
```

| Key | Action |
|---|---|
| W / S | walk forward / backward |
| A / D | strafe left / right |
| ← / → | turn (yaw) |
| ↑ / ↓ | look up / down (pitch, clamped ±89°) |
| E | inspect the object you are close to and facing (crosshair turns green) |
| 1 / 2 | switch to Ward / Operating Room (any time) |
| V | Perspective: first person ↔ third person (or back to walking from a view) |
| T / F / G | Top / Front / Side view of the whole room (also the on-screen buttons) |
| H | horror on / off (camera shake, red flickering lights, moving props, sound + music) |
| L | flashlight high / low |
| [ / ] | ceiling lamp dimmer / brighter |
| N | ceiling lamp color: warm / cold white / sickly green / dim blue |
| B | show / hide nurse body (debug) |
| F1 | print controls |
| F2 | frame cap: VSync → 30 → 60 → 144 → unlimited |
| F5 | speed test: walks forward ~1 s and prints the distance |
| Esc | quit |

Goal: finish the night shift by inspecting all 8 interactive objects (4 per room); the
on-screen panel shows the progress. The window title shows scene, the object you can use
(`E: ...`), camera mode, FPS, position, yaw/pitch and `BOUNDARY` while you push against a
wall or furniture.

## Bonus audio

| Sound | How to test |
|---|---|
| Footsteps | Walk with WASD and then stop. The left and right steps match the walk cycle. |
| Object interactions | Press `E` when eligible, then listen as the animation begins. The wheelchair squeaks, the instrument trolley rattles, and the monitor beeps. |
| Boundary thud | Walk into a wall and keep holding the key. The thud plays once per impact. |
| Flashlight click | Press `L` to switch between high and low intensity. |
| Horror sting | Press `H` to turn horror on. An electrical crackle and bass sting accompany the first camera jolt. |
| Horror music | While horror is on, `assets/audio/horror_music.mp3` loops (fades in / out with `H`). |

The game generates the short effects locally on startup; the horror music is streamed from
the MP3 file. It uses the system's default output device. Note: miniaudio is downloaded
from GitHub on the first configure (also in the vcpkg build), so that needs internet once.

## Submission

Zip `[Team name]-[Name of one team member].zip` with all `.h/.cpp`, `CMakeLists.txt`,
`CMakePresets.json`, `vcpkg.json` **and the `shaders/` folder** (the game needs the shaders).
Do not include `assets/` or `build/`.
