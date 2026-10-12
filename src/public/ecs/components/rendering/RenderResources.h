#pragma once

#include <memory>

namespace Core
{
    class Mesh;
}

namespace Core::ECS
{
    struct RenderResources
    {
        std::shared_ptr<Mesh> quad;
    };
}
