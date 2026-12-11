cmake_minimum_required(VERSION 3.20)

# Apple Silicon 上如果用的是 Intel 版 cmake/ninja（例如 /usr/local/bin 下的旧 Homebrew），
# 整个构建会在 Rosetta 下以 x86_64 运行，命令行工具的 xcrun 只有 arm64 版本，编译会报
# "unable to load libxcrun ... need 'x86_64'"。这里在配置阶段提前给出明确提示。
if(CMAKE_HOST_APPLE)
    execute_process(
        COMMAND sysctl -n sysctl.proc_translated
        OUTPUT_VARIABLE I_HAVE_A_DREAM_ROSETTA
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(I_HAVE_A_DREAM_ROSETTA STREQUAL "1")
        message(FATAL_ERROR
            "CMake 正在 Rosetta（x86_64）下运行：${CMAKE_COMMAND}\n"
            "请改用 arm64 原生的 cmake 和 ninja，例如：\n"
            "  /opt/homebrew/bin/brew install cmake ninja\n"
            "  export PATH=/opt/homebrew/bin:$PATH\n"
            "然后删除 build 目录重新配置。详见 README 的“macOS（Apple Silicon）”一节。")
    endif()
endif()

project(I_HAVE_A_DREAM VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

option(ENABLE_TESTS "Enable tests" OFF)

# ============================================================
# raylib dependency
# ============================================================
# Priority:
# 1. Use local third_party/raylib if it exists
# 2. Otherwise download raylib using FetchContent
# ============================================================

set(LOCAL_RAYLIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/raylib")

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)

if(EXISTS "${LOCAL_RAYLIB_DIR}/CMakeLists.txt")
    message(STATUS "Using local raylib from third_party/raylib")

    add_subdirectory(
        "${LOCAL_RAYLIB_DIR}"
        "${CMAKE_BINARY_DIR}/third_party/raylib"
        EXCLUDE_FROM_ALL
    )
else()
    message(STATUS "Local raylib not found. Fetching raylib from GitHub.")

    FetchContent_Declare(
        raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )

    FetchContent_MakeAvailable(raylib)
endif()

# ============================================================
# nlohmann/json dependency（读取 lang/*.json 和 settings.json）
# ============================================================
# Priority:
# 1. Use local third_party/nlohmann_json if it exists
# 2. Otherwise download the release archive using FetchContent
# ============================================================

set(LOCAL_JSON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/nlohmann_json")

set(JSON_BuildTests OFF CACHE INTERNAL "")

if(EXISTS "${LOCAL_JSON_DIR}/CMakeLists.txt")
    message(STATUS "Using local nlohmann/json from third_party/nlohmann_json")

    add_subdirectory(
        "${LOCAL_JSON_DIR}"
        "${CMAKE_BINARY_DIR}/third_party/nlohmann_json"
        EXCLUDE_FROM_ALL
    )
else()
    message(STATUS "Local nlohmann/json not found. Fetching nlohmann/json from GitHub.")

    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )

    FetchContent_MakeAvailable(nlohmann_json)
endif()

# ============================================================
# Game domain library
# ============================================================

set(GAME_DOMAIN_SOURCES
    src/entities/character.cpp
    src/entities/enemy.cpp
    src/entities/enemies/melee_enemy.cpp
    src/entities/enemies/training_enemy.cpp
    src/entities/enemies/ranged_enemy.cpp
    src/entities/item.cpp
    src/entities/player.cpp
    src/entities/player_shadow.cpp
    src/input/player_controller.cpp
    src/localization/localization.cpp
    src/rendering/character_renderer.cpp
    src/rendering/hud_renderer.cpp
    src/rendering/player_sprite_renderer.cpp
    src/rendering/ui_text.cpp
    src/systems/combat_system.cpp
    src/systems/platform_system.cpp
    src/systems/player_action_system.cpp
    src/systems/projectile_system.cpp
    src/systems/save_game_store.cpp
    src/systems/settings_store.cpp
    src/systems/shadow_manager.cpp
    src/world/game_world.cpp
)

add_library(game_domain ${GAME_DOMAIN_SOURCES})

target_link_libraries(game_domain PUBLIC raylib nlohmann_json::nlohmann_json)

target_include_directories(game_domain PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ============================================================
# Engine and scenes
# ============================================================

add_library(game_app
    src/engine/confirm_menu.cpp
    src/engine/defeat_menu.cpp
    src/engine/main_menu.cpp
    src/engine/game_engine.cpp
    src/engine/pause_controller.cpp
    src/engine/pause_menu.cpp
    src/engine/settings_menu.cpp
    src/engine/ui_page_stack.cpp
    src/scenes/game_scene.cpp
)

target_link_libraries(game_app PUBLIC
    game_domain
    raylib
)

target_include_directories(game_app PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ============================================================
# Main executable
# ============================================================

add_executable(I_HAVE_A_DREAM
    src/main.cpp
)

# Keep the executable directly in build/ for both single- and multi-config
# generators so the VS Code launch/task paths stay consistent.
set_target_properties(I_HAVE_A_DREAM PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}"
    RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}"
)

target_link_libraries(I_HAVE_A_DREAM PRIVATE
    game_app
)

# 将资源和语言文件复制到可执行文件旁边，使从 build/ 目录直接运行时也能找到素材。
add_custom_command(TARGET I_HAVE_A_DREAM POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:I_HAVE_A_DREAM>/assets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/lang"
        "$<TARGET_FILE_DIR:I_HAVE_A_DREAM>/lang"
)

# ============================================================
# Warnings
# ============================================================

function(enable_project_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

enable_project_warnings(game_domain)
enable_project_warnings(game_app)
enable_project_warnings(I_HAVE_A_DREAM)

# macOS frameworks needed by raylib
if(APPLE)
    target_link_libraries(I_HAVE_A_DREAM PRIVATE
        "-framework IOKit"
        "-framework Cocoa"
        "-framework OpenGL"
    )
endif()

# ============================================================
# Tests
# ============================================================

if(ENABLE_TESTS)
    include(CTest)

    # ========================================================
    # GoogleTest dependency
    # ========================================================
    # Priority:
    # 1. Use local third_party/googletest if it exists
    # 2. Otherwise download GoogleTest using FetchContent
    # ========================================================

    set(LOCAL_GTEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest")

    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    if(EXISTS "${LOCAL_GTEST_DIR}/CMakeLists.txt")
        message(STATUS "Using local GoogleTest from third_party/googletest")

        add_subdirectory(
            "${LOCAL_GTEST_DIR}"
            "${CMAKE_BINARY_DIR}/third_party/googletest"
            EXCLUDE_FROM_ALL
        )
    else()
        message(STATUS "Local GoogleTest not found. Fetching GoogleTest from GitHub.")

        FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG v1.16.0
            GIT_SHALLOW TRUE
        )

        FetchContent_MakeAvailable(googletest)
    endif()

    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp"
    )

    if(NOT TEST_SOURCES)
        message(FATAL_ERROR
            "No test sources found. Add at least one file matching tests/*_test.cpp."
        )
    endif()

    add_executable(game_tests ${TEST_SOURCES})

    target_link_libraries(game_tests PRIVATE
        game_app
        GTest::gtest_main
    )

    enable_project_warnings(game_tests)

    # 测试直接读源码里的 lang/，检查各语言文件的 key 是否一致。
    target_compile_definitions(game_tests PRIVATE
        I_HAVE_A_DREAM_LANG_DIR="${CMAKE_CURRENT_SOURCE_DIR}/lang"
    )

    include(GoogleTest)
    gtest_discover_tests(game_tests)

    find_package(Python3 REQUIRED COMPONENTS Interpreter)

    add_test(
        NAME test_file_coverage
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_test_coverage.py
            --src-dir ${CMAKE_CURRENT_SOURCE_DIR}/src
            --tests-dir ${CMAKE_CURRENT_SOURCE_DIR}/tests
            --exclude main.cpp
    )
endif()
