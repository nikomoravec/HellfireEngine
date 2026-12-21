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

    uint32_t workSize() const noexcept override
    {
        return this->template rangeSize<const Components::Hierarchy>();
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        const auto components = this->template view<const Components::Transform, const Components::Hierarchy, Components::GlobalTransform>();

        this->template forEachInRange<const Components::Hierarchy>(first, last, [this, &components](entt::entity entity, const Components::Hierarchy& hierarchy) {
            if (hierarchy.parent() == entt::null)
            {
                propagate(components, entity, glm::dmat4{1.0}, false);
            }
        });
    }

private:
    void propagate(const auto& components, entt::entity entity, const glm::dmat4& parentMatrix, bool parentChanged) noexcept
    {
        const Components::Transform& transform = components.template get<const Components::Transform>(entity);
        Components::GlobalTransform& globalTransform = components.template get<Components::GlobalTransform>(entity);

        const bool changed = parentChanged || globalTransform.m_sourceVersion != transform.version();
        if (changed)
        {
            globalTransform.m_matrix = parentMatrix * transform.model();
            globalTransform.m_sourceVersion = transform.version();
            globalTransform.m_version++;
        }

        for (entt::entity child = components.template get<const Components::Hierarchy>(entity).firstChild(); child != entt::null; child = components.template get<const Components::Hierarchy>(child).nextSibling())
        {
            propagate(components, child, globalTransform.m_matrix, changed);
        }
    }
};
} // namespace Hellfire::Engine
