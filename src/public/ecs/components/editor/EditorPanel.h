#pragma once

#include <string>

namespace Core::ECS
{
    enum PanelType
    {
        Hierarchy,
        Inspector,
    };

    struct EditorPanel
    {
        std::string title;
        PanelType panelType = Hierarchy;
        bool open = true;
    };
}
