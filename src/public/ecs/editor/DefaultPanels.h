#pragma once

#include <flecs.h>

#include "imgui.h"
#include "ecs/components/editor/EditorPanel.h"

namespace Core::ECS::Editor::Panels
{
    void drawHierarchy(flecs::entity panelEntity);
    void drawInspector(flecs::entity panelEntity);

    void drawTransform(flecs::entity targetEntity);
}
