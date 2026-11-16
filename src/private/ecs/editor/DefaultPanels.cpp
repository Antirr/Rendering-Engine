#include "../../../public/ecs/editor/DefaultPanels.h"

#include <glm/gtc/quaternion.hpp>

#include "imgui.h"
#include "../../../public/ecs/components/LocalTransform.h"
#include "../../../public/ecs/components/editor/EditorState.h"
#include "../../../public/ecs/components/editor/InspectionDrawer.h"
#include "core/Math.h"
#include "ecs/components/Camera.h"
#include "ecs/components/lighting/Light.h"
#include "ecs/editor/FieldDrawers.h"

namespace Core::ECS::Editor::Panels
{
    static bool beginPanel(EditorPanel& panel, ImGuiWindowFlags flags = 0)
    {
        return ImGui::Begin(panel.title.c_str(), &panel.open, flags);
    }

    static std::string uniqueName(flecs::entity parent, const std::string& base)
    {
        std::string name = base;
        for (int i = 1; parent.lookup(name.c_str()); i++)
        {
            name = base + " (" + std::to_string(i) + ")";
        }
        return name;
    }

    static void drawCreateMenu(flecs::world world, EditorState& state, flecs::entity parent)
    {
        flecs::entity created;
        std::string base;

        if (ImGui::MenuItem("Empty"))
        {
            created = world.entity()
                .add<LocalTransform>();

            base = "Entity";
        }
        if (ImGui::MenuItem("Camera"))
        {
            created = world.entity()
                .add<LocalTransform>()
                .set(Camera{});

            base = "Camera";
        }
        if (ImGui::BeginMenu("Light"))
        {
            if (ImGui::MenuItem("Directional"))
            {
                created = world.entity()
                    .add<LocalTransform>()
                    .set(Light { .type = LightType::Directional });

                base = "Directional Light";
            }
            if (ImGui::MenuItem("Point"))
            {
                created = world.entity()
                    .add<LocalTransform>()
                    .set(Light { .type = LightType::Point });

                base = "Point Light";
            }

            ImGui::EndMenu();
        }

        if (created)
        {
            created.child_of(parent).set_name(uniqueName(parent, base).c_str());
            state.selected = created;
        }
    }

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

        bool open = ImGui::TreeNodeEx((void*)entity.id(), flags, "%s", entity.name().c_str());

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) state.selected = entity;

        if (ImGui::BeginPopupContextItem())
        {
            state.selected = entity;
            if (ImGui::BeginMenu("Create Child"))
            {
                drawCreateMenu(entity.world(), state, entity);
                ImGui::EndMenu();
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Delete", "Del"))
            {
                entity.destruct();
                state.selected = {};
            }
            ImGui::EndPopup();
        }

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
        flecs::world world = panel.world();
        auto& state = world.get_mut<EditorState>();

        if (!state.scene || !state.scene.is_alive())
        {
            ImGui::TextDisabled("No Scene");
            return;
        }

        if (ImGui::Button("+")) ImGui::OpenPopup("##Create");
        if (ImGui::BeginPopup("##Create"))
        {
            drawCreateMenu(world, state, state.scene);
            ImGui::EndPopup();
        }
        ImGui::Separator();

        ImGui::BeginChild("##Tree");
        state.scene.children([&](flecs::entity child)
        {
            drawEntityNode(child, state);
        });

        if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            state.selected = {};

        if (ImGui::BeginPopupContextWindow("##EmptyCtx", ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems))
        {
            drawCreateMenu(world, state, state.scene);
            ImGui::EndPopup();
        }
        ImGui::EndChild();
    }

    void drawInspector(flecs::entity panel)
    {
        flecs::world world = panel.world();
        auto& state = panel.world().get_mut<EditorState>();
        if (!state.selected || !state.selected.is_alive()) return;

        ImGui::Text("%s", state.selected.name().c_str());
        ImGui::Separator();

        state.selected.each([&](flecs::id id)
        {
            if (id.is_pair()) return;

            flecs::entity component = id.entity();
            if (!ImGui::CollapsingHeader(component.name().c_str(), ImGuiTreeNodeFlags_DefaultOpen)) return;

            ImGui::PushID(reinterpret_cast<void*>(component.id()));

            if (const auto* custom = component.try_get<InspectorDrawer>(); custom && custom->draw) custom->draw(state.selected);
            else if (component.has<flecs::Struct>())
            {
                void* data = ecs_get_mut_id(world, state.selected, id);
                if (drawStruct(world, component, data)) ecs_modified_id(world, state.selected, id);
            }
            else ImGui::TextDisabled("No fields");

            ImGui::PopID();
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
