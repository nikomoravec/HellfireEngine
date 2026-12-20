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
        this->template forEachInRange<const Components::Hierarchy>(first, last, [this](entt::entity entity, const Components::Hierarchy& hierarchy) {
            if (hierarchy.parent() == entt::null)
            {
                propagate(entity, glm::dmat4{1.0}, false);
            }
        });
    }

private:
    void propagate(entt::entity entity, const glm::dmat4& parentMatrix, bool parentChanged) noexcept
    {
        const Components::Transform* transform = this->template getComponent<const Components::Transform>(entity);
        Components::GlobalTransform* globalTransform = this->template getComponent<Components::GlobalTransform>(entity);

        const bool changed = parentChanged || globalTransform->m_sourceVersion != transform->version();
        if (changed)
        {
            globalTransform->m_matrix = parentMatrix * transform->model();
            globalTransform->m_sourceVersion = transform->version();
            globalTransform->m_version++;
        }

        for (entt::entity child = this->template getComponent<const Components::Hierarchy>(entity)->firstChild(); child != entt::null; child = this->template getComponent<const Components::Hierarchy>(child)->nextSibling())
        {
            propagate(child, globalTransform->m_matrix, changed);
        }
    }
};
} // namespace Hellfire::Engine
