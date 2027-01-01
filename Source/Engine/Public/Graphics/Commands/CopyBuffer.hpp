#pragma once

#include "ResourceHandle.hpp"

#include <cstddef>

namespace Hellfire::Engine::Graphics::Commands
{
class CopyBuffer final
{
public:
    constexpr CopyBuffer(BufferHandle source, BufferHandle target, std::size_t size) noexcept
        : m_source(source)
        , m_target(target)
        , m_size(size)
    {
    }

    [[nodiscard]] constexpr BufferHandle source() const noexcept
    {
        return m_source;
    }

    [[nodiscard]] constexpr BufferHandle target() const noexcept
    {
        return m_target;
    }

    [[nodiscard]] constexpr std::size_t size() const noexcept
    {
        return m_size;
    }

private:
    BufferHandle m_source;
    BufferHandle m_target;
    std::size_t m_size;
};
} // namespace Hellfire::Engine::Graphics::Commands
