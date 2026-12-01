cmake_minimum_required(VERSION 3.20)

project(voxel_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(voxel_engine
    src/main.cpp
    src/gl.c

    src/world/block.cpp
    src/world/chunk.cpp
    src/world/world.cpp
    src/world/block_registry.cpp

    src/render/shader.cpp
    src/render/camera.cpp
    src/render/chunk_mesh.cpp
    src/render/mesh_generator.cpp
    src/render/world_renderer.cpp
    src/render/texture.cpp

    src/math/vec3.cpp
    src/math/mat4.cpp
)

target_include_directories(voxel_engine PRIVATE include)

target_link_libraries(voxel_engine PRIVATE
    SDL3::SDL3
    OpenGL::GL
    nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(voxel_engine PRIVATE /W4)
else()
    target_compile_options(voxel_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()