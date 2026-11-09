#include "ecs/modules/EditorModule.h"

#include <algorithm>
#include <GLFW/glfw3.h>
#include <glm/gtc/quaternion.hpp>

#include "imgui.h"
#include "imgui_internal.h"
#include "ecs/editor/DefaultPanels.h"
#include "ecs/Phases.h"
#include "ecs/components/Camera.h"
#include "ecs/components/Scene.h"
#include "ecs/components/LocalTransform.h"
#include "ecs/components/editor/EditorCamera.h"
#include "ecs/components/editor/EditorOnly.h"
#include "ecs/components/editor/EditorPanel.h"
#include "ecs/components/editor/EditorPanelFlags.h"
#include "ecs/components/editor/EditorState.h"
#include "ecs/components/editor/InspectionDrawer.h"
#include "ecs/components/window/WindowHandle.h"
#include "ecs/components/window/WindowSize.h"
#include "ecs/editor/FieldDrawers.h"
#include "ecs/modules/ImGuiModule.h"
#include "ecs/modules/PhasesModule.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"

namespace Core::ECS
{
    EditorModule::EditorModule(flecs::world &world)
    {
        world.import<PhasesModule>();
        world.import<WindowModule>();
        world.import<ImGuiModule>();
        world.import<TransformModule>();

        world.module<EditorModule>();

        world.component<EditorCamera>().add(flecs::Singleton);
        world.component<EditorPanel>();
        world.component<InspectorDrawer>();

        world.set<EditorState>({});
        world.set<EditorCamera>({});

        world.component<LocalTransform>().set(InspectorDrawer{ Editor::Panels::drawTransform });

        Editor::registerDefaultFieldDrawers(world);

        auto editor = world.entity("editor").add<EditorOnly>();

        auto panelBase = world.prefab("PanelBase")
            .set(EditorPanel{})
            .set(PanelFlags{ImGuiWindowFlags_NoCollapse});

        auto hierarchyPrefab = world.prefab("HierarchyPanel")
            .is_a(panelBase)
            .set(EditorPanel{"Hierarchy"});

        auto inspectorPrefab = world.prefab("InspectorPanel")
            .is_a(panelBase)
            .set(EditorPanel{"Inspector"});

        world.entity("Hierarchy")
            .child_of(editor)
            .is_a(hierarchyPrefab)
            .add<EditorOnly>();

        world.entity("Inspector")
            .child_of(editor)
            .is_a(inspectorPrefab)
            .set(EditorPanel{"Inspector", PanelType::Inspector})
            .add<EditorOnly>();

        world.system<const Scene>("UpdateScene")
            .kind(flecs::OnLoad)
            .each([](flecs::iter& iter, size_t entityIdx, const Scene& loadedScene)
            {
                auto& editorState = iter.world().get_mut<EditorState>();
                editorState.scene = iter.entity(entityIdx);
            });

        world.system<EditorPanel, const PanelFlags>("DrawPanels")
            .kind<Phases::EditorUI>()
            .each([](flecs::entity entity, EditorPanel& panel, const PanelFlags& flags)
            {
                if (!panel.open) return;

                if (ImGui::Begin(panel.title.c_str(), &panel.open, flags.flags))
                {
                    switch (panel.panelType) {
                        case Hierarchy:
                            Editor::Panels::drawHierarchy(entity);
                            break;
                        case Inspector:
                            Editor::Panels::drawInspector(entity);
                            break;
                        default:;
                    }
                }

                ImGui::End();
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

                if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
                    glfwSetWindowShouldClose(window, true);

                const ImGuiIO& io = ImGui::GetIO();

                /** Camera Input */

                double mouseX;
                double mouseY;
                glfwGetCursorPos(window, &mouseX, &mouseY);
                Vector2 mouseInput = Vector2(mouseX, mouseY);

                bool rightMouseHeld = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
                if (rightMouseHeld && (cameraInput.rotate || !io.WantCaptureMouse))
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
