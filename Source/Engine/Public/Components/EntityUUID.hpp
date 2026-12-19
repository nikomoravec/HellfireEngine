#pragma once

#include "UUIDv4.hpp"

namespace Hellfire::Engine::Components
{
class EntityUUID
{
public:
    constexpr explicit EntityUUID(const UUIDv4& value) noexcept
        : m_value(value)
    {
    }

    constexpr const UUIDv4& value() const noexcept
    {
        return m_value;
    }

private:
    UUIDv4 m_value;
};
} // namespace Hellfire::Engine::Components
