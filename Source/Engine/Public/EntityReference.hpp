#pragma once

#include "Assertion.hpp"
#include "UUIDv4.hpp"

#include "entt/entity/entity.hpp"
#include "magic_enum/magic_enum.hpp"

#include <cstdint>

namespace Hellfire::Engine
{
class EntityReference final
{
public:
    enum class Kind : uint32_t
    {
        EMPTY,
        UUID,
        ENTITY
    };

    constexpr EntityReference() noexcept
        : m_kind(Kind::EMPTY)
        , m_uuid()
        , m_entity(entt::null)
    {
    }

    constexpr EntityReference(const UUIDv4& uuid) noexcept
        : m_kind(Kind::EMPTY)
        , m_uuid(uuid)
        , m_entity(entt::null)
    {
        if (!uuid.isEmpty())
        {
            m_kind = Kind::UUID;
        }
    }

    constexpr EntityReference(entt::entity entity) noexcept
        : m_kind(Kind::EMPTY)
        , m_uuid()
        , m_entity(entity)
    {
        if (entity != entt::null)
        {
            m_kind = Kind::ENTITY;
        }
    }

    [[nodiscard]] constexpr bool isValid() const noexcept
    {
        return m_kind != Kind::EMPTY;
    }

    [[nodiscard]] constexpr bool holdsUUID() const noexcept
    {
        return m_kind == Kind::UUID;
    }

    [[nodiscard]] constexpr bool holdsEntity() const noexcept
    {
        return m_kind == Kind::ENTITY;
    }

    [[nodiscard]] constexpr Kind kind() const noexcept
    {
        return m_kind;
    }

    [[nodiscard]] constexpr UUIDv4 uuid() const noexcept
    {
        HELLFIRE_VERIFY_RETURN_VALUE(holdsUUID(), UUIDv4{}, "Cannot take the UUID of an EntityReference of kind {}", magic_enum::enum_name(m_kind));

        return m_uuid;
    }

    [[nodiscard]] constexpr entt::entity entity() const noexcept
    {
        HELLFIRE_VERIFY_RETURN_VALUE(holdsEntity(), entt::null, "Cannot take the entity of an EntityReference of kind {}", magic_enum::enum_name(m_kind));

        return m_entity;
    }

private:
    Kind m_kind;
    UUIDv4 m_uuid;
    entt::entity m_entity;
};
} // namespace Hellfire::Engine
