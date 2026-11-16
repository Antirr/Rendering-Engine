#include "../../../public/ecs/modules/LightingModule.h"

#include <glad/glad.h>
#include <algorithm>

#include "../../../public/ecs/modules/PhasesModule.h"
#include "../../../public/ecs/modules/RenderModule.h"
#include "../../../public/ecs/modules/TransformModule.h"
#include "ecs/components/WorldTransform.h"
#include "ecs/components/lighting/Light.h"
#include "ecs/components/rendering/RenderView.h"

namespace Core::ECS
{
    struct GpuLight
    {
        Vector4 position;
        Vector4 direction;
        Vector4 color;
        Vector4 spot;
        Vector4 attenuation;
    };

    struct GpuLightBlock
    {
        GpuLight lights[MaxLights];
        Vector4 cameraPosition;
        Vector4 ambient;
        glm::ivec4 lightCount;
    };
    static_assert(sizeof(GpuLight) == 80);
    static_assert(sizeof(GpuLightBlock) == MaxLights * 80 + 48);

    struct LightingResources
    {
        GLuint ubo = 0;
    };

    LightingModule::LightingModule(flecs::world &world)
    {
        world.import<TransformModule>();
        world.import<RenderModule>();

        world.module<LightingModule>();

        world.component<LightType>();

        world.component<Light>()
            .member("type", &Light::type)
            .member("color", &Light::color)
            .member("intensity", &Light::intensity)
            .member("range", &Light::range)
            .member("innerAngle", &Light::innerAngle)
            .member("outerAngle", &Light::outerAngle)
            .member("constant", &Light::constant)
            .member("linear", &Light::linear)
            .member("quadratic", &Light::quadratic);

        // OpenGL buffer
        GLuint ubo = 0;
        glGenBuffers(1, &ubo);
        glBindBuffer(GL_UNIFORM_BUFFER, ubo);
        glBufferData(GL_UNIFORM_BUFFER, sizeof(GpuLightBlock), nullptr, GL_DYNAMIC_DRAW);
        glBindBufferBase(GL_UNIFORM_BUFFER, LightBlockBinding, ubo);
        glBindBuffer(GL_UNIFORM_BUFFER, 0);

        world.set<LightingResources>({ubo});
        world.set<AmbientLight>({});

        // Before CameraView and RenderMeshes
        world.system<const Light, const WorldTransform>("UploadLights")
            .kind(flecs::PreStore)
            .run([](flecs::iter& it)
            {
                GpuLightBlock block{};
                int count = 0;

                while (it.next())
                {
                    auto lights = it.field<const Light>(0);
                    auto transforms = it.field<const WorldTransform>(1);

                    for (auto i : it)
                    {
                        if (count >= MaxLights) continue;

                        const Light& light = lights[i];
                        const WorldTransform& transform = transforms[i];
                        const float outerAngle = std::max(light.outerAngle, light.innerAngle); // define outerAngle always bigger then innerAngle

                        block.lights[count++] =
                        {
                            Vector4(transform.position(), float(light.type)),
                            Vector4(transform.forward(), light.range),
                            Vector4(Vector3(light.color), light.intensity),
                            Vector4(glm::cos(glm::radians(light.innerAngle)),
                                glm::cos(glm::radians(outerAngle)), 0.f, 0.f),
                            Vector4(light.constant, light.linear, light.quadratic, 0.f)
                        };
                    }
                }

                const auto& view = it.world().get<RenderView>();
                const auto& ambient = it.world().get<AmbientLight>();
                block.cameraPosition = Vector4(view.cameraPosition, 1.f);
                block.ambient = Vector4(Vector3(ambient.color) * ambient.intensity, 1.f);
                block.lightCount.x = count;

                const auto& res = it.world().get<LightingResources>();
                glBindBuffer(GL_UNIFORM_BUFFER, res.ubo);
                glBufferSubData(GL_UNIFORM_BUFFER, 0, sizeof(block), &block);
                glBindBuffer(GL_UNIFORM_BUFFER, 0);
            });
    }
}
