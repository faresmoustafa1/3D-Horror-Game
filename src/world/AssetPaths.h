// =============================================================================
// AssetPaths.h - EVERY asset file the game uses, in ONE place.
//
// All paths are RELATIVE to the "assets/" folder. Swap the placeholder names
// below for your real downloaded files (.obj / .fbx / .gltf / .glb).
// If a file is missing the game still runs: it shows a magenta/black checker
// cube (for a model) or checker texture (for an image) and prints a warning.
//
// Texture override (the *_TEX constants, optional):
//   ""            -> use the texture the model file points to (normal case)
//   "textures/.." -> force this image on the whole model (use when a model
//                    has no .mtl file or its texture paths are broken)
//
// RULE: no model may repeat between or within scenes. Every path is unique.
// =============================================================================
#pragma once

namespace AssetPaths {

// ---- Player -----------------------------------------------------------------
inline constexpr const char* NURSE           = "models/player/nurse/nurse.fbx";
inline constexpr const char* NURSE_TEX       = "";

// ---- Scene 1: Patient Ward ------------------------------------------------------
inline constexpr const char* WARD_BED            = "models/ward/hospital_bed/hospital_bed.obj";
inline constexpr const char* WARD_BED_TEX        = "";
inline constexpr const char* WARD_WHEELCHAIR     = "models/ward/wheelchair/wheelchair.obj";
inline constexpr const char* WARD_WHEELCHAIR_TEX = "";
inline constexpr const char* WARD_IV_STAND       = "models/ward/iv_stand/iv_stand.obj";
inline constexpr const char* WARD_IV_STAND_TEX   = "";
inline constexpr const char* WARD_CURTAIN        = "models/ward/curtain/curtain.obj";
inline constexpr const char* WARD_CURTAIN_TEX    = "";
inline constexpr const char* WARD_CABINET        = "models/ward/cabinet/cabinet.obj";
inline constexpr const char* WARD_CABINET_TEX    = "";
inline constexpr const char* WARD_BEDSIDE_TABLE  = "models/ward/bedside_table/bedside_table.obj";
inline constexpr const char* WARD_BEDSIDE_TABLE_TEX = "";
inline constexpr const char* WARD_HEART_MONITOR  = "models/ward/heart_monitor/heart_monitor.obj";
inline constexpr const char* WARD_HEART_MONITOR_TEX = "";
inline constexpr const char* WARD_VISITOR_CHAIR  = "models/ward/visitor_chair/visitor_chair.obj";
inline constexpr const char* WARD_VISITOR_CHAIR_TEX = "";
// The 8 props above are the Ward's 8 imported models (PDF minimum: 8 per scene).
// The tiled floor can ALSO be an imported model (optional extra). If this file
// is missing, a flat plane with WARD_FLOOR_TEXTURE tiled across it is used.
inline constexpr const char* WARD_FLOOR_MODEL    = "models/ward/tiled_floor/tiled_floor.obj";

inline constexpr const char* WARD_FLOOR_TEXTURE   = "textures/ward/floor_tiles.jpg";
inline constexpr const char* WARD_WALL_TEXTURE    = "textures/ward/wall_paint.jpg";
inline constexpr const char* WARD_CEILING_TEXTURE = "textures/ward/ceiling.jpg";

// ---- Scene 2: Operating Room ----------------------------------------------------
inline constexpr const char* OR_TABLE         = "models/or/operating_table/operating_table.obj";
inline constexpr const char* OR_TABLE_TEX     = "";
inline constexpr const char* OR_LAMP          = "models/or/surgical_lamp/surgical_lamp.obj";
inline constexpr const char* OR_LAMP_TEX      = "";
inline constexpr const char* OR_TOOL_TRAY     = "models/or/tool_tray/tool_tray.obj";
inline constexpr const char* OR_TOOL_TRAY_TEX = "";
inline constexpr const char* OR_OXYGEN_TANK   = "models/or/oxygen_tank/oxygen_tank.obj";
inline constexpr const char* OR_OXYGEN_TANK_TEX = "";
inline constexpr const char* OR_SINK          = "models/or/sink/sink.obj";
inline constexpr const char* OR_SINK_TEX      = "";
inline constexpr const char* OR_STRETCHER     = "models/or/stretcher/stretcher.obj";
inline constexpr const char* OR_STRETCHER_TEX = "";
inline constexpr const char* OR_XRAY_BOARD    = "models/or/xray_board/xray_board.obj";
inline constexpr const char* OR_XRAY_BOARD_TEX = "";
inline constexpr const char* OR_TROLLEY       = "models/or/trolley/trolley.obj";
inline constexpr const char* OR_TROLLEY_TEX   = "";
// Optional imported floor for the OR (plane + texture is used if missing).
inline constexpr const char* OR_FLOOR_MODEL   = "models/or/floor/or_floor.obj";

inline constexpr const char* OR_FLOOR_TEXTURE   = "textures/or/floor_tiles.jpg";
inline constexpr const char* OR_WALL_TEXTURE    = "textures/or/wall_tiles.jpg";
inline constexpr const char* OR_CEILING_TEXTURE = "textures/or/ceiling.jpg";

} // namespace AssetPaths
