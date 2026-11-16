#include "ecs/modules/RenderModule.h"

#include <glad/glad.h>

#include "../../../public/ecs/components/window/WindowSize.h"
#include "ecs/components/ActiveCamera.h"
#include "ecs/components/Camera.h"
#include "ecs/components/WorldTransform.h"
#include "ecs/components/rendering/MeshRenderer.h"
#include "ecs/components/rendering/RenderResources.h"
#include "ecs/components/rendering/RenderSettings.h"
#include "ecs/components/rendering/RenderTarget.h"
#include "ecs/components/rendering/RenderView.h"
#include "ecs/components/rendering/SpriteRenderer.h"
#include "ecs/modules/TransformModule.h"
#include "ecs/modules/WindowModule.h"
#include "rendering/Material.h"
#include "rendering/Model.h"

namespace Core::ECS
{
    static void resizeTarget(RenderTarget& target, int width, int height)
    {
        if (!target.FBO)
        {
            glGenFramebuffers(1, &target.FBO);
            glGenTextures(1, &target.colorTexture);
            glGenRenderbuffers(1, &target.depthBuffer);
        }
        target.width = width;
        target.height = height;

        glBindTexture(GL_TEXTURE_2D, target.colorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glBindRenderbuffer(GL_RENDERBUFFER, target.depthBuffer);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, width, height);

        glBindFramebuffer(GL_FRAMEBUFFER, target.FBO);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target.colorTexture, 0);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, target.depthBuffer);
    }

    static void renderSize(const flecs::world& world, int& width, int& height)
    {
        const auto& target = world.get<RenderTarget>();
        if (target.enabled)
        {
            width = target.requestedWidth;
            height = target.requestedHeight;
        }
        else
        {
            const auto& windowSize = world.get<WindowSize>();
            width = windowSize.width;
            height = windowSize.height;
        }
        width = std::max(width, 1);
        height = std::max(height, 1);
    }

    RenderModule::RenderModule(flecs::world &world)
    {
        world.import<WindowModule>();
        world.import<TransformModule>();

        world.module<RenderModule>();

        glEnable(GL_DEPTH_TEST);
        glFrontFace(GL_CCW);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        glClearColor(0.2f, 0.2f, 0.2f, 1.0f);

        world.component<Camera>()
            .member("near", &Camera::near)
            .member("far", &Camera::far)
            .member("fov", &Camera::fov);
        world.component<MeshRenderer>();
        world.component<SpriteRenderer>()
            .member("doubleSided", &SpriteRenderer::doubleSided);
        world.component<RenderSettings>()
            .member("Wireframe", &RenderSettings::wireframe);

        world.set<RenderResources>({std::make_shared<Mesh>(Mesh::generateQuad())});
        world.set<RenderView>({});
        world.set<RenderTarget>({});
        world.set<RenderSettings>({});

        world.atfini([](flecs::world_t* world, void*)
        {
            const auto& target = flecs::world(world).get<RenderTarget>();
            if (target.FBO)
            {
                glDeleteFramebuffers(1, &target.FBO);
                glDeleteTextures(1, &target.colorTexture);
                glDeleteRenderbuffers(1, &target.depthBuffer);
            }
        });

        world.system<Camera, const WorldTransform>("CameraView")
            .kind(flecs::PreStore)
            .each([](flecs::iter& it, size_t entityIdx, Camera& camera, const WorldTransform& transform)
            {

                int width;
                int height;
                renderSize(it.world(), width, height);
                float aspect = float(width) / float(height);

                camera.viewMatrix = glm::inverse(transform.matrix);
                camera.projectionMatrix = glm::perspective(glm::radians(camera.fov), aspect, camera.near, camera.far);

                if (it.entity(entityIdx).has<ActiveCamera>())
                    it.world().set<RenderView>({camera.projectionMatrix * camera.viewMatrix, transform.position()});
            });

        world.system("BeginRender")
            .kind(flecs::PreStore)
            .run([](flecs::iter& it)
            {
                auto& target = it.world().get_mut<RenderTarget>();
                int width;
                int height;
                renderSize(it.world(), width, height);

                if (target.enabled)
                {
                    if (width != target.width || height != target.height) resizeTarget(target, width, height);
                    glBindFramebuffer(GL_FRAMEBUFFER, target.FBO);
                }
                else glBindFramebuffer(GL_FRAMEBUFFER, 0);

                glViewport(0, 0, width, height);
                glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                glPolygonMode(GL_FRONT_AND_BACK, it.world().get<RenderSettings>().wireframe ? GL_LINE : GL_FILL);
                glActiveTexture(GL_TEXTURE0);
            });

        world.system<const WorldTransform, const MeshRenderer>("RenderMeshes")
            .kind(flecs::OnStore)
            .each([](flecs::iter& it, size_t entityIdx, const WorldTransform& transform, const MeshRenderer& renderer)
            {
                if (!renderer.model || !renderer.material) return;

                const auto& view = it.world().get<RenderView>();
                renderer.material->bind(view.viewProjection, transform.matrix);
                renderer.model->render();
            });

        world.system<const WorldTransform, const SpriteRenderer>("RenderSprites")
            .kind(flecs::OnStore)
            .each([](flecs::iter& it, size_t entityIdx, const WorldTransform& transform, const SpriteRenderer& sprite)
            {
                if (!sprite.material) return;

                const auto& view = it.world().get<RenderView>();
                const auto& resources = it.world().get<RenderResources>();

                if (sprite.doubleSided) glDisable(GL_CULL_FACE);

                sprite.material->bind(view.viewProjection, transform.matrix);
                resources.quad->render();

                if (sprite.doubleSided) glEnable(GL_CULL_FACE);
            });

        world.system("EndRender")
            .kind(flecs::OnStore)
            .run([](flecs::iter& it)
            {
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
                glBindVertexArray(0);
                if (it.world().get<RenderTarget>().enabled)
                {
                    const auto& size = it.world().get<WindowSize>();
                    glBindFramebuffer(GL_FRAMEBUFFER, 0);
                    glViewport(0, 0, size.width, size.height);
                    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
                }
            });
    }
}
