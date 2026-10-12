#include "ecs/modules/TransformModule.h"

#include <glm/gtc/quaternion.hpp>

#include "ecs/components/Transform.h"
#include "ecs/components/WorldTransform.h"

namespace Core::ECS
{
    TransformModule::TransformModule(flecs::world &world)
    {
        world.module<TransformModule>();

        world.component<WorldTransform>();
        world.component<Transform>().add(flecs::With, world.component<WorldTransform>());

        world.system<const Transform, const WorldTransform*, WorldTransform>("WorldMatrix")
            .term_at(1).parent().cascade()
            .kind(flecs::PostUpdate)
            .each([](const Transform& transform, const WorldTransform* parentMatrix, WorldTransform& out)
            {
                Matrix4 local = glm::translate(glm::mat4(1.f), transform.position)
                                * glm::mat4_cast(transform.rotation)
                                * glm::scale(glm::mat4(1.f), transform.scale);

                out.worldMatrix = parentMatrix ? parentMatrix->worldMatrix * local : local;
            });
    }
}
