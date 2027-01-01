#pragma once

#include "Graphics/IndexFormat.hpp"
#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class SetIndexBuffer final
{
public:
    constexpr SetIndexBuffer(BufferHandle buffer, IndexFormat format) noexcept
        : m_buffer(buffer)
        , m_format(format)
    {
    }

    [[nodiscard]] constexpr BufferHandle buffer() const noexcept
    {
        return m_buffer;
    }

    [[nodiscard]] constexpr IndexFormat format() const noexcept
    {
        return m_format;
    }

private:
    BufferHandle m_buffer;
    IndexFormat m_format;
};
} // namespace Hellfire::Engine::Graphics::Commands
