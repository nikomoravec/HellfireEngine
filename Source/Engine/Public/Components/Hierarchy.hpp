#pragma once

#include "entt/entity/entity.hpp"
#include "entt/entity/fwd.hpp"

#include <cstdint>

namespace Hellfire::Engine
{
class Scene;

namespace Components
{
class Hierarchy final
{
    friend Scene;

public:
    constexpr Hierarchy() noexcept
        : m_parent(entt::null)
        , m_firstChild(entt::null)
        , m_lastChild(entt::null)
        , m_previousSibling(entt::null)
        , m_nextSibling(entt::null)
        , m_childCount(0)
    {
    }

    constexpr entt::entity parent() const noexcept
    {
        return m_parent;
    }

    constexpr entt::entity firstChild() const noexcept
    {
        return m_firstChild;
    }

    constexpr entt::entity lastChild() const noexcept
    {
        return m_lastChild;
    }

    constexpr entt::entity previousSibling() const noexcept
    {
        return m_previousSibling;
    }

    constexpr entt::entity nextSibling() const noexcept
    {
        return m_nextSibling;
    }

    constexpr uint32_t childCount() const noexcept
    {
        return m_childCount;
    }

private:
    entt::entity m_parent;
    entt::entity m_firstChild;
    entt::entity m_lastChild;
    entt::entity m_previousSibling;
    entt::entity m_nextSibling;
    uint32_t m_childCount;
};
} // namespace Components
} // namespace Hellfire::Engine
