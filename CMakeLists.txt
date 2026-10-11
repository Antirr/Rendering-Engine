cmake_minimum_required(VERSION 3.29)
project(RenderingEngine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(glad CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_package(flecs CONFIG REQUIRED)

set(ASSET_SRC ${PROJECT_SOURCE_DIR}/assets)
set(SHADER_SRC ${PROJECT_SOURCE_DIR}/shaders)
set(IMGUI_DIR ${PROJECT_SOURCE_DIR}/src/external/imgui)

add_library(imgui STATIC
        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_demo.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
        ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)

target_include_directories(imgui PUBLIC ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

add_executable(RenderingEngine
        src/main.cpp
        src/private/asset/AssimpLoader.cpp
        src/public/asset/AssimpLoader.h
        src/public/rendering/Vertex.h
        src/private/rendering/Mesh.cpp
        src/public/rendering/Mesh.h
        src/private/rendering/Model.cpp
        src/public/rendering/Model.h
        src/private/rendering/Texture.cpp
        src/public/rendering/Texture.h
        src/private/core/Application.cpp
        src/public/core/Application.h
        src/private/rendering/Shader.cpp
        src/public/rendering/Shader.h
        src/private/rendering/Material.cpp
        src/public/rendering/Material.h
        src/public/core/Math.h
        src/public/core/Types.h
)

target_include_directories(RenderingEngine PRIVATE
        ${PROJECT_SOURCE_DIR}/src/public
        ${Stb_INCLUDE_DIR}
)
target_link_libraries(RenderingEngine PRIVATE
        imgui
        glad::glad
        glfw
        glm::glm
        assimp::assimp
        flecs::flecs
)
target_compile_definitions(RenderingEngine PRIVATE GLM_FORCE_LEFT_HANDED)

add_custom_target(copy_shaders  ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${SHADER_SRC}
        ${CMAKE_CURRENT_BINARY_DIR}/shaders
        COMMENT "Copying shaders..."
)

add_custom_target(copy_assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${ASSET_SRC}
        ${CMAKE_CURRENT_BINARY_DIR}/assets
        COMMENT "Copying assets..."
)
add_dependencies(RenderingEngine copy_shaders copy_assets)