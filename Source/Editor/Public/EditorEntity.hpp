#pragma once

#include "Assertion.hpp"
#include "AttachRule.hpp"
#include "Scene.hpp"
#include "UUIDv4.hpp"

#include "Components/EntityUUID.hpp"
#include "Components/Hierarchy.hpp"

#include "entt/entity/entity.hpp"

#include <cstdint>
#include <utility>

#if !defined(HELLFIRE_EDITOR)
#error "EditorEntity needs the engine built with WITH_EDITOR=ON"
#endif

namespace Hellfire::Editor
{
class EditorEntity final
{
public:
    EditorEntity(Engine::Scene& scene, entt::entity handle) noexcept
        : m_scene(&scene)
        , m_handle(handle)
    {
    }

    [[nodiscard]] entt::entity handle() const noexcept
    {
        return m_handle;
    }

    [[nodiscard]] Engine::Scene& scene() const noexcept
    {
        return *m_scene;
    }

    [[nodiscard]] bool isValid() const noexcept
    {
        return m_scene->isValid(m_handle);
    }

    [[nodiscard]] Engine::UUIDv4 uuid() const noexcept
    {
        const Engine::Components::EntityUUID* uuid = getComponent<const Engine::Components::EntityUUID>();
        HELLFIRE_VERIFY_RETURN_VALUE(uuid != nullptr, Engine::UUIDv4{}, "Cannot read the UUID of an entity that no longer exists");

        return uuid->value();
    }

    template<typename T>
    [[nodiscard]] T* getComponent() const noexcept
    {
        return m_scene->getComponent<T>(m_handle);
    }

    template<typename T>
    [[nodiscard]] bool hasComponent() const noexcept
    {
        return m_scene->hasComponent<T>(m_handle);
    }

    template<typename T, typename... Args>
    void addComponent(Args&&... args) const noexcept
    {
        m_scene->addComponent<T>(m_handle, std::forward<Args>(args)...);
    }

    template<typename T>
    void removeComponent() const noexcept
    {
        m_scene->removeComponent<T>(m_handle);
    }

    [[nodiscard]] static EditorEntity firstRoot(Engine::Scene& scene) noexcept
    {
        return EditorEntity{scene, scene.roots().firstChild()};
    }

    [[nodiscard]] EditorEntity parent() const noexcept
    {
        return related(&Engine::Components::Hierarchy::parent);
    }

    [[nodiscard]] EditorEntity firstChild() const noexcept
    {
        return related(&Engine::Components::Hierarchy::firstChild);
    }

    [[nodiscard]] EditorEntity lastChild() const noexcept
    {
        return related(&Engine::Components::Hierarchy::lastChild);
    }

    [[nodiscard]] EditorEntity previousSibling() const noexcept
    {
        return related(&Engine::Components::Hierarchy::previousSibling);
    }

    [[nodiscard]] EditorEntity nextSibling() const noexcept
    {
        return related(&Engine::Components::Hierarchy::nextSibling);
    }

    [[nodiscard]] uint32_t childCount() const noexcept
    {
        const Engine::Components::Hierarchy* hierarchy = getComponent<const Engine::Components::Hierarchy>();
        HELLFIRE_VERIFY_RETURN_VALUE(hierarchy != nullptr, 0, "Cannot count the children of an entity that no longer exists");

        return hierarchy->childCount();
    }

    void attach(const EditorEntity& parent, Engine::AttachRule rule) const noexcept
    {
        HELLFIRE_VERIFY_RETURN_VOID(parent.m_scene == m_scene, "Cannot attach an entity to a parent from another scene");

        m_scene->attach(m_handle, parent.m_handle, rule);
    }

    void detach(Engine::AttachRule rule) const noexcept
    {
        m_scene->detach(m_handle, rule);
    }

    void markAsRemoved() const noexcept
    {
        m_scene->markAsRemoved(m_handle);
    }

    void restoreRemoved() const noexcept
    {
        m_scene->restoreRemoved(m_handle);
    }

    [[nodiscard]] bool isMarkedAsRemoved() const noexcept
    {
        return m_scene->isMarkedAsRemoved(m_handle);
    }

    void destroy() const noexcept
    {
        m_scene->destroy(m_handle);
    }

    bool operator==(const EditorEntity& other) const noexcept = default;

private:
    [[nodiscard]] EditorEntity related(entt::entity (Engine::Components::Hierarchy::*relation)() const noexcept) const noexcept
    {
        const Engine::Components::Hierarchy* hierarchy = getComponent<const Engine::Components::Hierarchy>();
        HELLFIRE_VERIFY_RETURN_VALUE(hierarchy != nullptr, (EditorEntity{*m_scene, entt::null}), "Cannot walk the hierarchy of an entity that no longer exists");

        return EditorEntity{*m_scene, (hierarchy->*relation)()};
    }

private:
    Engine::Scene* m_scene;
    entt::entity m_handle;
};
} // namespace Hellfire::Editor
