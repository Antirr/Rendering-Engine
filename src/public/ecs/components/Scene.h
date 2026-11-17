#pragma once

#include <string>

namespace Core::ECS
{
    struct SceneList
    {
        std::vector<std::string> names;
        int current = -1;
        int requested = -1;
    };

    struct Scene
    {
        std::string name;
    };
}
