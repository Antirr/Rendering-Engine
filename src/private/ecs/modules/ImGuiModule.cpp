#include "ecs/modules/ImGuiModule.h"

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <GLFW/glfw3.h>

#include "ecs/Phases.h"
#include "../../../public/ecs/components/window/WindowHandle.h"
#include "ecs/modules/PhasesModule.h"
#include "ecs/modules/WindowModule.h"

namespace Core::ECS
{
    ImGuiModule::ImGuiModule(flecs::world &world)
    {
        world.import<PhasesModule>();
        world.import<WindowModule>();

        world.module<ImGuiModule>();

        GLFWwindow* window = world.get<WindowHandle>().handle;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        float scaleX;
        float scaleY;
        glfwGetWindowContentScale(window, &scaleX, &scaleY);

        ImGuiIO &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        //Setup platforms
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init("#version 400");

        world.atfini([](flecs::world_t*, void*)
        {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();
        });

        world.system("BeginUI")
            .kind(flecs::OnLoad)
            .run([](flecs::iter& it)
            {
                ImGui_ImplOpenGL3_NewFrame();
                ImGui_ImplGlfw_NewFrame();
                ImGui::NewFrame();
            });

        world.system("EndUI")
            .kind<Phases::OpenGLRender>()
            .run([](flecs::iter& it)
            {
                ImGui::Render();
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            });
    }
}
