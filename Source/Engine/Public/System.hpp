#pragma once

#include "Assertion.hpp"
#include "CommandBuffer.hpp"
#include "Scene.hpp"
#include "SystemBase.hpp"

#include "entt/core/type_info.hpp"

#include <concepts>
#include <cstdint>
#include <tuple>
#include <type_traits>
#include <utility>

namespace Hellfire::Engine
{
template<typename Type, typename... Components>
concept AccessibleBySystem = ((std::same_as<std::remove_const_t<Type>, std::remove_const_t<Components>> && (std::is_const_v<Type> || !std::is_const_v<Components>)) || ...);

template<typename Derived, SystemUpdatePhase Phase, typename... Components>
class System : public SystemBase
{
    friend Derived;

public:
    void declareAccess(SystemFlow& flow) noexcept final
    {
        (flow.set(entt::type_hash<std::remove_const_t<Components>>::value(), !std::is_const_v<Components>), ...);
    }

protected:
    template<AccessibleBySystem<Components...> Type, AccessibleBySystem<Components...>... Other>
    [[nodiscard]] auto view() noexcept
    {
#if defined(HELLFIRE_EDITOR)
        return m_scene->m_registry.view<Type, Other...>(entt::exclude<Scene::RemovedEntityTag>);
#else
        return m_scene->m_registry.view<Type, Other...>();
#endif
    }

    [[nodiscard]] bool isValid(entt::entity entity) const noexcept
    {
#if defined(HELLFIRE_EDITOR)
        if (m_scene->isMarkedAsRemoved(entity))
        {
            return false;
        }
#endif

        return m_scene->isValid(entity);
    }

    template<AccessibleBySystem<Components...> Type>
    [[nodiscard]] Type* getComponent(entt::entity entity) noexcept
    {
#if defined(HELLFIRE_EDITOR)
        if (m_scene->isMarkedAsRemoved(entity))
        {
            return nullptr;
        }
#endif

        return m_scene->m_registry.try_get<Type>(entity);
    }

    template<AccessibleBySystem<Components...> Type> requires std::is_const_v<Type>
    [[nodiscard]] const auto& storage() const noexcept
    {
        return *std::as_const(m_scene->m_registry).template storage<std::remove_const_t<Type>>();
    }

    template<AccessibleBySystem<Components...> Lead>
    [[nodiscard]] uint32_t rangeSize() const noexcept
    {
        return static_cast<uint32_t>(storage<std::add_const_t<Lead>>().size());
    }

    template<AccessibleBySystem<Components...> Lead, AccessibleBySystem<Components...>... Other, std::invocable<entt::entity, Lead&, Other&...> Callback>
    void forEachInRange(uint32_t first, uint32_t last, Callback&& callback) noexcept
    {
        static_assert(entt::storage_for_t<Lead>::storage_policy == entt::deletion_policy::swap_and_pop, "Tombstones left by in-place deletion would break indexing the lead storage");
        static_assert(!std::is_empty_v<Lead> && (!std::is_empty_v<Other> && ...), "Empty tag components have no instance to pass to the callback");

        entt::storage_for_t<Lead>& leadStorage = m_scene->m_registry.storage<std::remove_const_t<Lead>>();
        HELLFIRE_VERIFY_RETURN_VOID(first <= last && last <= leadStorage.size(), "Range [{}, {}) is out of {} {} components", first, last, leadStorage.size(), entt::type_name<std::remove_const_t<Lead>>::value());

        const auto entities = static_cast<const entt::sparse_set&>(leadStorage).begin();
        const auto components = leadStorage.begin();

#if defined(HELLFIRE_EDITOR)
        const auto& removed = *std::as_const(m_scene->m_registry).storage<Scene::RemovedEntityTag>();
#endif
        const std::tuple<entt::storage_for_t<Other>&...> others{m_scene->m_registry.storage<std::remove_const_t<Other>>()...};

        for (uint32_t index = first; index < last; index++)
        {
            const entt::entity entity = entities[index];

#if defined(HELLFIRE_EDITOR)
            if (removed.contains(entity))
            {
                continue;
            }
#endif
            if (!(std::get<entt::storage_for_t<Other>&>(others).contains(entity) && ...))
            {
                continue;
            }

            callback(entity, components[index], std::get<entt::storage_for_t<Other>&>(others).get(entity)...);
        }
    }

    template<std::invocable<entt::entity> Callback>
    void forEachChild(entt::entity parent, Callback&& callback) const noexcept
    {
        using Hierarchy = ::Hellfire::Engine::Components::Hierarchy;
        static_assert(AccessibleBySystem<const Hierarchy, Components...>, "Declare const Hierarchy to walk the children of an entity");

        const auto& hierarchies = storage<const Hierarchy>();
        HELLFIRE_VERIFY_RETURN_VOID(hierarchies.contains(parent), "Cannot walk the children of an entity that no longer exists");

        forEachSibling(hierarchies.get(parent).firstChild(), callback);
    }

    template<std::invocable<entt::entity> Callback>
    void forEachRoot(Callback&& callback) const noexcept
    {
        using Hierarchy = ::Hellfire::Engine::Components::Hierarchy;
        static_assert(AccessibleBySystem<const Hierarchy, Components...>, "Declare const Hierarchy to walk the roots of the scene");

        forEachSibling(m_scene->roots().firstChild(), callback);
    }

private:
    template<std::invocable<entt::entity> Callback>
    void forEachSibling(entt::entity first, Callback&& callback) const noexcept
    {
        const auto& hierarchies = storage<const ::Hellfire::Engine::Components::Hierarchy>();
        for (entt::entity entity = first; entity != entt::null; entity = hierarchies.get(entity).nextSibling())
        {
#if defined(HELLFIRE_EDITOR)
            if (m_scene->isMarkedAsRemoved(entity))
            {
                continue;
            }
#endif

            callback(entity);
        }
    }

    System() noexcept : SystemBase(entt::type_hash<Derived>::value(), Phase)
    {
        static_assert(std::is_final_v<Derived>, "A system must be final so its type alone identifies it");
        static_assert((!std::same_as<Components, ::Hellfire::Engine::Components::Hierarchy> && ...), "Hierarchy component is changed only by Scene, declare const Hierarchy");
        static_assert((!std::same_as<Components, ::Hellfire::Engine::Components::EntityUUID> && ...), "EntityUUID component is changed only by Scene, declare const EntityUUID");
        static_assert((!std::same_as<Components, ::Hellfire::Engine::Components::GlobalTransform> && ...) || std::same_as<Derived, TransformPropagationSystem<Phase>>, "GlobalTransform component is changed only by TransformPropagationSystem, declare const GlobalTransform");
        static_assert((!std::same_as<Components, ::Hellfire::Engine::Components::Transform> && ...) || (Phase != SystemUpdatePhase::POST_FIXED_UPDATE && Phase != SystemUpdatePhase::POST_UPDATE), "Transform component is already propagated in a POST phase, declare const Transform");
        static_assert(std::is_same_v<decltype(&Derived::workSize), decltype(&SystemBase::workSize)> == std::is_same_v<decltype(&Derived::tickRange), decltype(&SystemBase::tickRange)>, "Override workSize and tickRange together");
        static_assert(std::is_same_v<decltype(&Derived::tick), decltype(&SystemBase::tick)> != std::is_same_v<decltype(&Derived::tickRange), decltype(&SystemBase::tickRange)>, "Override either tick or the workSize and tickRange pair");
    }

    void bind(Scene& scene) noexcept final
    {
        scene.verifyStructuralAccess();

        m_scene = &scene;
        (scene.m_registry.storage<std::remove_const_t<Components>>(), ...); // prepare storages in advance while we have single threaded code
    }
};
} // namespace Hellfire::Engine
