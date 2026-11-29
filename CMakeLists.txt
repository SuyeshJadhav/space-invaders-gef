cmake_minimum_required(VERSION 3.28)
project(space_invaders LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Download the pinned engine (memory pools) unless a local checkout is supplied.
set(GEF_ENGINE_DIR "" CACHE PATH
    "Optional local GEF_engine checkout compatible with the pinned commit")
set(ENGINE_BUILD_TESTS OFF CACHE BOOL "Build engine tests" FORCE)
if(GEF_ENGINE_DIR)
    get_filename_component(GAME_ENGINE_SOURCE_DIR "${GEF_ENGINE_DIR}" ABSOLUTE
        BASE_DIR "${CMAKE_CURRENT_SOURCE_DIR}")
    if(NOT EXISTS "${GAME_ENGINE_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR
            "GEF_engine not found at: ${GAME_ENGINE_SOURCE_DIR}\n"
            "Correct -DGEF_ENGINE_DIR=/absolute/path/to/GEF_engine, or use "
            "-DGEF_ENGINE_DIR= to download the pinned engine automatically.")
    endif()
else()
    include(FetchContent)
    FetchContent_Declare(gef_engine
        GIT_REPOSITORY https://github.com/ShounakDeshmukh/GEF_engine.git
        GIT_TAG 906d395ea0db7906c4016bd0b0a64f55a001de46 # main after PR #28 (memory pools; same tree as cbcc806)
        SYSTEM
        EXCLUDE_FROM_ALL
    )
    FetchContent_MakeAvailable(gef_engine)
    set(GAME_ENGINE_SOURCE_DIR "${gef_engine_SOURCE_DIR}")
endif()
foreach(feature IN ITEMS engine/events/eventManager.hpp engine/memory/objectAllocator.hpp)
    if(NOT EXISTS "${GAME_ENGINE_SOURCE_DIR}/include/${feature}")
        message(FATAL_ERROR
            "Required engine headers are missing: ${feature}\n"
            "Use the pinned GEF_engine commit or a compatible checkout with "
            "-DGEF_ENGINE_DIR=/path/to/GEF_engine, or clear "
            "-DGEF_ENGINE_DIR= to download the pinned release.")
    endif()
endforeach()
set(GAME_HUD_FONT "${GAME_ENGINE_SOURCE_DIR}/examples/hello_entity/assets/SuperBouncer.ttf")
if(NOT EXISTS "${GAME_HUD_FONT}")
    message(FATAL_ERROR
        "HUD font not found at: ${GAME_HUD_FONT}\n"
        "Use a complete engine checkout, including examples/hello_entity/assets.")
endif()
if(GEF_ENGINE_DIR)
    add_subdirectory("${GAME_ENGINE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/engine" EXCLUDE_FROM_ALL)
endif()


set(GAME_CORE_SOURCES
    src/space_invaders/hud.cpp
    src/space_invaders/options.cpp
    src/space_invaders/rng.cpp
    src/space_invaders/rules.cpp
    src/space_invaders/sprite_loader.cpp
    src/space_invaders/ui_loader.cpp
    src/space_invaders/starfield.cpp
    src/space_invaders/world.cpp
    src/space_invaders/world_combat.cpp
    src/space_invaders/world_player.cpp
    src/space_invaders/world_rack.cpp
    src/space_invaders/arcade_rules.cpp
    src/space_invaders/world_waves.cpp
    src/space_invaders/bunker.cpp
    src/space_invaders/world_bunkers.cpp
    src/space_invaders/world_saucer.cpp
    src/space_invaders/world_effects.cpp
)
add_library(space_invaders_core STATIC ${GAME_CORE_SOURCES})
target_include_directories(space_invaders_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(space_invaders_core PUBLIC engine::engine)
target_compile_options(space_invaders_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

set(INVADERS_APP_SOURCES
    src/space_invaders/app/invaders_app.cpp
    src/space_invaders/app/invaders_render.cpp
)
list(TRANSFORM INVADERS_APP_SOURCES PREPEND "${PROJECT_SOURCE_DIR}/")
set(INVADERS_APP_DEFINITIONS GAME_FONT_PATH="${GAME_HUD_FONT}"
    INVADERS_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/space_invaders/")
add_executable(space_invaders src/space_invaders/app/main.cpp ${INVADERS_APP_SOURCES})
target_link_libraries(space_invaders PRIVATE space_invaders_core)
target_compile_definitions(space_invaders PRIVATE ${INVADERS_APP_DEFINITIONS})
target_compile_options(space_invaders PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
)

option(GAME_BUILD_TESTS "Build game regression checks" ON)
if(GAME_BUILD_TESTS)
    enable_testing()
    add_test(NAME build_setup COMMAND "${CMAKE_COMMAND}"
        "-DGAME_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
        "-DTEST_ROOT=${CMAKE_CURRENT_BINARY_DIR}/setup-checks"
        "-DTEST_GENERATOR=${CMAKE_GENERATOR}"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/build_setup_tests.cmake")
    add_subdirectory(tests)
endif()
