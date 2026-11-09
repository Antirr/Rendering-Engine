#include "ecs/modules/TransformModule.h"

#include <glm/gtc/quaternion.hpp>

#include "ecs/components/LocalTransform.h"
#include "ecs/components/WorldTransform.h"

namespace Core::ECS
{
    inline void setWorldPosition(flecs::entity entity, const Vector3& worldPosition) {
        Vector3 local = worldPosition;
        if (auto parent = entity.parent(); parent && parent.has<WorldTransform>())
            local = Vector3(glm::inverse(parent.get<WorldTransform>().matrix) * Vector4(worldPosition, 1.f));

        entity.get_mut<LocalTransform>().position = local;
    }

    TransformModule::TransformModule(flecs::world &world)
    {
        world.module<TransformModule>();

        world.component<WorldTransform>();
        world.component<LocalTransform>().add(flecs::With, world.component<WorldTransform>());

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
