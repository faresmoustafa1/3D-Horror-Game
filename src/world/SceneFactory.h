// =============================================================================
// SceneFactory.h - Builds the two scenes (Ward and Operating Room): room shell,
// boundaries, player start, prop placements and placeholder lights.
//
// To move/rotate/resize a prop, edit its line in the tables in SceneFactory.cpp.
// To change which FILE a prop uses, edit world/AssetPaths.h.
// =============================================================================
#pragma once

#include "world/Scene.h"

#include <memory>
#include <vector>

class ModelLibrary;

namespace SceneFactory {

// Index 0 = Ward, index 1 = Operating Room (keys 1 and 2).
std::vector<std::unique_ptr<Scene>> buildAll(ModelLibrary& library);

std::unique_ptr<Scene> buildWard(ModelLibrary& library);
std::unique_ptr<Scene> buildOperatingRoom(ModelLibrary& library);

} // namespace SceneFactory
