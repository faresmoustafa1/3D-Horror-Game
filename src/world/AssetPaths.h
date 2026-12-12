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
inline constexpr const char* NURSE           = "models/player/nurse.glb";
inline constexpr const char* NURSE_TEX       = "";

// ---- Scene 1: Patient Ward ------------------------------------------------------
inline constexpr const char* WARD_BED            = "models/ward/hospital_bed.glb";
inline constexpr const char* WARD_BED_TEX        = "";
inline constexpr const char* WARD_WHEELCHAIR     = "models/ward/wheelchair.glb";
inline constexpr const char* WARD_WHEELCHAIR_TEX = "";
inline constexpr const char* WARD_IV_STAND       = "models/ward/iv_stand.glb";
inline constexpr const char* WARD_IV_STAND_TEX   = "";
inline constexpr const char* WARD_CURTAIN        = "models/ward/curtain.glb";
inline constexpr const char* WARD_CURTAIN_TEX    = "";
inline constexpr const char* WARD_CABINET        = "models/ward/cabinet.glb";
inline constexpr const char* WARD_CABINET_TEX    = "";
inline constexpr const char* WARD_BEDSIDE_TABLE  = "models/ward/bedside_table.glb";
inline constexpr const char* WARD_BEDSIDE_TABLE_TEX = "";
inline constexpr const char* WARD_HEART_MONITOR  = "models/ward/heart_monitor.glb";
inline constexpr const char* WARD_HEART_MONITOR_TEX = "";
inline constexpr const char* WARD_VISITOR_CHAIR  = "models/ward/visitor_chair.glb";
inline constexpr const char* WARD_VISITOR_CHAIR_TEX = "";
// The 8 props above are the Ward's 8 imported models (PDF minimum: 8 per scene).
// The tiled floor can ALSO be an imported model (optional extra). If this file
// is missing, a flat plane with WARD_FLOOR_TEXTURE tiled across it is used.
inline constexpr const char* WARD_FLOOR_MODEL    = "models/ward/tiled_floor/tiled_floor.obj";

inline constexpr const char* WARD_FLOOR_TEXTURE   = "textures/ward/floor_tiles.jpg";
inline constexpr const char* WARD_WALL_TEXTURE    = "textures/ward/wall_paint.jpg";
inline constexpr const char* WARD_CEILING_TEXTURE = "textures/ward/ceiling.jpg";

// ---- Scene 2: Operating Room ----------------------------------------------------
inline constexpr const char* OR_TABLE         = "models/or/operating_table.glb";
inline constexpr const char* OR_TABLE_TEX     = "";
inline constexpr const char* OR_LAMP          = "models/or/surgical_lamp.glb";
inline constexpr const char* OR_LAMP_TEX      = "";
inline constexpr const char* OR_INSTRUMENT_TROLLEY     = "models/or/instrument_trolley.glb";
inline constexpr const char* OR_INSTRUMENT_TROLLEY_TEX = "";
inline constexpr const char* OR_ANAESTHESIA   = "models/or/anaesthesia_machine.glb";
inline constexpr const char* OR_ANAESTHESIA_TEX = "";
inline constexpr const char* OR_KICK_BUCKET          = "models/or/kick_bucket.glb";
inline constexpr const char* OR_KICK_BUCKET_TEX      = "";
inline constexpr const char* OR_STOOL     = "models/or/stool.glb";
inline constexpr const char* OR_STOOL_TEX = "";
inline constexpr const char* OR_SUPPLY_PENDANT    = "models/or/supply_pendant.glb";
inline constexpr const char* OR_SUPPLY_PENDANT_TEX = "";
inline constexpr const char* OR_TROLLEY       = "models/or/equipment_cart.glb";
inline constexpr const char* OR_TROLLEY_TEX   = "";
// Optional imported floor for the OR (plane + texture is used if missing).
inline constexpr const char* OR_FLOOR_MODEL   = "models/or/floor/or_floor.obj";

inline constexpr const char* OR_FLOOR_TEXTURE   = "textures/or/floor_tiles.jpg";
inline constexpr const char* OR_WALL_TEXTURE    = "textures/or/wall_tiles.jpg";
inline constexpr const char* OR_CEILING_TEXTURE = "textures/or/ceiling.jpg";

} // namespace AssetPaths
