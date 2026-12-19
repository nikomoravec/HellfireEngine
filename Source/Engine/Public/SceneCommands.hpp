#pragma once

#include "AttachRule.hpp"
#include "EntityReference.hpp"
#include "Scene.hpp"
#include "UUIDv4.hpp"

#include "Components/Transform.hpp"

#include <concepts>
#include <utility>

namespace Hellfire::Engine
{
class InstantiateCommand final
{
public:
    InstantiateCommand(const UUIDv4& uuid, const Components::Transform& transform) noexcept;

    void apply(Scene& scene) noexcept;

private:
    UUIDv4 m_uuid;
    Components::Transform m_transform;
};

class DestroyCommand final
{
public:
    explicit DestroyCommand(EntityReference entity) noexcept;

    void apply(Scene& scene) noexcept;

private:
    EntityReference m_entity;
};

template<typename Component>
class AddComponentCommand final
{
public:
    template<typename... Args> requires std::constructible_from<Component, Args...>
    explicit AddComponentCommand(EntityReference entity, Args&&... args) noexcept
        : m_entity(entity)
        , m_component(std::forward<Args>(args)...)
    {
    }

    void apply(Scene& scene) noexcept
    {
        scene.addComponent<Component>(scene.resolve(m_entity), std::move(m_component));
    }

private:
    EntityReference m_entity;
    Component m_component;
};

template<typename Component>
class RemoveComponentCommand final
{
public:
    explicit RemoveComponentCommand(EntityReference entity) noexcept
        : m_entity(entity)
    {
    }

    void apply(Scene& scene) noexcept
    {
        scene.removeComponent<Component>(scene.resolve(m_entity));
    }

private:
    EntityReference m_entity;
};

class AttachCommand final
{
public:
    AttachCommand(EntityReference entity, EntityReference parent, AttachRule rule) noexcept;

    void apply(Scene& scene) noexcept;

private:
    EntityReference m_entity;
    EntityReference m_parent;
    AttachRule m_rule;
};

class DetachCommand final
{
public:
    DetachCommand(EntityReference entity, AttachRule rule) noexcept;

    void apply(Scene& scene) noexcept;

private:
    EntityReference m_entity;
    AttachRule m_rule;
};
} // namespace Hellfire::Engine
