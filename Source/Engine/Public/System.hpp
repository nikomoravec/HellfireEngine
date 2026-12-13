#pragma once

#include "SystemBase.hpp"

#include "entt/core/type_info.hpp"

#include <type_traits>

namespace Hellfire::Engine
{
template<typename Derived, typename... Components>
class System : public SystemBase
{
    friend Derived;

private:
    explicit System(Scene& scene) noexcept : SystemBase(scene, entt::type_hash<Derived>::value())
    {
        static_assert(std::is_same_v<decltype(&Derived::workSize), decltype(&SystemBase::workSize)> == std::is_same_v<decltype(&Derived::tickRange), decltype(&SystemBase::tickRange)>, "Override workSize and tickRange together");
    }
};
} // namespace Hellfire::Engine
