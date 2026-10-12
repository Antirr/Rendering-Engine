#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct EditorModule
    {
        EditorModule(flecs::world& world);
    };
}
