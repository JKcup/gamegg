cmake_minimum_required(VERSION 3.20)

project(voxel_engine LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL3 CONFIG REQUIRED)
find_package(OpenGL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(SDL3_ttf CONFIG REQUIRED)

# DomCore: Subcore runtime (dependency-ordered init/update/shutdown).
set(DOMCORE_BUILD_EXAMPLE OFF CACHE BOOL "" FORCE)
set(BUILD_TESTING OFF CACHE BOOL "" FORCE)
add_subdirectory(DomCore)

add_executable(voxel_engine
    src/main.cpp
    src/gl.c

    src/config/config.cpp

    src/core/window.cpp
    src/core/timer.cpp

    src/world/block.cpp
    src/world/chunk.cpp
    src/world/world.cpp
    src/world/block_registry.cpp

    src/physics/ray.cpp
    src/physics/raycast.cpp
    src/physics/aabb.cpp
    src/physics/collision.cpp
    src/physics/collision_response.cpp

    src/resource/resource.cpp
    # src/resource/resource_test.cpp
    src/resource/resource_manager.cpp
    src/resource/texture_resource.cpp
    src/resource/texture_resource_loader.cpp

    src/render/shader.cpp
    src/render/camera.cpp
    src/render/chunk_mesh.cpp
    src/render/mesh_generator.cpp
    src/render/world_renderer.cpp
    src/render/texture.cpp
    src/render/block_outline_renderer.cpp
    src/render/render_state.cpp
    src/render/mesh_buffer.cpp

    src/ui/info_window.cpp

    src/input/input.cpp
    src/input/keyboard_input.cpp
    src/input/mouse_input.cpp

    src/math/vec3.cpp
    src/math/vec4.cpp
    src/math/mat4.cpp
    src/math/dvec3.cpp

    src/subcores/config_subcore.cpp
    src/subcores/app_subcore.cpp
    src/subcores/window_subcore.cpp
    src/subcores/input_subcore.cpp
    src/subcores/resource_subcore.cpp
    src/subcores/world_subcore.cpp
    src/subcores/camera_subcore.cpp
    src/subcores/interaction_subcore.cpp
    src/subcores/world_renderer_subcore.cpp
    src/subcores/debug_ui_subcore.cpp
    src/subcores/render_subcore.cpp
)

target_include_directories(voxel_engine PRIVATE include)

target_link_libraries(voxel_engine PRIVATE
    SDL3::SDL3
    OpenGL::GL
    nlohmann_json::nlohmann_json
    SDL3_ttf::SDL3_ttf
    DomCore::DomCore
)

if(MSVC)
    target_compile_options(voxel_engine PRIVATE /W4)
else()
    target_compile_options(voxel_engine PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Copy runtime assets next to the executable.

add_custom_command(TARGET voxel_engine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/data"
        "$<TARGET_FILE_DIR:voxel_engine>/data"

    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/ui"
        "$<TARGET_FILE_DIR:voxel_engine>/ui"

    VERBATIM
)

target_compile_definitions(voxel_engine PRIVATE
    $<$<CONFIG:Debug>:GAMEGG_DEV>
    $<$<CONFIG:Release>:GAMEGG_RELEASE>
)