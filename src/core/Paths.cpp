// =============================================================================
// Paths.cpp - Chooses the project root folder and builds full file paths.
// =============================================================================
#include "core/Paths.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace fs = std::filesystem;

namespace {
std::string g_root = ".";

// A folder is a valid root if it contains a "shaders" sub-folder.
bool looksLikeRoot(const std::string& dir)
{
    std::error_code ec;
    return !dir.empty() && fs::is_directory(fs::path(dir) / "shaders", ec);
}
} // namespace

namespace Paths {

void init(int argc, char** argv)
{
    std::string chosen;

    // 1. Command line: --root <dir>
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--root") {
            chosen = argv[i + 1];
            break;
        }
    }

    // 2. Environment variable
    if (chosen.empty()) {
        if (const char* env = std::getenv("HOSPITAL_ROOT")) {
            chosen = env;
        }
    }

    // 3. Folder baked in by CMake (only used if it really exists)
#ifdef HOSPITAL_DEFAULT_ROOT
    if (chosen.empty() && looksLikeRoot(HOSPITAL_DEFAULT_ROOT)) {
        chosen = HOSPITAL_DEFAULT_ROOT;
    }
#endif

    // 4. Current working directory
    if (chosen.empty()) {
        chosen = ".";
    }

    g_root = chosen;
    if (!looksLikeRoot(g_root)) {
        std::cerr << "[Paths] WARNING: '" << g_root
                  << "' has no 'shaders' folder. Use --root <dir> or set HOSPITAL_ROOT.\n";
    }
    std::cout << "[Paths] Project root: " << fs::absolute(g_root).string() << "\n";
}

const std::string& root()
{
    return g_root;
}

std::string asset(const std::string& relativePath)
{
    return (fs::path(g_root) / "assets" / relativePath).generic_string();
}

std::string shader(const std::string& fileName)
{
    return (fs::path(g_root) / "shaders" / fileName).generic_string();
}

bool fileExists(const std::string& fullPath)
{
    std::error_code ec;
    return fs::is_regular_file(fs::path(fullPath), ec);
}

} // namespace Paths
