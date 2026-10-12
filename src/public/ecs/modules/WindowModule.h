#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct WindowModule
    {
        WindowModule(flecs::world& world);
    };
}
