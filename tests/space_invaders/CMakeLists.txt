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
