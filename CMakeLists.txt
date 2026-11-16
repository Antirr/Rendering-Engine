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
        src/private/core/Application.cpp
        src/public/core/Application.h
        src/private/asset/AssimpLoader.cpp
        src/public/asset/AssimpLoader.h
        src/public/rendering/Vertex.h
        src/private/rendering/Mesh.cpp
        src/public/rendering/Mesh.h
        src/private/rendering/Model.cpp
        src/public/rendering/Model.h
        src/private/rendering/Texture.cpp
        src/public/rendering/Texture.h
        src/private/rendering/Shader.cpp
        src/public/rendering/Shader.h
        src/private/rendering/Material.cpp
        src/public/rendering/Material.h
        src/public/core/Math.h
        src/public/core/Types.h
        src/public/ecs/Phases.h
        src/public/ecs/components/window/WindowHandle.h
        src/public/ecs/components/window/WindowSize.h
        src/public/ecs/components/Scene.h
        src/public/ecs/components/WorldTransform.h
        src/public/ecs/components/LocalTransform.h
        src/public/ecs/components/Camera.h
        src/public/ecs/components/ActiveCamera.h
        src/public/ecs/components/rendering/RenderView.h
        src/public/ecs/components/rendering/RenderResources.h
        src/public/ecs/components/rendering/SpriteRenderer.h
        src/public/ecs/components/rendering/MeshRenderer.h
        src/public/ecs/components/editor/EditorState.h
        src/public/ecs/components/editor/EditorCamera.h
        src/public/ecs/components/editor/EditorPanel.h
        src/public/ecs/components/editor/EditorPanelFlags.h
        src/public/ecs/components/editor/InspectionDrawer.h
        src/public/ecs/components/editor/EditorOnly.h
        src/private/ecs/modules/PhasesModule.cpp
        src/public/ecs/modules/PhasesModule.h
        src/private/ecs/modules/WindowModule.cpp
        src/public/ecs/modules/WindowModule.h
        src/private/ecs/modules/TransformModule.cpp
        src/public/ecs/modules/TransformModule.h
        src/private/ecs/modules/RenderModule.cpp
        src/public/ecs/modules/RenderModule.h
        src/private/ecs/modules/ImGuiModule.cpp
        src/public/ecs/modules/ImGuiModule.h
        src/private/ecs/modules/EditorModule.cpp
        src/public/ecs/modules/EditorModule.h
        src/private/ecs/editor/DefaultPanels.cpp
        src/public/ecs/editor/DefaultPanels.h
        src/public/ecs/components/lighting/Light.h
        src/private/ecs/modules/LightingModule.cpp
        src/public/ecs/modules/LightingModule.h
        src/public/ecs/editor/FieldDrawers.h
        src/private/ecs/editor/FieldDrawers.cpp
        src/public/ecs/components/rendering/RenderTarget.h
        src/public/ecs/components/rendering/RenderSettings.h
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