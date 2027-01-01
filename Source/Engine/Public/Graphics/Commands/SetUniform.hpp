#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class SetUniform final
{
public:
    constexpr SetUniform(uint32_t binding, uint32_t firstByte, uint32_t size) noexcept
        : m_binding(binding)
        , m_firstByte(firstByte)
        , m_size(size)
    {
    }

    [[nodiscard]] constexpr uint32_t binding() const noexcept
    {
        return m_binding;
    }

    [[nodiscard]] constexpr uint32_t firstByte() const noexcept
    {
        return m_firstByte;
    }

    [[nodiscard]] constexpr uint32_t size() const noexcept
    {
        return m_size;
    }

private:
    uint32_t m_binding;
    uint32_t m_firstByte;
    uint32_t m_size;
};
} // namespace Hellfire::Engine::Graphics::Commands
