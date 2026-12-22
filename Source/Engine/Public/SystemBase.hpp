#pragma once

#include "NoCopyNoMove.hpp"
#include "SystemUpdatePhase.hpp"

#include "entt/core/fwd.hpp"
#include "entt/graph/flow.hpp"

#include <concepts>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <utility>

namespace Hellfire::Engine
{
class CommandBuffer;
class Input;
class Scene;
class Time;

using SystemFlow = entt::basic_flow<std::pmr::polymorphic_allocator<entt::id_type>>;

class SystemBase : public NoCopyNoMove
{
    template<typename Derived, SystemUpdatePhase Phase, typename... Components>
    friend class System;

public:
    virtual ~SystemBase();

    template<std::derived_from<SystemBase> T, typename... Args> requires std::constructible_from<T, Args...>
    [[nodiscard]] static std::unique_ptr<T> create(Scene& scene, Args&&... args) noexcept
    {
        std::unique_ptr<T> system = std::make_unique<T>(std::forward<Args>(args)...);
        static_cast<SystemBase&>(*system).bind(scene);

        return system;
    }

    [[nodiscard]] entt::id_type type() const noexcept;

    [[nodiscard]] SystemUpdatePhase phase() const noexcept;
    virtual void declareAccess(SystemFlow& flow) noexcept = 0;

    virtual void tick(const Time& time, const Input& input, CommandBuffer& commands) noexcept;
    [[nodiscard]] virtual uint32_t workSize() const noexcept;
    [[nodiscard]] virtual uint32_t minimumRangeSize() const noexcept;
    virtual void tickRange(const Time& time, const Input& input, CommandBuffer& commands, uint32_t first, uint32_t last) noexcept;

protected:
    [[nodiscard]] const Scene& scene() const noexcept;

private:
    SystemBase(entt::id_type type, SystemUpdatePhase phase) noexcept;

    virtual void bind(Scene& scene) noexcept = 0;

private:
    Scene* m_scene;
    entt::id_type m_type;
    SystemUpdatePhase m_phase;
};
} // namespace Hellfire::Engine
