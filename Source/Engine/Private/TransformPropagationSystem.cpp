#include "TransformPropagationSystem.hpp"
#include "Assertion.hpp"
#include "Components/GlobalTransform.hpp"
#include "Components/Transform.hpp"
#include "SystemBase.hpp"

namespace Hellfire::Engine
{
TransformPropagationSystem::TransformPropagationSystem() noexcept
    : System()
{
}

SystemUpdatePhase TransformPropagationSystem::phase() const noexcept
{
    return SystemUpdatePhase::POST_UPDATE;
}

uint32_t TransformPropagationSystem::workSize() const noexcept
{
    return rangeSize<const Components::Hierarchy>();
}

void TransformPropagationSystem::tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept
{
    forEachInRange<const Components::Hierarchy>(first, last, [this](entt::entity entity, const Components::Hierarchy& hierarchy) {
        if (hierarchy.parent() == entt::null)
        {
            propagate(entity, glm::dmat4{1.0}, false);
        }
    });
}

void TransformPropagationSystem::propagate(entt::entity entity, const glm::dmat4& parentMatrix, bool parentChanged) noexcept
{
    const Components::Transform* transform = getComponent<const Components::Transform>(entity);
    Components::GlobalTransform* globalTransform = getComponent<Components::GlobalTransform>(entity);

    const bool changed = parentChanged || globalTransform->m_sourceVersion != transform->version();
    if (changed)
    {
        globalTransform->m_matrix = parentMatrix * transform->model();
        globalTransform->m_sourceVersion = transform->version();
        globalTransform->m_version++;
    }

    for (entt::entity child = getComponent<const Components::Hierarchy>(entity)->firstChild(); child != entt::null; child = getComponent<const Components::Hierarchy>(child)->nextSibling())
    {
        propagate(child, globalTransform->m_matrix, changed);
    }
}
} // namespace Hellfire::Engine