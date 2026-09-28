cmake_minimum_required(VERSION 3.20)
project(AmnesiaHeadTracking VERSION 0.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Amnesia: The Dark Descent (HPL2 engine) is a 32-bit OpenGL game. The .asi is
# loaded by Ultimate ASI Loader (renamed to wininet.dll, which the game imports).
# Configure with -A Win32.

option(HEADTRACKING_DEBUG_LOGGING "Enable verbose file logging" OFF)
option(HEADTRACKING_BUILD_TESTS "Build the host-side config tests" OFF)

if(WIN32)
    add_definitions(-DWIN32_LEAN_AND_MEAN -DNOMINMAX -D_CRT_SECURE_NO_WARNINGS)
    if(HEADTRACKING_DEBUG_LOGGING)
        add_definitions(-DHEADTRACKING_DEBUG_LOGGING=1)
    endif()
    # Static runtime so the .asi has no MSVC redist dependency.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

# --- MinHook (vendored) ---
add_library(minhook STATIC
    extern/minhook/src/buffer.c
    extern/minhook/src/hook.c
    extern/minhook/src/trampoline.c
    extern/minhook/src/hde/hde32.c
    extern/minhook/src/hde/hde64.c
)
target_include_directories(minhook PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/extern/minhook/include)

# --- cameraunlock-core (submodule) ---
# Build the shared static lib plus its MinHook-backed HookManager wrapper.
# Tests are off: this is a mod build, not the core's own test run.
set(CAMERAUNLOCK_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CAMERAUNLOCK_BUILD_HOOKS ON CACHE BOOL "" FORCE)
add_subdirectory(cameraunlock-core/cpp ${CMAKE_BINARY_DIR}/cameraunlock-core)

# --- Mod (.asi) ---
set(MOD_SOURCES
    src/main.cpp
    src/mod.cpp
    src/config.cpp
    src/legacy_config/legacy_config.cpp
    src/camera_hook.cpp
    src/crosshair_hook.cpp
    src/game_state.cpp
)

add_library(AmnesiaHeadTracking SHARED ${MOD_SOURCES})

target_include_directories(AmnesiaHeadTracking PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/extern/minhook/include
)

target_link_libraries(AmnesiaHeadTracking PRIVATE
    cameraunlock
    cameraunlock_hooks
    minhook
)

if(WIN32)
    target_link_libraries(AmnesiaHeadTracking PRIVATE ws2_32)
endif()

if(MSVC)
    target_compile_options(AmnesiaHeadTracking PRIVATE /W4 /permissive- /Zc:__cplusplus)
endif()

# Output as .asi for Ultimate ASI Loader.
set_target_properties(AmnesiaHeadTracking PROPERTIES
    PREFIX ""
    OUTPUT_NAME "AmnesiaHeadTracking"
    SUFFIX ".asi"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin"
)

# ---------- host-side config tests (no game dependency) ----------
# Built in their own tree by scripts/run-tests.ps1 (pixi run test), never in build/.
if(HEADTRACKING_BUILD_TESTS)
    enable_testing()

    # The config differential test. The oracle is the dev pre-release's reader with the core
    # sources it compiled, copied verbatim into tests/config_differential/oracle, and that build's
    # hotkey registration over the chord guards of its pin. It is two libraries, each renaming the
    # namespaces its own way, so neither collides with the other or with the current core.
    set(AMNESIA_ORACLE_DIR ${CMAKE_SOURCE_DIR}/tests/config_differential/oracle)
    add_library(amnesia_config_oracle STATIC
        ${AMNESIA_ORACLE_DIR}/src/config.cpp
        ${AMNESIA_ORACLE_DIR}/core/src/config/ini_reader.cpp
        ${AMNESIA_ORACLE_DIR}/core/src/logging/file_log.cpp
        tests/config_differential/oracle_config_adapter.cpp
    )
    target_include_directories(amnesia_config_oracle PRIVATE
        ${AMNESIA_ORACLE_DIR}/src
        ${AMNESIA_ORACLE_DIR}/core/include
        ${CMAKE_SOURCE_DIR}/tests/config_differential)
    target_compile_definitions(amnesia_config_oracle PRIVATE
        cameraunlock=amn_oracle_core
        AmnesiaHT=amn_oracle)

    add_library(amnesia_hotkeys_oracle STATIC
        tests/config_differential/oracle_hotkeys_adapter.cpp
    )
    target_include_directories(amnesia_hotkeys_oracle PRIVATE
        ${CMAKE_SOURCE_DIR}/tests/config_differential/oracle_fake
        ${AMNESIA_ORACLE_DIR}/core/include
        ${CMAKE_SOURCE_DIR}/tests/config_differential)
    target_compile_definitions(amnesia_hotkeys_oracle PRIVATE
        cameraunlock=amn_oracle_hk_core)

    add_executable(config_differential_tests
        tests/config_differential/differential_tests.cpp
        src/config.cpp
        src/legacy_config/legacy_config.cpp
    )
    target_include_directories(config_differential_tests PRIVATE
        src
        tests/config_differential)
    target_compile_definitions(config_differential_tests PRIVATE
        AMNESIA_DIFFERENTIAL_DATA="${CMAKE_SOURCE_DIR}/tests/config_differential/data"
        AMNESIA_COMMITTED_CONFIG="${CMAKE_SOURCE_DIR}/config/HeadTracking.ini")
    target_link_libraries(config_differential_tests PRIVATE
        cameraunlock amnesia_config_oracle amnesia_hotkeys_oracle)
    if(MSVC)
        target_compile_options(config_differential_tests PRIVATE /W4 /permissive-)
    endif()
    add_test(NAME config_differential_tests COMMAND config_differential_tests)

    # Core's canonical config lint over the committed file and every file the differential test
    # migrated, which it writes beside itself under migrated.
    add_test(NAME config_lint COMMAND node
        ${CMAKE_SOURCE_DIR}/tests/config_differential/lint-migrated.mjs
        $<TARGET_FILE_DIR:config_differential_tests>/migrated)
    set_tests_properties(config_lint PROPERTIES DEPENDS config_differential_tests)
    set_tests_properties(config_differential_tests config_lint PROPERTIES LABELS differential)

    # The committed config against the table, a first start, the mode hotkey's saves and the
    # legacy file's ANSI path. `--render-config <path>` makes it write the committed file instead
    # (pixi run render-config).
    add_executable(config_tests
        tests/config_tests.cpp
        src/config.cpp
        src/legacy_config/legacy_config.cpp
    )
    target_include_directories(config_tests PRIVATE src)
    target_compile_definitions(config_tests PRIVATE
        AMNESIA_COMMITTED_CONFIG="${CMAKE_SOURCE_DIR}/config/HeadTracking.ini")
    target_link_libraries(config_tests PRIVATE cameraunlock)
    if(MSVC)
        target_compile_options(config_tests PRIVATE /W4 /permissive-)
    endif()
    add_test(NAME config_tests COMMAND config_tests)
endif()

message(STATUS "")
message(STATUS "Amnesia Head Tracking:")
message(STATUS "  Version:      ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Output:       bin/<config>/AmnesiaHeadTracking.asi")
message(STATUS "")
