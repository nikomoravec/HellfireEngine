#pragma once

#include "Components/EntityUUID.hpp"
#include "Components/GlobalTransform.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"

#include "Assertion.hpp"
#include "AttachRule.hpp"
#include "ConstructibleFromInitializerList.hpp"
#include "EntityReference.hpp"
#include "Input.hpp"
#include "Math/Rotator.hpp"
#include "NoCopyNoMove.hpp"
#include "SceneCommandBuffersExecutor.hpp"
#include "SystemBase.hpp"
#include "SystemGraph.hpp"
#include "Time.hpp"
#include "UUIDv4.hpp"

#include "entt/container/dense_map.hpp"
#include "entt/core/type_info.hpp"
#include "entt/entity/fwd.hpp"
#include "entt/entity/registry.hpp"
#include "entt/fwd.hpp"
#include "glm/ext/vector_double3.hpp"

#include <algorithm>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <memory>
#include <source_location>
#include <thread>
#include <utility>
#include <vector>

namespace Hellfire::Engine
{
class Scene final : NoCopyNoMove
{
    template<typename Derived, SystemUpdatePhase Phase, typename... Components>
    friend class System;

#if defined(HELLFIRE_EDITOR)
    class RemovedEntityTag final
    {
    public:
        constexpr explicit RemovedEntityTag(uint32_t epoch) noexcept
            : m_epoch(epoch)
        {
        }

        [[nodiscard]] constexpr uint32_t epoch() const noexcept
        {
            return m_epoch;
        }

    private:
        uint32_t m_epoch;
    };
#endif

public:
    Scene() noexcept;

    entt::entity instantiate(const Components::Transform& transform) noexcept;
    entt::entity instantiate(const UUIDv4& uuid, const Components::Transform& transform) noexcept;

    void destroy(entt::entity handle) noexcept;
    [[nodiscard]] bool isValid(entt::entity entity) const noexcept;

    [[nodiscard]] entt::entity resolve(const EntityReference& entity) const noexcept;

    void attach(entt::entity handle, entt::entity parentHandle, AttachRule rule) noexcept;
    void detach(entt::entity handle, AttachRule rule) noexcept;
    [[nodiscard]] const Components::Hierarchy& roots() const noexcept;

    template<typename T, typename... Args>
    void addComponent(entt::entity handle, Args&&... args) noexcept
    {
        static_assert(!std::same_as<T, Components::Hierarchy>, "Hierarchy component is managed only by Scene");
        static_assert(!std::same_as<T, Components::Transform>, "Transform component is managed only by Scene");
        static_assert(!std::same_as<T, Components::GlobalTransform>, "GlobalTransform component is managed only by Scene");
        static_assert(!std::same_as<T, Components::EntityUUID>, "EntityUUID component is managed only by Scene");

        static_assert(!ConstructibleFromInitializerList<T>, "A component must not have an initializer list constructor, wrap the container in a class");

        verifyStructuralAccess();

        HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot add {} to an entity that no longer exists", entt::type_name<T>::value());

        m_registry.emplace_or_replace<T>(handle, std::forward<Args>(args)...);
    }

    template<typename T>
    void removeComponent(entt::entity handle) noexcept
    {
        static_assert(!std::same_as<T, Components::Hierarchy>, "Hierarchy component is permanent and can not be deleted");
        static_assert(!std::same_as<T, Components::Transform>, "Transform component is permanent and can not be deleted");
        static_assert(!std::same_as<T, Components::GlobalTransform>, "GlobalTransform is permanent and can not be deleted");
        static_assert(!std::same_as<T, Components::EntityUUID>, "EntityUUID component is permanent and can not be deleted");

        static_assert(!std::same_as<T, entt::entity>, "An entity is not a component, call destroy to delete it");

        verifyStructuralAccess();

        HELLFIRE_VERIFY_RETURN_VOID(isValid(handle), "Cannot remove {} from an entity that no longer exists", entt::type_name<T>::value());

        m_registry.remove<T>(handle);
    }

    template<typename T>
    [[nodiscard]] T* getComponent(entt::entity handle) noexcept
    {
        static_assert(!std::same_as<T, Components::Hierarchy>, "Hierarchy component is changed only by Scene, ask for const Hierarchy");
        static_assert(!std::same_as<T, Components::GlobalTransform>, "GlobalTransform component is changed only by Scene, ask for const GlobalTransform");
        static_assert(!std::same_as<T, Components::EntityUUID>, "EntityUUID component is changed only by Scene, ask for const EntityUUID");

        verifyStructuralAccess();

        return m_registry.try_get<T>(handle);
    }

    template<typename T>
    [[nodiscard]] bool hasComponent(entt::entity handle) noexcept
    {
        verifyStructuralAccess();

        return m_registry.all_of<T>(handle);
    }

#if defined(HELLFIRE_EDITOR)
    void markAsRemoved(entt::entity handle) noexcept;
    void restoreRemoved(entt::entity handle) noexcept;
    [[nodiscard]] bool isMarkedAsRemoved(entt::entity handle) const noexcept;
#endif

    void clear() noexcept;

    [[nodiscard]] const Time& time() noexcept;
    void setTimeScale(double scale) noexcept;
    void pause() noexcept;
    void unpause() noexcept;

    void update(std::chrono::nanoseconds unscaledDeltaTime, const Input& input, enki::TaskScheduler& scheduler) noexcept;

    template<std::derived_from<SystemBase> T, typename... Args>
    T& emplaceSystem(Args&&... args) noexcept
    {
        verifyStructuralAccess();

        const auto it = std::ranges::find(m_systems, entt::type_hash<T>::value(), &SystemBase::type);
        HELLFIRE_VERIFY_RETURN_VALUE(it == m_systems.end(), static_cast<T&>(**it), "System {} is already registered", entt::type_name<T>::value());

        auto system = SystemBase::create<T>(*this, std::forward<Args>(args)...);
        T& reference = *system;
        m_systems.emplace_back(std::move(system));
        m_graph.invalidate();

        return reference;
    }

private:
    void verifyStructuralAccess(std::source_location caller = std::source_location::current()) const noexcept;
    void runPhase(SystemUpdatePhase phase, const Time& time, const Input& input, enki::TaskScheduler& scheduler) noexcept;

    entt::entity createEntityHandle(const UUIDv4& uuid, const Components::Transform& transform);

    [[nodiscard]] entt::entity firstLeaf(entt::entity handle) const noexcept;

    template<std::invocable<entt::entity> Callback>
    void forEachInSubtree(entt::entity root, Callback&& callback) noexcept
    {
        entt::entity entity = firstLeaf(root);
        while (entity != root)
        {
            const Components::Hierarchy& hierarchy = m_registry.get<Components::Hierarchy>(entity);
            entt::entity following = hierarchy.parent();
            if (hierarchy.nextSibling() != entt::null)
            {
                following = firstLeaf(hierarchy.nextSibling());
            }

            callback(entity);
            entity = following;
        }

        callback(root);
    }

    void link(entt::entity handle, entt::entity parentHandle, entt::entity nextSiblingHandle) noexcept;
    void unlink(entt::entity handle) noexcept;

    [[nodiscard]] glm::dmat4 computeGlobalMatrix(entt::entity handle) const noexcept;
    void updateGlobalTransforms(entt::entity root) noexcept;

private:
    entt::registry m_registry;
    entt::dense_map<UUIDv4, entt::entity> m_entitiesByUUID;
    UUIDv4::Generator m_uuidGenerator;
    Components::Hierarchy m_roots;
    std::vector<std::unique_ptr<SystemBase>> m_systems;
    SystemGraph m_graph;
    Time m_time;
    Time m_fixedTime;
    Input m_fixedInput;
    SceneCommandBuffersExecutor m_commandBuffers;
    bool m_updating;

#if defined(HELLFIRE_EDITOR)
    uint32_t m_removalEpoch;
#endif

#if defined(HELLFIRE_DEBUG)
    std::thread::id m_ownerThread;
    bool m_runningPhase;
#endif
};
} // namespace Hellfire::Engine
