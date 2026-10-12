#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct EditorState
    {
        flecs::entity scene;
        flecs::entity selected;
    };
}
