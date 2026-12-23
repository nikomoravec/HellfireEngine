#pragma once

#include "GlobalTransform.hpp"
#include "Hierarchy.hpp"
#include "System.hpp"
#include "SystemBase.hpp"
#include "Transform.hpp"

namespace Hellfire::Engine
{
template<SystemUpdatePhase Phase>
class TransformPropagationSystem final : public System<TransformPropagationSystem<Phase>, Phase, const Transform, const Hierarchy, GlobalTransform>
{
public:
    TransformPropagationSystem() noexcept
        : System<TransformPropagationSystem, Phase, const Transform, const Hierarchy, GlobalTransform>()
    {
    }

    [[nodiscard]] uint32_t workSize() const noexcept override
    {
        return this->template rangeSize<const Hierarchy>();
    }

    [[nodiscard]] uint32_t minimumRangeSize() const noexcept override
    {
        return 32;
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        const auto components = this->template view<const Transform, const Hierarchy, GlobalTransform>();

        this->template forEachInRange<const Hierarchy>(first, last, [this, &components](entt::entity entity, const Hierarchy& hierarchy) {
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
            const Hierarchy* hierarchy = &components.template get<const Hierarchy>(entity);
            const Transform& transform = components.template get<const Transform>(entity);
            GlobalTransform& globalTransform = components.template get<GlobalTransform>(entity);

            if (changedAncestor != entt::null || globalTransform.m_sourceVersion != transform.version())
            {
                glm::dmat4 parentMatrix{1.0};
                if (entity != root)
                {
                    parentMatrix = components.template get<GlobalTransform>(hierarchy->parent()).m_matrix;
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
                hierarchy = &components.template get<const Hierarchy>(entity);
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
