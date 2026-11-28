function(add_invaders_test name)
    add_executable(invaders_${name}_tests ${name}_tests.cpp)
    target_link_libraries(invaders_${name}_tests PRIVATE space_invaders_core)
    target_include_directories(invaders_${name}_tests PRIVATE "${PROJECT_SOURCE_DIR}/tests")
    # Required checks use test::require, but keep any assert active in Release too.
    if(MSVC)
        target_compile_options(invaders_${name}_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(invaders_${name}_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME invaders_${name} COMMAND invaders_${name}_tests)
    set_tests_properties(invaders_${name} PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endfunction()

# Proves -UNDEBUG is honoured for the invaders test targets too.
add_executable(invaders_build_mode_tests "${PROJECT_SOURCE_DIR}/tests/build_mode_tests.cpp")
target_link_libraries(invaders_build_mode_tests PRIVATE space_invaders_core)
target_include_directories(invaders_build_mode_tests PRIVATE "${PROJECT_SOURCE_DIR}/tests")
if(MSVC)
    target_compile_options(invaders_build_mode_tests PRIVATE /UNDEBUG)
else()
    target_compile_options(invaders_build_mode_tests PRIVATE -UNDEBUG)
endif()
add_test(NAME invaders_build_mode COMMAND invaders_build_mode_tests)

add_invaders_test(rules)
add_invaders_test(rng)
add_invaders_test(pools)
add_invaders_test(turret)
add_invaders_test(rack)
add_invaders_test(combat)
add_invaders_test(lives)
add_invaders_test(chord)
add_invaders_test(hud)
add_invaders_test(sprites)
add_invaders_test(wiggle)
add_invaders_test(starfield)
add_invaders_test(assets)
add_invaders_test(shot_rules)
add_invaders_test(wave_rules)
add_invaders_test(score)
add_invaders_test(rack_speed)
add_invaders_test(waves)
add_invaders_test(alien_fire)
add_invaders_test(world_start)
add_invaders_test(bunker)
add_invaders_test(bunker_world)
add_invaders_test(bunker_hits)
add_invaders_test(bunker_sweep)
add_invaders_test(bunker_redraw)
add_invaders_test(saucer)
add_invaders_test(saucer_prize)
add_invaders_test(saucer_slot)
add_invaders_test(saucer_timer)
add_invaders_test(saucer_payout)
add_invaders_test(effects)
add_invaders_test(blowup)
add_invaders_test(arcade_acceptance)
add_invaders_test(shot_sweep)
add_invaders_test(wave_freeze)
add_invaders_test(wave_cleanup)
add_invaders_test(optional_sprite_loader)
target_compile_definitions(invaders_assets_tests PRIVATE ${INVADERS_APP_DEFINITIONS})

# Give the real loader one optional PNG at a time, using a copy of the shipped turret image.
set(invaders_optional_fixture_dir "${CMAKE_CURRENT_BINARY_DIR}/optional_sprite_fixtures")
foreach(sprite IN ITEMS saucer alien_blast player_blast bunker_cell)
    configure_file("${PROJECT_SOURCE_DIR}/assets/space_invaders/turret.png"
        "${invaders_optional_fixture_dir}/${sprite}/${sprite}.png" COPYONLY)
endforeach()
target_compile_definitions(invaders_optional_sprite_loader_tests PRIVATE
    INVADERS_OPTIONAL_FIXTURE_DIR="${invaders_optional_fixture_dir}")

# The app shell: --help must exit 0 without a window, a bad option must fail.
add_test(NAME invaders_help COMMAND space_invaders --help)
add_test(NAME invaders_bad_option COMMAND space_invaders --bogus)
set_tests_properties(invaders_bad_option PROPERTIES WILL_FAIL TRUE)

# Headless real-app probe, pool and heap mode. Linux/GCC only (it wraps a C symbol at link
# time); it needs no network, so no unshare or ip.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU"
        AND CMAKE_SIZEOF_VOID_P EQUAL 8)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_FOUND)
        add_executable(invaders_smoke_probe invaders_smoke.cpp
            "${PROJECT_SOURCE_DIR}/src/space_invaders/app/main.cpp" ${INVADERS_APP_SOURCES})
        target_link_libraries(invaders_smoke_probe PRIVATE space_invaders_core SDL3::SDL3)
        target_compile_definitions(invaders_smoke_probe PRIVATE main=game_main
            ${INVADERS_APP_DEFINITIONS})
        target_link_options(invaders_smoke_probe PRIVATE "-Wl,--wrap=SDL_GetKeyboardState")
        add_test(NAME invaders_app_smoke
            COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/invaders_smoke.py"
                --probe "$<TARGET_FILE:invaders_smoke_probe>")
        set_tests_properties(invaders_app_smoke PROPERTIES TIMEOUT 180 RUN_SERIAL TRUE LABELS app)
    else()
        message(STATUS "Invaders app smoke skipped: Python3 is required")
    endif()
endif()
