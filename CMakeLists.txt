# LRBRecomp - static recompilation of LRB (Xbox 360), built on the ReXGlue SDK, drawn by the SDK's Xenos
# emulation; or by NativeXRenderer (native_x_renderer/, a submodule).
#
# The SDK is the thirdparty/rexglue-sdk git submodule: ElGuslml/rexglue-sdk, branch recomp, the official
# nightly of 2026-10-02 (v0.10.0 and 24 later commits) with the changes these projects and NativeXRenderer
# need, one commit each (RECOMP.md there).
# SDK boilerplate lives in generated/rexglue.cmake.

cmake_minimum_required(VERSION 3.25)
project(lrb LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Same CPU baseline as the official SDK builds (its win-amd64 preset): x86-64-v2, i.e. SSE4.2 and
# POPCNT on top of the SSSE3/SSE4.1 the SDK code requires. Not -march=native, so the binaries run on
# any x86-64-v2 CPU.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    add_compile_options(-march=x86-64-v2)
endif()

# Build the SDK from the submodule. RECOMP.md marks the recomp branch: a checkout of the official SDK lacks
# its changes and would not build this project.
set(REXSDK_DIR "${CMAKE_CURRENT_SOURCE_DIR}/thirdparty/rexglue-sdk" CACHE PATH
    "Path to the rexglue-sdk source tree" FORCE)
if(NOT EXISTS "${REXSDK_DIR}/RECOMP.md")
    message(FATAL_ERROR
        "The ReXGlue SDK submodule (${REXSDK_DIR}) is missing or not on the recomp branch of "
        "ElGuslml/rexglue-sdk. Run: git submodule sync && git submodule update --init --recursive --force")
endif()

# Both graphics backends: D3D12 and Vulkan.
if(WIN32)
    set(REXGLUE_USE_D3D12 ON CACHE BOOL "Enable the D3D12 graphics backend")
endif()
set(REXGLUE_USE_VULKAN ON CACHE BOOL "Enable the Vulkan graphics backend")

include(generated/rexglue.cmake)

# The first build of a fresh tree runs the codegen, which writes generated/default/sources.cmake;
# CMake has to configure again to pick up the generated sources (otherwise the link fails with
# PPCImageConfig). A marker file holds the sources.cmake this configure saw and is a configure
# dependency; it is refreshed with copy_if_different after the codegen, so it only changes (and
# triggers a new configure) when the list of generated sources changes. Ninja brings configure
# dependencies up to date before building anything else, so the first build runs the codegen,
# configures again and goes on within the same command. (The codegen stamp itself cannot be the
# dependency: the codegen touches it on every run.)
set(LRB_CODEGEN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/generated/default")
set(LRB_SOURCES_MARKER "${LRB_CODEGEN_DIR}/sources.cmake.configured")
if(EXISTS "${LRB_CODEGEN_DIR}/sources.cmake")
    file(COPY_FILE "${LRB_CODEGEN_DIR}/sources.cmake" "${LRB_SOURCES_MARKER}" ONLY_IF_DIFFERENT)
elseif(NOT EXISTS "${LRB_SOURCES_MARKER}")
    file(WRITE "${LRB_SOURCES_MARKER}" "")
endif()
add_custom_command(
    OUTPUT "${LRB_SOURCES_MARKER}"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${LRB_CODEGEN_DIR}/sources.cmake" "${LRB_SOURCES_MARKER}"
    DEPENDS "${LRB_CODEGEN_DIR}/codegen.build.stamp"
    COMMENT "Checking the list of generated sources"
    VERBATIM)
add_custom_target(lrb_sources_marker DEPENDS "${LRB_SOURCES_MARKER}")
# Without the game's executable there is nothing to generate: the SDK's own targets can still be built.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/default.xex")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${LRB_SOURCES_MARKER}")
else()
    message(WARNING "assets/default.xex is missing (assets/README.md): only the SDK can be built. Configure again after adding it.")
endif()

# Sources. The patches of Rock Band 2 (reference/rb2/src/) come here one by one, with this game's addresses.
set(LRB_SOURCES
    src/ark.cpp
    src/audio_barrier.cpp
    src/controller_layout.cpp
    src/fps_counter.cpp
    src/gpu_wait.cpp
    src/main.cpp
    src/native_x_renderer_lrb.cpp
    src/options.cpp
    src/screen_effects.cpp
    src/screen_fx.cpp
    src/song_key.cpp
    src/startup.cpp
    src/test_input.cpp
)

if(WIN32)
    add_executable(lrb WIN32 ${LRB_SOURCES})
else()
    add_executable(lrb ${LRB_SOURCES})
endif()

rexglue_setup_target(lrb GPU_PLUGINS xenos)
add_dependencies(lrb lrb_sources_marker)

# NativeXRenderer: the native renderer (src/native_x_renderer_lrb.cpp: hooks and profile), and NVIDIA's runtime beside the
# executable.
# This project's changes to it (patches/), applied to the submodule's files the first time.
find_package(Git QUIET)
file(GLOB NXR_PATCHES "${CMAKE_CURRENT_SOURCE_DIR}/patches/native_x_renderer-*.patch")
foreach(patch ${NXR_PATCHES})
    execute_process(COMMAND "${GIT_EXECUTABLE}" apply --reverse --check "${patch}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/native_x_renderer" RESULT_VARIABLE missing OUTPUT_QUIET ERROR_QUIET)
    if(missing)
        execute_process(COMMAND "${GIT_EXECUTABLE}" apply "${patch}"
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/native_x_renderer" RESULT_VARIABLE failed)
        if(failed)
            message(FATAL_ERROR "${patch} does not apply to native_x_renderer")
        endif()
        message(STATUS "Applied ${patch}")
    endif()
endforeach()
add_subdirectory(native_x_renderer)
target_link_libraries(lrb PRIVATE native_x_renderer)
native_x_renderer_copy_runtime(lrb)

# The target and the app keep the short name "lrb" (lrb.toml, logs\lrb_NNN.log); only the
# executable gets a descriptive name.
set_target_properties(lrb PROPERTIES OUTPUT_NAME "LRBRecomp")

# With the SDK built from source, rexruntime does not pass the Dear ImGui include directory on to the
# host target (the installed SDK ships imgui.h in include/); rex_app.cpp and lrb_app.h need it. The
# symbols still come from rexruntime.dll.
target_include_directories(lrb PRIVATE "${REXSDK_DIR}/thirdparty/imgui")

# Game files: assets/ next to LRBRecomp.exe (release layout) or, if absent, the repository's assets/.
target_compile_definitions(lrb PRIVATE
    LRB_DEFAULT_GAME_ROOT="${CMAKE_CURRENT_SOURCE_DIR}/assets")

# Brick Band Launcher: the options, the first run from the player's ISO, the achievements and the profiles, in a
# separate executable; "Play" starts the game, and the launcher comes back when it closes. It writes lrb_options.toml
# next to LRBRecomp.exe. Its code is recomp_launcher/ (from RecompLauncher); this game's names, files and options
# are launcher/game.h and launcher/game.cpp, its colors launcher/palette.h, its art launcher/art/.
if(WIN32)
    include("${CMAKE_CURRENT_SOURCE_DIR}/recomp_launcher/RecompLauncher.cmake")
    recomp_launcher_add(lrb_launcher
        OUTPUT_NAME "Brick Band Launcher"
        GAME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/launcher"
        RC "${CMAKE_CURRENT_SOURCE_DIR}/res/launcher.rc"
        SDK_DIR "${REXSDK_DIR}"
        INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/src" "${CMAKE_CURRENT_SOURCE_DIR}/res"
        DEFAULT_GAME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/assets")
    # The game reads which of the launchers' profiles it runs with (src/startup.cpp, ConfigureProfile).
    recomp_launcher_add_profiles(lrb SDK_DIR "${REXSDK_DIR}")
endif()

# Windows resources: file properties (res/version.h) and the icon, res/icon.ico, when it exists. The
# executable's first icon is also the one SDL and the launcher use for their windows.
if(WIN32)
    target_sources(lrb PRIVATE res/game.rc)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.ico")
        target_compile_definitions(lrb PRIVATE RECOMP_HAS_ICON)
        target_compile_definitions(lrb_launcher PRIVATE RECOMP_HAS_ICON)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/res/icon.ico")
    endif()
endif()
