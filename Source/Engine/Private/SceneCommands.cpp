#include "SceneCommands.hpp"
#include "Assertion.hpp"

namespace Hellfire::Engine
{
InstantiateCommand::InstantiateCommand(const UUIDv4& uuid, const Components::Transform& transform) noexcept
    : m_uuid(uuid)
    , m_transform(transform)
{
}

void InstantiateCommand::apply(Scene& scene) noexcept
{
    scene.instantiate(m_uuid, m_transform);
}

DestroyCommand::DestroyCommand(EntityReference entity) noexcept
    : m_entity(entity)
{
}

void DestroyCommand::apply(Scene& scene) noexcept
{
    scene.destroy(scene.resolve(m_entity));
}

AttachCommand::AttachCommand(EntityReference entity, EntityReference parent, AttachRule rule) noexcept
    : m_entity(entity)
    , m_parent(parent)
    , m_rule(rule)
{
}

void AttachCommand::apply(Scene& scene) noexcept
{
    const entt::entity parentHandle = scene.resolve(m_parent);
    HELLFIRE_VERIFY_RETURN_VOID(parentHandle != entt::null, "Cannot attach to a parent that does not exist, use DetachCommand to make an entity a root");

    scene.attach(scene.resolve(m_entity), parentHandle, m_rule);
}

DetachCommand::DetachCommand(EntityReference entity, AttachRule rule) noexcept
    : m_entity(entity)
    , m_rule(rule)
{
}

void DetachCommand::apply(Scene& scene) noexcept
{
    scene.detach(scene.resolve(m_entity), m_rule);
}
} // namespace Hellfire::Engine
