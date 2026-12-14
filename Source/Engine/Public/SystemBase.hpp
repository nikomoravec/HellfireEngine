#pragma once

#include "NoCopyNoMove.hpp"

#include "entt/core/fwd.hpp"
#include "entt/graph/flow.hpp"

#include <concepts>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <utility>

namespace Hellfire::Engine
{
class Scene;

using SystemFlow = entt::basic_flow<std::pmr::polymorphic_allocator<entt::id_type>>;

enum class SystemUpdatePhase : uint32_t
{
    UPDATE,
    POST_UPDATE
};

class SystemBase : public NoCopyNoMove
{
    template<typename Derived, typename... Components>
    friend class System;

public:
    virtual ~SystemBase();

    template<std::derived_from<SystemBase> T, typename... Args> requires std::constructible_from<T, Scene&, Args...>
    [[nodiscard]] static std::unique_ptr<T> create(Scene& scene, Args&&... args) noexcept
    {
        return std::make_unique<T>(scene, std::forward<Args>(args)...);
    }

    [[nodiscard]] entt::id_type type() const noexcept;

    [[nodiscard]] virtual SystemUpdatePhase phase() const noexcept;
    virtual void declareAccess(SystemFlow& flow) noexcept = 0;

    virtual void tick() noexcept = 0;
    [[nodiscard]] virtual uint32_t workSize() const noexcept;
    virtual void tickRange(uint32_t first, uint32_t last) noexcept;

protected:
    SystemBase(Scene& scene, entt::id_type type) noexcept;

    const Scene& scene() const noexcept;

private:
    Scene& m_scene;
    entt::id_type m_type;
};
} // namespace Hellfire::Engine
