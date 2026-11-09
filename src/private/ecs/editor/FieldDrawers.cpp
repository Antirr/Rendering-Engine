
#include "ecs/editor/FieldDrawers.h"

#include <unordered_map>
#include "imgui.h"
#include "core/Math.h"
#include "ecs/components/lighting/Light.h"

namespace Core::ECS::Editor
{
    static std::unordered_map<flecs::entity_t, FieldDrawer>& fieldDrawers()
    {
        static std::unordered_map<flecs::entity_t, FieldDrawer> drawers;
        return drawers;
    }

    void registerFieldDrawer(flecs::entity_t type, FieldDrawer drawer)
    {
        fieldDrawers()[type] = drawer;
    }

    void registerDefaultFieldDrawers(flecs::world &world)
    {
        registerFieldDrawer<Vector3>(world, [](const char* label, void* value)
        {
            return ImGui::DragFloat3(label, &static_cast<Vector3*>(value)->x, 0.05f);
        });

        registerFieldDrawer<Vector4>(world, [](const char* label, void* value)
        {
            return ImGui::DragFloat4(label, &static_cast<Vector4*>(value)->x, 0.05f);
        });

        registerFieldDrawer<Color>(world, [](const char* label, void* value)
        {
            return ImGui::ColorEdit4(label, &static_cast<Color*>(value)->r);
        });

        registerFieldDrawer<LightType>(world, [](const char* label, void* value)
        {
            static const char* names[] = { "Directional", "Point", "Spot" };
            auto& type = *static_cast<LightType*>(value);
            int index = int(type);
            if (!ImGui::Combo(label, &index, names, IM_ARRAYSIZE(names))) return false;
            type = LightType(index);
            return true;
        });
    }

    static bool drawField(flecs::world world, const char* label, flecs::entity_t type, void* field)
    {
        if (auto it = fieldDrawers().find(type); it != fieldDrawers().end())
            return it->second(label, field);

        if (type == flecs::F32) return ImGui::DragFloat(label, static_cast<float*>(field), 0.05f);
        if (type == flecs::I32) return ImGui::DragInt(label, static_cast<int*>(field), 0.05f);
        if (type == flecs::Bool) return ImGui::Checkbox(label, static_cast<bool*>(field));

        bool changed = false;
        if (ImGui::TreeNode(label))
        {
            changed = drawStruct(world, type, field);
            ImGui::TreePop();
        }
        return changed;
    }

    bool drawStruct(flecs::world world, flecs::entity_t type, void *data)
    {
        const auto* info = flecs::entity(world, type).try_get<flecs::Struct>();
        if (!info) return false;

        bool changed = false;
        const auto* members = ecs_vec_first_t(&info->members, ecs_member_t);
        for (int i = 0; i < ecs_vec_count(&info->members); i++)
        {
            void* field = static_cast<char*>(data) + members[i].offset;
            changed |= drawField(world, members[i].name, members[i].type, field);
        }
        return changed;
    }
}
