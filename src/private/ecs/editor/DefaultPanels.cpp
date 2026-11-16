#include "../../../public/ecs/editor/DefaultPanels.h"

#include <glm/gtc/quaternion.hpp>

#include "imgui_internal.h"
#include <cstdio>
#include "../../../public/ecs/components/LocalTransform.h"
#include "../../../public/ecs/components/editor/EditorState.h"
#include "../../../public/ecs/components/editor/InspectionDrawer.h"
#include "core/Math.h"
#include "ecs/components/Camera.h"
#include "ecs/components/editor/EditorOnly.h"
#include "ecs/components/lighting/Light.h"
#include "ecs/editor/FieldDrawers.h"

namespace Core::ECS::Editor::Panels
{
    static constexpr const char* EntityPayload = "HIERARCHY_ENTITY";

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

    static bool isSelfOrDescendant(flecs::entity entity, flecs::entity ancestor)
    {
        for (auto parent = entity; parent; parent = parent.parent())
        {
            if (parent == ancestor) return true;
        }
        return false;
    }

    static void reparent(flecs::entity entity, flecs::entity newParent)
    {
        if (!entity.is_alive() || entity.parent() == newParent) return;
        if (isSelfOrDescendant(newParent, entity)) return;

        std::string name = entity.name().c_str();
        std::string unique = uniqueName(newParent, name);
        if (unique != name) entity.set_name(unique.c_str());
        entity.child_of(newParent);
    }

    void beginRename(EditorState& state, flecs::entity entity)
    {
        state.renaming = entity;
        state.renameFocus = true;
        std::snprintf(state.renameBuffer, sizeof(state.renameBuffer), "%s", entity.name().c_str());
    }

    static void commitRename(EditorState& state)
    {
        flecs::entity entity = state.renaming;
        state.renaming = {};
        if (!entity.is_alive() || state.renameBuffer[0] == '\0') return;

        std::string name = state.renameBuffer;
        if (name == entity.name().c_str()) return;
        entity.set_name(uniqueName(entity.parent(), name).c_str());
    }

    static void acceptEntityDrop(flecs::world world, flecs::entity newParent)
    {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload(EntityPayload))
        {
            flecs::entity dragged(world, *static_cast<const flecs::entity_t*>(payload->Data));
            reparent(dragged, newParent);
        }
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
        flecs::world world = entity.world();

        bool hasChildren = false;
        entity.children([&](flecs::entity)
        {
            hasChildren = true;
        });

        const bool renaming = entity == state.renaming;

        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;
        if (!hasChildren) flags |= ImGuiTreeNodeFlags_Leaf;
        if (entity == state.selected) flags |= ImGuiTreeNodeFlags_Selected;

        bool open = ImGui::TreeNodeEx((void*)entity.id(), flags, "%s", renaming ? "" : entity.name().c_str());

        if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) state.selected = entity;
        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && !ImGui::IsItemToggledOpen())
            beginRename(state, entity);

        if (ImGui::BeginDragDropSource())
        {
            flecs::entity_t entityId = entity.id();
            ImGui::SetDragDropPayload(EntityPayload, &entityId, sizeof(entityId));
            ImGui::Text("%s", entity.name().c_str());
            ImGui::EndDragDropSource();
        }

        if (ImGui::BeginDragDropTarget())
        {
            acceptEntityDrop(world, entity);
            ImGui::EndDragDropTarget();
        }

        if (ImGui::BeginPopupContextItem())
        {
            state.selected = entity;
            if (ImGui::MenuItem("Rename", "F2")) beginRename(state, entity);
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

        if (renaming)
        {
            ImGui::SameLine();
            if (state.renameFocus)
            {
                ImGui::SetKeyboardFocusHere();
                state.renameFocus = false;
            }
            ImGui::SetNextItemWidth(-FLT_MIN);

            bool enter = ImGui::InputText("##Rename", state.renameBuffer, sizeof(state.renameBuffer),
                        ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
            if (enter || ImGui::IsItemDeactivatedAfterEdit()) commitRename(state);
            else if (ImGui::IsItemDeactivated()) state.renaming = {};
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

        if (ImGui::BeginDragDropTargetCustom(ImGui::GetCurrentWindow()->InnerRect, ImGui::GetID("##RootDrop")))
        {
            acceptEntityDrop(world, state.scene);
            ImGui::EndDragDropTarget();
        }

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
            if (component.has<EditorHidden>()) return;

            bool expanded = ImGui::CollapsingHeader(component.name().c_str(), ImGuiTreeNodeFlags_DefaultOpen);

            bool remove = false;
            if (ImGui::BeginPopupContextItem())
            {
                if (ImGui::MenuItem("Remove Component"))
                    remove = true;
                ImGui::EndPopup();
            }
            if (remove)
            {
                state.selected.remove(id);
                return;
            }
            if (!expanded) return;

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

        ImGui::Separator();
        if (ImGui::Button("Add Component", ImVec2(ImGui::GetContentRegionAvail().x, 0)))
            ImGui::OpenPopup("##AddComponent");

        if (ImGui::BeginPopup("##AddComponent"))
        {
            static ImGuiTextFilter filter;
            if (ImGui::IsWindowAppearing())
            {
                filter.Clear();
                ImGui::SetKeyboardFocusHere();
            }

            filter.Draw("##Search", 220.f);
            ImGui::Separator();

            world.each([&](flecs::entity component, const ComponentMenu& menu)
            {
                if (state.selected.has(component)) return;
                if (!filter.PassFilter(menu.path.c_str())) return;
                if (ImGui::Selectable(menu.path.c_str()))
                    state.selected.add(component);
            });
            ImGui::EndPopup();
        }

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
