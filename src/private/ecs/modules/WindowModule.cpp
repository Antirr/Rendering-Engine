#include "ecs/modules/WindowModule.h"

#include <GLFW/glfw3.h>

#include "ecs/components/window/WindowHandle.h"
#include "ecs/components/window/WindowSize.h"

namespace Core::ECS
{
    WindowModule::WindowModule(flecs::world &world)
    {
        world.module<WindowModule>();

        world.set<WindowSize>({});

        world.system("UpdateWindowSize")
            .kind(flecs::OnLoad)
            .run([](flecs::iter& it)
            {
                GLFWwindow* window = it.world().get<WindowHandle>().handle;
                auto& size = it.world().get_mut<WindowSize>();
                glfwGetFramebufferSize(window, &size.width, &size.height);
            });
    }
}
