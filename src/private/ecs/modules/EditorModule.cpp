#include "ecs/modules/EditorModule.h"

#include <algorithm>
#include <GLFW/glfw3.h>
#include <glm/gtc/quaternion.hpp>

#include "imgui.h"
#include "ecs/Phases.h"
#include "ecs/components/Camera.h"
#include "ecs/components/Transform.h"
#include "ecs/components/editor/EditorCamera.h"
#include "ecs/components/editor/EditorOnly.h"
#include "ecs/components/editor/EditorState.h"
#include "ecs/components/window/WindowHandle.h"
#include "ecs/components/window/WindowSize.h"
#include "ecs/modules/PhasesModule.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"

namespace Core::ECS
{
    struct TestPanel {};

    EditorModule::EditorModule(flecs::world &world)
    {
        world.import<PhasesModule>();
        world.import<WindowModule>();
        world.import<TransformModule>();

        world.module<EditorModule>();

        world.component<EditorCamera>().add(flecs::Singleton);

        world.set<EditorState>({});
        world.set<EditorCamera>({});

        auto editor = world.entity("editor").add<EditorOnly>();

        auto panelBase = world.prefab("PanelBase");

        auto imGuiPrefab = world.prefab("ImguiPrefab")
            .is_a(panelBase)
            .add<TestPanel>();

        world.entity("Test_IMGui")
            .child_of(editor)
            .is_a(imGuiPrefab)
            .add<EditorOnly>();

        world.system("DrawBars")
            .kind<Phases::EditorUI>()
            .with<TestPanel>()
            .each([](flecs::entity entity)
            {
                ImGui::Begin(entity.name().c_str());
                ImGui::Text("Hello :)");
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

                cameraInput.moveFast = glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS;

                //if (ImGui::GetIO().WantCaptureKeyboard) return;

                /** Camera Input */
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

                //if (ImGui::GetIO().WantCaptureMouse) return;

                double mouseX;
                double mouseY;
                glfwGetCursorPos(window, &mouseX, &mouseY);
                Vector2 mouseInput = Vector2(mouseX, mouseY);

                if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS)
                {
                    if (cameraInput.rotate) cameraInput.viewInput = mouseInput - cameraInput.lastViewInput;
                    cameraInput.rotate = true;
                }
                else cameraInput.rotate = false;

                cameraInput.lastViewInput = mouseInput;
                /** ~End Camera Input */
            });

        world.system<Transform, Camera, const EditorCamera>("MoveCamera")
            .kind(flecs::OnUpdate)
            .each([](flecs::iter& it, size_t entityIdx, Transform& transform, Camera& camera, const EditorCamera& controller)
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
