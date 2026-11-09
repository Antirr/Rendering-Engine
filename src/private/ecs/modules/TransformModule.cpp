#include "ecs/modules/TransformModule.h"

#include <glm/gtc/quaternion.hpp>

#include "ecs/components/LocalTransform.h"
#include "ecs/components/WorldTransform.h"

namespace Core::ECS
{
    inline void setWorldPosition(flecs::entity entity, const Vector3& worldPosition)
    {
        Vector3 local = worldPosition;
        if (auto parent = entity.parent(); parent && parent.has<WorldTransform>())
            local = Vector3(glm::inverse(parent.get<WorldTransform>().matrix) * Vector4(worldPosition, 1.f));

        entity.get_mut<LocalTransform>().position = local;
    }

    inline void registerMathTypes(flecs::world& world)
    {
        world.component<Vector2>("Vector2")
            .member<float>("x")
            .member<float>("y");
        world.component<Vector3>("Vector3")
            .member<float>("x")
            .member<float>("y")
            .member<float>("z");
        world.component<Vector4>("Vector4")
            .member<float>("x")
            .member<float>("y")
            .member<float>("z")
            .member<float>("w");
        world.component<Quaternion>("Quaternion")
            .member<float>("x")
            .member<float>("y")
            .member<float>("z")
            .member<float>("w");
        world.component<Color>("Color")
            .member<float>("r")
            .member<float>("g")
            .member<float>("b")
            .member<float>("a");
    }

    TransformModule::TransformModule(flecs::world &world)
    {
        registerMathTypes(world);
        world.module<TransformModule>();

        world.component<WorldTransform>();
        world.component<LocalTransform>()
            .member("position", &LocalTransform::position)
            .member("rotation", &LocalTransform::rotation)
            .member("scale", &LocalTransform::scale)
            .add(flecs::With, world.component<WorldTransform>());

        world.system<const LocalTransform, const WorldTransform*, WorldTransform>("WorldMatrix")
            .term_at(1).parent().cascade()
            .kind(flecs::PostUpdate)
            .each([](const LocalTransform& local, const WorldTransform* parent, WorldTransform& transform)
            {
                Matrix4 localMatrix = glm::translate(Matrix4(1.f), local.position)
                                * glm::mat4_cast(local.rotation)
                                * glm::scale(Matrix4(1.f), local.scale);

                transform.matrix = parent ? parent->matrix * localMatrix : localMatrix;
            });
    }
}
