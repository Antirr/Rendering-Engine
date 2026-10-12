#pragma once

#include <memory>

namespace Core
{
    class Model;
    class Material;
}

namespace Core::ECS
{
    struct MeshRenderer
    {
        std::shared_ptr<Model> model;
        std::shared_ptr<Material> material;
    };
}
