#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct TransformModule
    {
        TransformModule(flecs::world& world);
    };
}
