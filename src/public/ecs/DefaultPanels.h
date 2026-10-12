#pragma once

#include <flecs.h>

namespace Core::ECS::Editor::Panels
{
    void drawHierarchy(flecs::entity panelEntity);
    void drawInspector(flecs::entity panelEntity);

    void drawTransform(flecs::entity targetEntity);
}
