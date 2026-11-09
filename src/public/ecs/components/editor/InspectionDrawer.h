#pragma once

#include "flecs.h"

namespace Core::ECS
{
    struct InspectorDrawer
    {
        void(*draw)(flecs::entity) = nullptr;
    };
}
