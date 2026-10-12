#include "ecs/modules/PhasesModule.h"

#include "ecs/Phases.h"

namespace Core::ECS
{
    PhasesModule::PhasesModule(flecs::world &world)
    {
        world.module<PhasesModule>();

        world.component<Phases::EditorUI>().add(flecs::Phase).depends_on(flecs::OnStore);
        world.component<Phases::OpenGLRender>().add(flecs::Phase).depends_on(world.component<Phases::EditorUI>());
    }
}
