#pragma once

#include <flecs.h>

#include "imgui.h"
#include "ecs/components/editor/EditorPanel.h"

namespace Core::ECS {
    struct EditorState;
}

namespace Core::ECS::Editor::Panels
{
    void drawHierarchy(flecs::entity panelEntity);
    void drawInspector(flecs::entity panelEntity);

    void beginRename(EditorState& state, flecs::entity entity);
    void drawTransform(flecs::entity targetEntity);
}
