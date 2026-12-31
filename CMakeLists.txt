# LRBRecomp - static recompilation of LRB (Xbox 360), built on the ReXGlue SDK, drawn by the SDK's Xenos
# emulation; or by NativeXRenderer (native_x_renderer/).
#
# The SDK is the thirdparty/rexglue-sdk git submodule: ArtixXery/rexglue-sdk, branch brickband, a fork of ElGuslml/rexglue-sdk, the official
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
        "The ReXGlue SDK submodule (${REXSDK_DIR}) is missing or not on the brickband branch of "
        "ArtixXery/rexglue-sdk. Run: git submodule sync && git submodule update --init --recursive --force")
endif()

# Both graphics backends: D3D12 and Vulkan.
if(WIN32)
    set(REXGLUE_USE_D3D12 ON CACHE BOOL "Enable the D3D12 graphics backend")
endif()
set(REXGLUE_USE_VULKAN ON CACHE BOOL "Enable the Vulkan graphics backend")

add_subdirectory("${REXSDK_DIR}" rexglue-sdk)
# The SDK's tools and runtime use narrow paths: UTF-8 ones, or a folder such as C:\\Users\\José would not open.
if(WIN32)
    target_sources(rexglue PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/res/utf8.manifest")
endif()

# The game's own code is not in this program: lrb_game.dll, built from the player's disc (gamekit/README.md). Both sides
# of the bridge are written again whenever a hook changes.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/make_bridge.py"
    COMMAND_ERROR_IS_FATAL ANY OUTPUT_VARIABLE bridge OUTPUT_STRIP_TRAILING_WHITESPACE)
message(STATUS "${bridge}")
file(GLOB BRIDGE_INPUTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/lrb_*.toml"
    "${CMAKE_CURRENT_SOURCE_DIR}/gamekit/include/*" "${CMAKE_CURRENT_SOURCE_DIR}/gamekit/include/rex/*")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${BRIDGE_INPUTS}
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/make_bridge.py" "${CMAKE_CURRENT_SOURCE_DIR}/builder/builder.cpp")

# Sources. The patches of Rock Band 2 (reference/rb2/src/) come here one by one, with this game's addresses.
set(LRB_SOURCES
    src/ark.cpp
    src/audio_barrier.cpp
    src/controller_layout.cpp
    src/achievements.cpp
    src/fps_counter.cpp
    src/crash_report.cpp
    src/framerate.cpp
    src/game_library.cpp
    src/game_menus.cpp
    src/widescreen.cpp
    src/gpu_wait.cpp
    src/main.cpp
    src/native_x_renderer_lrb.cpp
    src/options.cpp
    src/pad_relay.cpp
    src/pause_log.cpp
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

target_include_directories(lrb PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(lrb PRIVATE rex::runtime)
# The achievements reported to RecompLauncher (src/achievements.cpp).
add_subdirectory(thirdparty/recomp-achievements/sdk EXCLUDE_FROM_ALL)
target_link_libraries(lrb PRIVATE rl_achievements)
if(WIN32)
    target_sources(lrb PRIVATE res/utf8.manifest)
endif()
rexglue_configure_target(lrb GPU_PLUGINS xenos)

# NativeXRenderer: the native renderer (src/native_x_renderer_lrb.cpp: hooks and profile), and NVIDIA's runtime beside the
# executable.
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/native_x_renderer/thirdparty/diligent-core/CMakeLists.txt")
    message(FATAL_ERROR "DiligentCore is missing. Run: git submodule update --init --recursive")
endif()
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
    set(PACK_SOURCES builder/pack.cpp builder/lzma/LzmaDec.c builder/lzma/Lzma2Dec.c builder/lzma/Bra86.c)
    # Its first run builds the game's library (builder/).
    target_sources(lrb_launcher PRIVATE builder/builder.cpp ${PACK_SOURCES})
    # Small rather than fast: it draws a few menus.
    target_compile_options(lrb_launcher PRIVATE $<$<CONFIG:Release>:-Oz>)
    target_include_directories(lrb_launcher PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    # The game reads which of the launchers' profiles it runs with (src/startup.cpp, ConfigureProfile).
    recomp_launcher_add_profiles(lrb SDK_DIR "${REXSDK_DIR}")
endif()

# The shaders seen while playing, by their hashes (docs/native-x-renderer.md), beside the executable.
add_custom_command(TARGET lrb POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
    "${CMAKE_CURRENT_SOURCE_DIR}/res/575207F0.pipelines.list" "$<TARGET_FILE_DIR:lrb>" VERBATIM)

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

# The kit beside the program: what turns the player's disc into lrb_game.dll (gamekit/README.md). The compiler is the one
# this project is built with; brickband-build.exe runs it, as the launcher does.
if(WIN32)
    add_executable(brickband_build builder/main.cpp builder/builder.cpp ${PACK_SOURCES} recomp_launcher/install.cpp recomp_launcher/iso.cpp)
    target_include_directories(brickband_build PRIVATE launcher recomp_launcher src res "${CMAKE_CURRENT_SOURCE_DIR}")
    target_compile_definitions(brickband_build PRIVATE UNICODE _UNICODE NOMINMAX)
    target_link_libraries(brickband_build PRIVATE shell32 ole32)
    set_target_properties(brickband_build PROPERTIES OUTPUT_NAME "brickband-build")
    target_link_options(brickband_build PRIVATE -municode)
    set(KIT "$<TARGET_FILE_DIR:lrb>/kit")
    add_custom_command(OUTPUT "${CMAKE_BINARY_DIR}/kit.stamp"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/make_kit.py" --llvm "${CMAKE_CXX_COMPILER}"
                --rexglue "$<TARGET_FILE:rex::rexglue>" --runtime "$<TARGET_FILE:rex::runtime>" --out "${KIT}"
        COMMAND "${CMAKE_COMMAND}" -E touch "${CMAKE_BINARY_DIR}/kit.stamp"
        DEPENDS ${BRIDGE_INPUTS} gamekit/bridge.cpp scripts/make_kit.py rex::rexglue rex::runtime
        COMMENT "Gathering the game kit" VERBATIM)
    add_custom_target(game_kit ALL DEPENDS "${CMAKE_BINARY_DIR}/kit.stamp")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/default.xex")
        add_custom_target(game_library ALL
            COMMAND brickband_build "$<TARGET_FILE_DIR:lrb>" "${CMAKE_CURRENT_SOURCE_DIR}/assets/default.xex"
            DEPENDS lrb brickband_build game_kit
            COMMENT "The game's library, if it changed" USES_TERMINAL VERBATIM)
    endif()
endif()
