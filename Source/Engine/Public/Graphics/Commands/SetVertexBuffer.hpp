#pragma once

#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class SetVertexBuffer final
{
public:
    constexpr explicit SetVertexBuffer(BufferHandle buffer) noexcept
        : m_buffer(buffer)
    {
    }

    [[nodiscard]] constexpr BufferHandle buffer() const noexcept
    {
        return m_buffer;
    }

private:
    BufferHandle m_buffer;
};
} // namespace Hellfire::Engine::Graphics::Commands
