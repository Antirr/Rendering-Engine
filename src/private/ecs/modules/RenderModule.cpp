#include "ecs/modules/RenderModule.h"

#include <glad/glad.h>

#include "../../../public/ecs/components/window/WindowSize.h"
#include "ecs/components/ActiveCamera.h"
#include "ecs/components/Camera.h"
#include "ecs/components/WorldTransform.h"
#include "ecs/components/rendering/MeshRenderer.h"
#include "ecs/components/rendering/RenderResources.h"
#include "ecs/components/rendering/RenderView.h"
#include "ecs/components/rendering/SpriteRenderer.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"
#include "rendering/Material.h"
#include "rendering/Model.h"

namespace Core::ECS
{
    RenderModule::RenderModule(flecs::world &world)
    {
        world.import<WindowModule>();
        world.import<TransformModule>();

        world.module<RenderModule>();

        world.component<Camera>();
        world.component<MeshRenderer>();
        world.component<SpriteRenderer>();

        world.set<RenderResources>({std::make_shared<Mesh>(Mesh::generateQuad())});
        world.set<RenderView>({});

        world.system<Camera, const WorldTransform>("CameraView")
            .kind(flecs::PreStore)
            .each([](flecs::iter& it, size_t entityIdx, Camera& camera, const WorldTransform& worldMatrix)
            {
                const auto& windowSize = it.world().get<WindowSize>();
                if (windowSize.height == 0) return;

                float aspect = float(windowSize.width) / float(windowSize.height);

                camera.viewMatrix = glm::inverse(worldMatrix.worldMatrix);
                camera.projectionMatrix = glm::perspective(glm::radians(camera.fov), aspect, camera.near, camera.far);

                if (it.entity(entityIdx).has<ActiveCamera>())
                    it.world().set<RenderView>({camera.projectionMatrix * camera.viewMatrix});
            });

        world.system("BeginRender")
            .kind(flecs::PreStore)
            .run([](flecs::iter& it)
            {
                const auto& size = it.world().get<WindowSize>();
                glViewport(0, 0, size.width, size.height);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                glActiveTexture(GL_TEXTURE0);
            });

        world.system<const WorldTransform, const MeshRenderer>("RenderMeshes")
            .kind(flecs::OnStore)
            .each([](flecs::iter& it, size_t entityIdx, const WorldTransform& worldMatrix, const MeshRenderer& renderer)
            {
                if (!renderer.model || !renderer.material) return;

                const auto& view = it.world().get<RenderView>();
                renderer.material->bind(view.viewProjection * worldMatrix.worldMatrix);
                renderer.model->render();
            });

        world.system<const WorldTransform, const SpriteRenderer>("RenderSprites")
            .kind(flecs::OnStore)
            .each([](flecs::iter& it, size_t entityIdx, const WorldTransform& worldMatrix, const SpriteRenderer& sprite)
            {
                if (!sprite.material) return;

                const auto& view = it.world().get<RenderView>();
                const auto& resources = it.world().get<RenderResources>();

                sprite.material->bind(view.viewProjection * worldMatrix.worldMatrix);
                resources.quad->render();
            });

        world.system("EndRender")
            .kind(flecs::OnStore)
            .run([](flecs::iter& it)
            {
                glBindVertexArray(0);
            });
    }
}
