// =============================================================================
// Paths.h - Turns RELATIVE asset/shader paths into full paths on disk.
//
// Assets are not submitted with the code, so every path in the code is
// relative (e.g. "models/ward/bed.obj"). The project root folder (the one that
// contains assets/ and shaders/) is chosen at startup, in this order:
//   1. command line:          AbandonedHospital.exe --root "D:/MyHospital"
//   2. environment variable:  HOSPITAL_ROOT=D:/MyHospital
//   3. the CMake source folder (baked in at build time as a default)
//   4. the current working directory "."
// =============================================================================
#pragma once

#include <string>

namespace Paths {

// Call once at startup (main.cpp does this).
void init(int argc, char** argv);

// Root folder that contains "assets/" and "shaders/".
const std::string& root();

// "models/ward/bed.obj"  ->  "<root>/assets/models/ward/bed.obj"
std::string asset(const std::string& relativePath);

// "basic.vert"  ->  "<root>/shaders/basic.vert"
std::string shader(const std::string& fileName);

// True if a file exists at this (full) path.
bool fileExists(const std::string& fullPath);

} // namespace Paths
