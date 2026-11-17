#include "ecs/modules/EditorModule.h"

#include <algorithm>
#include <GLFW/glfw3.h>
#include <glm/gtc/quaternion.hpp>

#include "imgui_internal.h"
#include "ecs/editor/DefaultPanels.h"
#include "ecs/Phases.h"
#include "ecs/components/Camera.h"
#include "ecs/components/Scene.h"
#include "ecs/components/LocalTransform.h"
#include "ecs/components/WorldTransform.h"
#include "ecs/components/editor/EditorCamera.h"
#include "ecs/components/editor/EditorOnly.h"
#include "ecs/components/editor/EditorPanel.h"
#include "ecs/components/editor/EditorPanelFlags.h"
#include "ecs/components/editor/EditorState.h"
#include "ecs/components/editor/InspectionDrawer.h"
#include "ecs/components/lighting/Light.h"
#include "ecs/components/rendering/MeshRenderer.h"
#include "ecs/components/rendering/RenderSettings.h"
#include "ecs/components/rendering/RenderTarget.h"
#include "ecs/components/rendering/SpriteRenderer.h"
#include "ecs/components/window/WindowHandle.h"
#include "ecs/components/window/WindowSize.h"
#include "ecs/editor/FieldDrawers.h"
#include "ecs/modules/ImGuiModule.h"
#include "ecs/modules/LightingModule.h"
#include "ecs/modules/PhasesModule.h"
#include "ecs/modules/RenderModule.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"

namespace Core::ECS
{
    static void buildDefaultLayout(flecs::world world, ImGuiID dockId)
    {
        ImGui::DockBuilderRemoveNode(dockId);
        ImGui::DockBuilderAddNode(dockId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockId, ImGui::GetMainViewport()->WorkSize);

        ImGuiID center = dockId;
        ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.2f, nullptr, &center);
        ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.25f, nullptr, &center);

        world.each([&](const EditorPanel& panel)
        {
            ImGuiID node = 0;
            switch (panel.dockSlot)
            {
                case DockSlot::Left:
                    node = left;
                    break;
                case DockSlot::Right:
                    node = right;
                    break;
                case DockSlot::Center:
                    node = center;
                    break;
                default:
                    return;
            }
            ImGui::DockBuilderDockWindow(panel.title.c_str(), node);
        });

        ImGui::DockBuilderFinish(dockId);
    }

    EditorModule::EditorModule(flecs::world &world)
    {
        world.import<PhasesModule>();
        world.import<WindowModule>();
        world.import<ImGuiModule>();
        world.import<TransformModule>();
        world.import<LightingModule>();
        world.import<RenderModule>();

        world.module<EditorModule>();

        world.component<EditorCamera>().add(flecs::Singleton);
        world.component<EditorPanel>();
        world.component<EditorHidden>();
        world.component<InspectorDrawer>();
        world.component<ComponentMenu>();

        world.set<EditorState>({});
        world.set<EditorCamera>({});

        world.component<WorldTransform>().add<EditorHidden>();
        world.component<LocalTransform>()
            .set(InspectorDrawer { Editor::Panels::drawTransform })
            .set(ComponentMenu {"Transform"});
        world.component<MeshRenderer>().set(ComponentMenu {"Rendering/Mesh Renderer"});
        world.component<SpriteRenderer>().set(ComponentMenu {"Rendering/Sprite Renderer"});
        world.component<Camera>()
            .set(ComponentMenu {"Camera"})
            .add(flecs::With, world.component<LocalTransform>());
        world.component<Light>()
            .set(ComponentMenu {"Lighting/Light"})
            .add(flecs::With, world.component<LocalTransform>());

        Editor::registerDefaultFieldDrawers(world);

        auto editor = world.entity("editor").add<EditorOnly>();

        auto panelBase = world.prefab("PanelBase")
            .set(PanelFlags{ImGuiWindowFlags_NoCollapse});

        world.entity("Hierarchy")
            .child_of(editor)
            .is_a(panelBase)
            .set(EditorPanel{"Hierarchy", DockSlot::Left})
            .add<HierarchyPanel>()
            .add<EditorOnly>();

        world.entity("Inspector")
            .child_of(editor)
            .is_a(panelBase)
            .set(EditorPanel{"Inspector", DockSlot::Right})
            .add<InspectorPanel>()
            .add<EditorOnly>();

        world.entity("SceneView")
            .child_of(editor)
            .is_a(panelBase)
            .set(EditorPanel{"Scene", DockSlot::Center})
            .add<SceneViewPanel>()
            .add<EditorOnly>();

        world.system("EditorMenuBar")
            .kind<Phases::EditorUI>()
            .run([](flecs::iter& it)
            {
                flecs::world world = it.world();
                if (!ImGui::BeginMainMenuBar()) return;

                if (ImGui::BeginMenu("Window"))
                {
                    world.each([](EditorPanel& panel)
                    {
                        ImGui::MenuItem(panel.title.c_str(), nullptr, &panel.open);
                    });
                    ImGui::Separator();

                    if (ImGui::MenuItem("Reset Layout"))
                    {
                        world.get_mut<EditorState>().resetLayout = true;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("View"))
                {
                    ImGui::MenuItem("Wireframe", nullptr, &world.get_mut<RenderSettings>().wireframe);
                    ImGui::EndMenu();
                }
                if (auto* scenes = world.try_get_mut<SceneList>(); scenes && ImGui::BeginMenu("Scene"))
                {
                    for (int i = 0; i < static_cast<int>(scenes->names.size()); i++)
                    {
                        if (ImGui::MenuItem(scenes->names[i].c_str(), nullptr, i == scenes->current))
                            scenes->requested = i;
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            });

        world.system("EditorDockSpace")
            .kind<Phases::EditorUI>()
            .run([](flecs::iter& it)
            {
                flecs::world world = it.world();
                auto& state = world.get_mut<EditorState>();
                const ImGuiID dockId = ImGui::GetID("EditorDockSpace");

                static bool firstFrame = true;
                if (firstFrame)
                {
                    firstFrame = false;
                    ImGuiDockNode* node = ImGui::DockBuilderGetNode(dockId);

                    bool panelMissing = false;
                    world.each([&](const EditorPanel& panel)
                    {
                        if (!panel.open || panel.dockSlot == DockSlot::None) return;
                        if (!ImGui::FindWindowSettingsByID(ImHashStr(panel.title.c_str())))
                            panelMissing = true;
                    });
                    if (node == nullptr || node->IsLeafNode() || panelMissing)
                        state.resetLayout = true;
                }

                if (state.resetLayout)
                {
                    state.resetLayout = false;
                    buildDefaultLayout(world, dockId);
                }
                ImGui::DockSpaceOverViewport(dockId, ImGui::GetMainViewport());
            });

        world.system<const Scene>("UpdateScene")
            .kind(flecs::OnLoad)
            .each([](flecs::iter& iter, size_t entityIdx, const Scene& loadedScene)
            {
                auto& editorState = iter.world().get_mut<EditorState>();
                editorState.scene = iter.entity(entityIdx);
            });

        world.system("DrawHierarchy")
            .with<HierarchyPanel>()
            .kind<Phases::EditorUI>()
            .each([](flecs::entity entity, EditorPanel& panel, const PanelFlags& flags)
            {
                if (!panel.open) return;
                if (ImGui::Begin(panel.title.c_str(), &panel.open, flags.flags))
                    Editor::Panels::drawHierarchy(entity);
                ImGui::End();
            });

        world.system("DrawInspector")
            .with<InspectorPanel>()
            .kind<Phases::EditorUI>()
            .each([](flecs::entity entity, EditorPanel& panel, const PanelFlags& flags)
            {
                if (!panel.open) return;
                if (ImGui::Begin(panel.title.c_str(), &panel.open, flags.flags))
                    Editor::Panels::drawInspector(entity);
                ImGui::End();
            });

        world.system("DrawSceneView")
            .with<SceneViewPanel>()
            .kind<Phases::EditorUI>()
            .each([](flecs::entity entity, EditorPanel& panel)
            {
                flecs::world world = entity.world();
                auto& state = world.get_mut<EditorState>();
                auto& target = world.get_mut<RenderTarget>();

                target.enabled = panel.open;
                state.sceneViewHovered = state.sceneViewFocused = false;
                if (!panel.open) return;

                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.f, 0.f));
                bool visible = ImGui::Begin(panel.title.c_str(), &panel.open, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

                ImGui::PopStyleVar();

                if (visible)
                {
                    ImVec2 size = ImGui::GetContentRegionAvail();
                    ImVec2 scale = ImGui::GetIO().DisplayFramebufferScale;
                    target.requestedWidth = int(size.x * scale.x);
                    target.requestedHeight = int(size.y * scale.y);

                    if (target.colorTexture) // Flip Vertical: GL textures are bottom-up
                        ImGui::Image((ImTextureID)(intptr_t)target.colorTexture, size, ImVec2(0, 1), ImVec2(1, 0));

                    state.sceneViewHovered = ImGui::IsItemHovered();
                    state.sceneViewFocused = ImGui::IsWindowFocused();

                    if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) state.selected = {};
                }
                ImGui::End();
            });

        world.system("EditorShortcuts")
            .kind<Phases::EditorUI>()
            .run([](flecs::iter& it)
            {
                auto& state = it.world().get_mut<EditorState>();
                const ImGuiIO& io = ImGui::GetIO();
                if (io.WantTextInput) return;

                GLFWwindow* window = it.world().get<WindowHandle>().handle;
                if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
                    glfwSetWindowShouldClose(window, true);

                if (!state.selected || !state.selected.is_alive()) return;

                if (ImGui::IsKeyPressed(ImGuiKey_Delete, false) || ImGui::IsKeyPressed(ImGuiKey_Backspace, false))
                {
                    state.selected.destruct();
                    state.selected = {};
                }

                if (ImGui::IsKeyPressed(ImGuiKey_F2, false))
                    Editor::Panels::beginRename(state, state.selected);
            });

        world.system("ReadEditorInput")
            .kind(flecs::PostLoad)
            .run([](flecs::iter& it)
            {
                GLFWwindow* window = it.world().get<WindowHandle>().handle;
                auto& cameraInput = it.world().get_mut<EditorCamera>();

                cameraInput.positionInput = Vector2(0.f, 0.f);
                cameraInput.viewInput = Vector2(0.f, 0.f);
                cameraInput.y = 0;
                cameraInput.fovDelta = 0.f;

                const ImGuiIO& io = ImGui::GetIO();

                /** Camera Input */

                double mouseX;
                double mouseY;
                glfwGetCursorPos(window, &mouseX, &mouseY);
                Vector2 mouseInput = Vector2(mouseX, mouseY);

                const auto& state = it.world().get<EditorState>();
                bool rightMouseHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
                if (rightMouseHeld && (cameraInput.rotate || (state.sceneViewHovered || !io.WantCaptureMouse)))
                {
                    if (cameraInput.rotate) cameraInput.viewInput = mouseInput - cameraInput.lastViewInput;
                    cameraInput.rotate = true;
                }
                else cameraInput.rotate = false;

                cameraInput.lastViewInput = mouseInput;

                if (rightMouseHeld)
                {
                    cameraInput.moveFast = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

                    // forward, left, right, back local
                    Vector2 moveInput = Vector2(0.f, 0.f);
                    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                        moveInput.y += 1.f;
                    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
                        moveInput.y -= 1.f;
                    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
                        moveInput.x -= 1.f;
                    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                        moveInput.x += 1.f;

                    if (glm::length(moveInput) > 0.f) moveInput = glm::normalize(moveInput);

                    cameraInput.positionInput = moveInput;

                    // up and down local
                    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
                        cameraInput.y += 1.f;
                    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS)
                        cameraInput.y -= 1.f;

                    // change fov
                    if (glfwGetKey(window, GLFW_KEY_Z) == GLFW_PRESS)
                        cameraInput.fovDelta += 10.f;
                    if (glfwGetKey(window, GLFW_KEY_X) == GLFW_PRESS)
                        cameraInput.fovDelta -= 10.f;
                }

                /** ~End Camera Input */
            });

        world.system<LocalTransform, Camera, const EditorCamera>("MoveCamera")
            .kind(flecs::OnUpdate)
            .each([](flecs::iter& it, size_t entityIdx, LocalTransform& transform, Camera& camera, const EditorCamera& controller)
            {
                // rotate camera
                if (controller.rotate)
                {
                    camera.yaw += glm::radians(controller.viewInput.x * controller.lookSpeed);
                    camera.pitch += glm::radians(controller.viewInput.y * controller.lookSpeed);
                    camera.pitch = glm::clamp(camera.pitch, glm::radians(-89.f), glm::radians(89.f));

                    transform.rotation = glm::angleAxis(camera.yaw, Vector3(0.f, 1.f, 0.f))
                                        * glm::angleAxis(camera.pitch, Vector3(1.f, 0.f, 0.f));
                }

                // Moving camera
                Vector3 direction = transform.right() * controller.positionInput.x + transform.up() * controller.y + transform.forward() * controller.positionInput.y;
                //= transform.rotation * Vector3(cameraInput.positionInput.x, 0.f, cameraInput.positionInput.y);
                transform.position += direction * (controller.moveFast ? controller.fastMoveSpeed : controller.moveSpeed) * it.delta_time();

                // change camera FOV
                const auto& windowSize = it.world().get<WindowSize>();
                if (windowSize.height == 0) return;

                camera.fov = std::clamp(camera.fov + (controller.fovDelta * it.delta_time()), 20.f, 120.f);
            });
    }
}
