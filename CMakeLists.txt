# =============================================================================
# CMakeLists.txt - Build script for "Abandoned Hospital" (DMET 502, Project 2)
#
# Two ways to get the libraries (GLFW, GLAD, GLM, Assimp, stb, Dear ImGui):
#   A) vcpkg (recommended on Visual Studio 2022): pass the vcpkg toolchain file,
#      vcpkg.json lists the packages and they are installed automatically.
#   B) FetchContent (no vcpkg, e.g. MinGW / VS Code): CMake downloads and builds
#      the libraries itself the first time you configure. Needs git + Python
#      (Python is used by GLAD to generate the OpenGL 3.3 core loader).
#
# Option B is chosen automatically when the vcpkg toolchain is NOT used.
# You can force it with -DHORROR_FETCH_DEPS=ON / OFF.
# =============================================================================
cmake_minimum_required(VERSION 3.20)

project(AbandonedHospital LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---------------------------------------------------------------------------
# Decide where the libraries come from
# ---------------------------------------------------------------------------
if(DEFINED CMAKE_TOOLCHAIN_FILE AND CMAKE_TOOLCHAIN_FILE MATCHES "vcpkg")
    set(_horror_fetch_default OFF)
else()
    set(_horror_fetch_default ON)
endif()
option(HORROR_FETCH_DEPS "Download dependencies with FetchContent instead of vcpkg" ${_horror_fetch_default})

if(HORROR_FETCH_DEPS)
    message(STATUS "[Hospital] Dependencies: FetchContent (downloaded on first configure)")
    include(FetchContent)
    set(FETCHCONTENT_QUIET OFF)

    # --- GLFW -------------------------------------------------------------
    set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG        3.4
        GIT_SHALLOW    TRUE)

    # --- GLM (header-only math) -------------------------------------------
    set(GLM_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glm
        GIT_REPOSITORY https://github.com/g-truc/glm.git
        GIT_TAG        1.0.1
        GIT_SHALLOW    TRUE)

    # --- GLAD (OpenGL 3.3 core loader, generated with Python) -------------
    set(GLAD_PROFILE "core"   CACHE STRING "" FORCE)
    set(GLAD_API     "gl=3.3" CACHE STRING "" FORCE)
    set(GLAD_GENERATOR "c"    CACHE STRING "" FORCE)
    FetchContent_Declare(glad
        GIT_REPOSITORY https://github.com/Dav1dde/glad.git
        GIT_TAG        v0.1.36
        GIT_SHALLOW    TRUE)

    # --- Assimp (only the importers we need, to keep the build fast) ------
    set(ASSIMP_BUILD_TESTS                     OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS              OFF CACHE BOOL "" FORCE)
    set(ASSIMP_INSTALL                         OFF CACHE BOOL "" FORCE)
    set(ASSIMP_WARNINGS_AS_ERRORS              OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ZLIB                      ON  CACHE BOOL "" FORCE)
    set(ASSIMP_NO_EXPORT                       ON  CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT  OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_OBJ_IMPORTER              ON  CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_FBX_IMPORTER              ON  CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_GLTF_IMPORTER             ON  CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS                      OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(assimp
        GIT_REPOSITORY https://github.com/assimp/assimp.git
        GIT_TAG        v5.4.3
        GIT_SHALLOW    TRUE)

    # --- stb (header-only, we only use stb_image.h) -----------------------
    FetchContent_Declare(stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG        master
        GIT_SHALLOW    TRUE)

    # --- Dear ImGui (for the camera member; compiled but unused by Part A) -
    FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG        v1.91.5
        GIT_SHALLOW    TRUE)

    # GLAD and some bundled dependencies declare CMake policy versions older
    # than CMake 4 accepts. Set a policy floor while adding those projects.
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 4.0 AND NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
        set(_horror_restore_policy_minimum ON)
    endif()
    FetchContent_MakeAvailable(glfw glm glad assimp stb imgui)
    if(_horror_restore_policy_minimum)
        unset(CMAKE_POLICY_VERSION_MINIMUM)
        unset(_horror_restore_policy_minimum)
    endif()

    # stb has no CMake file: expose its folder as an include directory.
    add_library(stb_headers INTERFACE)
    target_include_directories(stb_headers INTERFACE ${stb_SOURCE_DIR})

    # ImGui has no CMake file: build the core + GLFW/OpenGL3 backends.
    add_library(imgui_lib STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/imgui_demo.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
    target_include_directories(imgui_lib PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends)
    target_link_libraries(imgui_lib PUBLIC glfw)

    set(HORROR_LIBS glfw glm::glm glad assimp::assimp stb_headers imgui_lib)
else()
    message(STATUS "[Hospital] Dependencies: vcpkg / find_package")
    find_package(glfw3  CONFIG REQUIRED)
    find_package(glm    CONFIG REQUIRED)
    find_package(glad   CONFIG REQUIRED)
    find_package(assimp CONFIG REQUIRED)
    find_package(imgui  CONFIG REQUIRED)
    find_path(STB_INCLUDE_DIRS "stb_image.h" REQUIRED)

    add_library(stb_headers INTERFACE)
    target_include_directories(stb_headers INTERFACE ${STB_INCLUDE_DIRS})

    set(HORROR_LIBS glfw glm::glm glad::glad assimp::assimp stb_headers imgui::imgui)
endif()

# miniaudio is used as a single header in SoundEffects.cpp.
include(FetchContent)
FetchContent_Declare(miniaudio
    GIT_REPOSITORY https://github.com/mackron/miniaudio.git
    GIT_TAG        0.11.23
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  unused-cmake-entrypoint)
FetchContent_MakeAvailable(miniaudio)
find_package(Threads REQUIRED)

# ---------------------------------------------------------------------------
# Our executable
# ---------------------------------------------------------------------------
set(HORROR_SOURCES
    src/main.cpp

    src/audio/SoundEffects.cpp

    src/core/Game.cpp
    src/core/Input.cpp
    src/core/Paths.cpp

    src/graphics/Shader.cpp
    src/graphics/Texture.cpp
    src/graphics/Mesh.cpp
    src/graphics/Model.cpp
    src/graphics/ModelLibrary.cpp
    src/graphics/Primitives.cpp
    src/graphics/stb_image_impl.cpp

    src/world/GameObject.cpp
    src/world/Interactions.cpp
    src/world/Scene.cpp
    src/world/SceneFactory.cpp

    src/player/Player.cpp

    src/camera/Camera.cpp
    src/camera/CameraUI.cpp
)

add_executable(AbandonedHospital ${HORROR_SOURCES})

target_include_directories(AbandonedHospital PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_include_directories(AbandonedHospital SYSTEM PRIVATE ${miniaudio_SOURCE_DIR})
target_link_libraries(AbandonedHospital PRIVATE ${HORROR_LIBS} Threads::Threads ${CMAKE_DL_LIBS})
if(UNIX AND NOT APPLE)
    target_link_libraries(AbandonedHospital PRIVATE m)
endif()

# The project root (the folder holding assets/ and shaders/) is baked in as a
# DEFAULT only. It can be overridden at run time with --root <dir> or the
# HOSPITAL_ROOT environment variable (see src/core/Paths.h).
target_compile_definitions(AbandonedHospital PRIVATE
    HOSPITAL_DEFAULT_ROOT="${CMAKE_SOURCE_DIR}"
    GLFW_INCLUDE_NONE)

if(MSVC)
    target_compile_options(AbandonedHospital PRIVATE /W4 /permissive- /utf-8)
    # Start the program from the project root when debugging in Visual Studio.
    set_property(TARGET AbandonedHospital PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT AbandonedHospital)
else()
    target_compile_options(AbandonedHospital PRIVATE -Wall -Wextra)
endif()

# With MinGW, link the C/C++ runtime statically so the .exe runs outside the
# MinGW shell without missing-DLL errors.
if(MINGW)
    target_link_options(AbandonedHospital PRIVATE -static-libgcc -static-libstdc++)
endif()
