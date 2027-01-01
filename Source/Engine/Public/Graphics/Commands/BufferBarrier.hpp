#pragma once

#include "Graphics/BufferState.hpp"
#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class BufferBarrier final
{
public:
    constexpr BufferBarrier(BufferHandle buffer, BufferState before, BufferState after) noexcept
        : m_buffer(buffer)
        , m_before(before)
        , m_after(after)
    {
    }

    [[nodiscard]] constexpr BufferHandle buffer() const noexcept
    {
        return m_buffer;
    }

    [[nodiscard]] constexpr BufferState before() const noexcept
    {
        return m_before;
    }

    [[nodiscard]] constexpr BufferState after() const noexcept
    {
        return m_after;
    }

private:
    BufferHandle m_buffer;
    BufferState m_before;
    BufferState m_after;
};
} // namespace Hellfire::Engine::Graphics::Commands
