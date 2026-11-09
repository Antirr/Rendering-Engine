#include "../../public/ecs/DefaultPanels.h"

#include <glm/gtc/quaternion.hpp>

#include "imgui.h"
#include "../../public/ecs/components/LocalTransform.h"
#include "../../public/ecs/components/editor/EditorState.h"
#include "../../public/ecs/components/editor/InspectionDrawer.h"
#include "core/Math.h"

namespace Core::ECS::Editor::Panels
{
    static void drawEntityNode(flecs::entity entity, EditorState& state)
    {
        bool hasChildren = false;
        entity.children([&](flecs::entity)
        {
            hasChildren = true;
        });

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf;
        if (entity == state.selected) flags |= ImGuiTreeNodeFlags_Selected;

        bool open = ImGui::TreeNodeEx((void*)(uintptr_t)entity.id(), flags, "%s", entity.name().c_str());

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) state.selected = entity;

        if (open)
        {
            entity.children([&](flecs::entity child)
            {
                drawEntityNode(child, state);
            });
            ImGui::TreePop();
        }
    }

    void drawHierarchy(flecs::entity panel)
    {
        auto& state = panel.world().get_mut<EditorState>();

        if (!state.scene)
        {
            ImGui::TextDisabled("No Scene");
            return;
        }

        auto root = state.scene;
        if (!root || !root.is_alive())
        {
            ImGui::TextDisabled("No scene loaded");
            return;
        }

        root.children([&](flecs::entity child)
        {
            drawEntityNode(child, state);
        });
    }

    void drawInspector(flecs::entity panel)
    {
        auto& state = panel.world().get_mut<EditorState>();
        if (!state.selected || !state.selected.is_alive())
        {
            return;
        }

        ImGui::Text("%s", state.selected.name().c_str());
        ImGui::Separator();

        state.selected.each([&](flecs::id id)
        {
            if (id.is_pair()) return;

            flecs::entity component = id.entity();
            const auto* drawer = component.try_get<InspectorDrawer>();

            if (!drawer)
            {
                ImGui::TextDisabled("%s", component.name().c_str());
                return;
            }

            if (ImGui::CollapsingHeader(component.name().c_str(), ImGuiTreeNodeFlags_DefaultOpen)){}
                switch (drawer->inspectorType)
                {
                    case InspectorDrawer::Transform:
                        drawTransform(state.selected);
                        break;
                    case InspectorDrawer::Mesh:
                        break;
                    case InspectorDrawer::Sprite:
                        break;
                    case InspectorDrawer::Camera:
                        break;
                    default: ;
                }
        });

        if (state.selected && !state.selected.is_alive()) state.selected = {};
    }

    void Panels::drawTransform(flecs::entity targetEntity)
    {
        auto& transform = targetEntity.get_mut<LocalTransform>();
        ImGui::DragFloat3("Position", &transform.position.x, 1.f);

        static flecs::entity entity;
        static Quaternion rotation;
        static Vector3 euler;

        if (entity != targetEntity || rotation != transform.rotation)
        {
            entity = targetEntity;
            euler = glm::degrees(glm::eulerAngles(transform.rotation));
            euler += Vector3(0.f, 0.f, 0.f); // makes y 0 show up as positive
        }

        if (ImGui::DragFloat3("Rotation", &euler.x, 1.f))
        {
            euler = Vector3(Math::wrapAngle(euler.x), Math::wrapAngle(euler.y), Math::wrapAngle(euler.z));
            transform.rotation = Quaternion(glm::radians(euler));
        }

        rotation = transform.rotation;

        ImGui::DragFloat3("Scale", &transform.scale.x, 0.1f);
    }
}
