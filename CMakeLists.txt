cmake_minimum_required(VERSION 3.22)

project(TowerDefense VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# Allow dependencies with older cmake_minimum_required (e.g. bundled GLFW) on CMake 4.x+
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

include(FetchContent)

# --- Raylib ---
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)

FetchContent_Declare(
    raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        6.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(raylib)

# --- Dear ImGui ---
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.92.7
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(imgui)

add_library(imgui STATIC
    "${imgui_SOURCE_DIR}/imgui.cpp"
    "${imgui_SOURCE_DIR}/imgui_demo.cpp"
    "${imgui_SOURCE_DIR}/imgui_draw.cpp"
    "${imgui_SOURCE_DIR}/imgui_tables.cpp"
    "${imgui_SOURCE_DIR}/imgui_widgets.cpp"
)
target_include_directories(imgui PUBLIC "${imgui_SOURCE_DIR}")
target_compile_features(imgui PUBLIC cxx_std_20)

# --- rlImGui ---
FetchContent_Declare(
    rlimgui
    GIT_REPOSITORY https://github.com/raylib-extras/rlImGui.git
    GIT_TAG        Raylib_6_0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(rlimgui)

add_library(rlimgui STATIC
    "${rlimgui_SOURCE_DIR}/rlImGui.cpp"
)
target_include_directories(rlimgui PUBLIC "${rlimgui_SOURCE_DIR}")
target_link_libraries(rlimgui PUBLIC raylib imgui)
target_compile_features(rlimgui PUBLIC cxx_std_20)

# --- Application Target ---
file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

if(NOT PROJECT_SOURCES AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
    set(PROJECT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
endif()

if(PROJECT_SOURCES)
    add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})
    target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)

    find_package(Threads REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        raylib
        imgui
        rlimgui
        Threads::Threads
    )

    if(MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/assets"
                "$<TARGET_FILE_DIR:${PROJECT_NAME}>/assets"
        )
    endif()
else()
    message(STATUS "No source files found in src/ (or main.cpp); ${PROJECT_NAME} executable target skipped.")
endif()

# --- Tests ---
enable_testing()

function(add_unit_test target_name source_file)
    add_executable(${target_name} "${CMAKE_CURRENT_SOURCE_DIR}/${source_file}")
    target_include_directories(${target_name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_compile_features(${target_name} PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /utf-8)
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME ${target_name} COMMAND ${target_name})
endfunction()

add_unit_test(VectorTests       tests/test_vector.cpp)
add_unit_test(SparseSetTests    tests/test_sparse_set.cpp)
add_unit_test(RegistryTests     tests/test_registry.cpp)
add_unit_test(LocalizationTests tests/test_localization.cpp)
add_unit_test(MapTests          tests/test_map.cpp)
add_unit_test(GameSessionTests  tests/test_game_session.cpp)
add_unit_test(EnemySystemsTests tests/test_enemy_systems.cpp)
add_unit_test(WaveSystemTests   tests/test_waves.cpp)
add_unit_test(TowerSystemsTests tests/test_towers.cpp)
