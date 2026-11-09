#pragma once

#include "flecs.h"

namespace Core::ECS::Editor
{
    using FieldDrawer = bool(*)(const char* label, void* value);

    void registerFieldDrawer(flecs::entity_t type, FieldDrawer drawer);
    void registerDefaultFieldDrawers(flecs::world& world);
    bool drawStruct(flecs::world world, flecs::entity_t type, void* data);

    template<typename T>
    void registerFieldDrawer(flecs::world& world, FieldDrawer drawer)
    {
        registerFieldDrawer(world.id<T>(), drawer);
    }
}
