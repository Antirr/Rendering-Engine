#pragma once

#include <flecs.h>

namespace Core::ECS
{
    struct EditorState
    {
        flecs::entity scene;
        flecs::entity selected;
        flecs::entity renaming;
        char renameBuffer[128] = {};
        bool renameFocus = false;
        bool resetLayout = false;
        bool sceneViewHovered = false;
        bool sceneViewFocused = false;
    };
}
