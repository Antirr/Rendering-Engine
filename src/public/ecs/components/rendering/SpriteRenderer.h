#pragma once

#include <memory>

namespace Core
{
    class Material;
}

namespace Core::ECS
{
    struct SpriteRenderer
    {
        std::shared_ptr<Material> material;
        bool doubleSided = false;
    };
}
