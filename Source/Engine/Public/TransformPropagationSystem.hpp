#pragma once

#include "Components/GlobalTransform.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"
#include "System.hpp"
#include "SystemBase.hpp"

namespace Hellfire::Engine
{
template<SystemUpdatePhase Phase>
class TransformPropagationSystem final : public System<TransformPropagationSystem<Phase>, Phase, const Components::Transform, const Components::Hierarchy, Components::GlobalTransform>
{
public:
    TransformPropagationSystem() noexcept
        : System<TransformPropagationSystem, Phase, const Components::Transform, const Components::Hierarchy, Components::GlobalTransform>()
    {
    }

    [[nodiscard]] uint32_t workSize() const noexcept override
    {
        return this->template rangeSize<const Components::Hierarchy>();
    }

    [[nodiscard]] uint32_t minimumRangeSize() const noexcept override
    {
        return 32;
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        const auto components = this->template view<const Components::Transform, const Components::Hierarchy, Components::GlobalTransform>();

        this->template forEachInRange<const Components::Hierarchy>(first, last, [this, &components](entt::entity entity, const Components::Hierarchy& hierarchy) {
            if (hierarchy.parent() == entt::null)
            {
                propagate(components, entity);
            }
        });
    }

private:
    void propagate(const auto& components, entt::entity root) noexcept
    {
        entt::entity entity = root;
        entt::entity changedAncestor = entt::null;
        while (true)
        {
            const Components::Hierarchy* hierarchy = &components.template get<const Components::Hierarchy>(entity);
            const Components::Transform& transform = components.template get<const Components::Transform>(entity);
            Components::GlobalTransform& globalTransform = components.template get<Components::GlobalTransform>(entity);

            if (changedAncestor != entt::null || globalTransform.m_sourceVersion != transform.version())
            {
                glm::dmat4 parentMatrix{1.0};
                if (entity != root)
                {
                    parentMatrix = components.template get<Components::GlobalTransform>(hierarchy->parent()).m_matrix;
                }

                globalTransform.m_matrix = parentMatrix * transform.model();
                globalTransform.m_sourceVersion = transform.version();
                globalTransform.m_version++;

                if (changedAncestor == entt::null)
                {
                    changedAncestor = entity;
                }
            }

            if (hierarchy->firstChild() != entt::null)
            {
                entity = hierarchy->firstChild();
                continue;
            }

            while (entity != root && hierarchy->nextSibling() == entt::null)
            {
                if (entity == changedAncestor)
                {
                    changedAncestor = entt::null;
                }

                entity = hierarchy->parent();
                hierarchy = &components.template get<const Components::Hierarchy>(entity);
            }

            if (entity == changedAncestor)
            {
                changedAncestor = entt::null;
            }

            if (entity == root)
            {
                return;
            }

            entity = hierarchy->nextSibling();
        }
    }
};
} // namespace Hellfire::Engine
