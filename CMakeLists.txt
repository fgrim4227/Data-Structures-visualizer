# Build configuration for the Interactive Data Structures Visualizer (C++20, SFML 3, Dear ImGui).
cmake_minimum_required(VERSION 3.20)
project(VisualizadorEstructuras VERSION 1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- Optimization 1: Compiler cache (ccache) ---
find_program(CCACHE_PROGRAM ccache)
if(CCACHE_PROGRAM)
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
endif()

# --- Optimization 2: Default to Release build ---
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build." FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

include(FetchContent)

# --- Optimization 3: Disable optional SFML targets for faster builds ---
set(SFML_BUILD_DOC_API OFF CACHE BOOL "Disable SFML docs" FORCE)
set(SFML_BUILD_EXAMPLES OFF CACHE BOOL "Disable SFML examples" FORCE)
set(SFML_BUILD_TEST_SUITE OFF CACHE BOOL "Disable SFML tests" FORCE)

# 1. Fetch SFML 3
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.0
)
FetchContent_MakeAvailable(SFML)

# 2. Fetch Dear ImGui (v1.91.5 for compatibility with ImGui-SFML v3.0)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.91.5 
)
FetchContent_MakeAvailable(imgui) 

# 3. Configure paths for ImGui-SFML bridge
set(IMGUI_DIR ${imgui_SOURCE_DIR} CACHE PATH "Path to ImGui")
set(IMGUI_SFML_FIND_SFML OFF CACHE BOOL "")
set(SFML_DIR ${sfml_BINARY_DIR} CACHE PATH "")

# 4. Fetch ImGui-SFML bridge
FetchContent_Declare(
    imgui-sfml
    GIT_REPOSITORY https://github.com/SFML/imgui-sfml.git
    GIT_TAG v3.0
)
FetchContent_MakeAvailable(imgui-sfml)

# 5. Project target configuration
include_directories(include ${imgui_SOURCE_DIR})
file(GLOB SOURCES "src/*.cpp")

add_executable(${PROJECT_NAME} main.cpp ${SOURCES})

target_link_libraries(${PROJECT_NAME} 
    sfml-graphics 
    sfml-window 
    sfml-system 
    ImGui-SFML::ImGui-SFML
)

# Copy runtime assets and sample sequence file to the build directory
file(COPY assets DESTINATION ${CMAKE_BINARY_DIR})
if(EXISTS "${CMAKE_SOURCE_DIR}/secuencia.txt")
    file(COPY secuencia.txt DESTINATION ${CMAKE_BINARY_DIR})
endif()