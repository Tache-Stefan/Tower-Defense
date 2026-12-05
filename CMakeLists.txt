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

add_executable(VectorTests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vector.cpp"
)
target_include_directories(VectorTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(VectorTests PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(VectorTests PRIVATE /W4 /utf-8)
else()
    target_compile_options(VectorTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME VectorTests COMMAND VectorTests)

add_executable(SparseSetTests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_sparse_set.cpp"
)
target_include_directories(SparseSetTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(SparseSetTests PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(SparseSetTests PRIVATE /W4 /utf-8)
else()
    target_compile_options(SparseSetTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME SparseSetTests COMMAND SparseSetTests)

add_executable(RegistryTests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_registry.cpp"
)
target_include_directories(RegistryTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(RegistryTests PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(RegistryTests PRIVATE /W4 /utf-8)
else()
    target_compile_options(RegistryTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME RegistryTests COMMAND RegistryTests)

add_executable(LocalizationTests
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_localization.cpp"
)
target_include_directories(LocalizationTests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(LocalizationTests PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(LocalizationTests PRIVATE /W4 /utf-8)
else()
    target_compile_options(LocalizationTests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME LocalizationTests COMMAND LocalizationTests)
