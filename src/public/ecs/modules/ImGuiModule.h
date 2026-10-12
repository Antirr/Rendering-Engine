#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct ImGuiModule
    {
        ImGuiModule(flecs::world& world);
    };
}
