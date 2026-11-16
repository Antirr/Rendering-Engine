#pragma once

#include <string>

#include "core/Types.h"

namespace Core::ECS
{
    enum DockSlot : uint8 { None, Left, Right, Center };

    struct EditorPanel
    {
        std::string title;
        DockSlot dockSlot = DockSlot::None;
        bool open = true;
    };

    struct HierarchyPanel {};
    struct InspectorPanel {};
    struct SceneViewPanel {};
}
