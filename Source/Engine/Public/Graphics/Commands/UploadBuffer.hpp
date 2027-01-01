#pragma once

#include "ResourceHandle.hpp"

#include <cstddef>

namespace Hellfire::Engine::Graphics::Commands
{
class UploadBuffer final
{
public:
    constexpr UploadBuffer(BufferHandle buffer, std::size_t offset, std::size_t firstByte, std::size_t size) noexcept
        : m_buffer(buffer)
        , m_offset(offset)
        , m_firstByte(firstByte)
        , m_size(size)
    {
    }

    [[nodiscard]] constexpr BufferHandle buffer() const noexcept
    {
        return m_buffer;
    }

    [[nodiscard]] constexpr std::size_t offset() const noexcept
    {
        return m_offset;
    }

    [[nodiscard]] constexpr std::size_t firstByte() const noexcept
    {
        return m_firstByte;
    }

    [[nodiscard]] constexpr std::size_t size() const noexcept
    {
        return m_size;
    }

private:
    BufferHandle m_buffer;
    std::size_t m_offset;
    std::size_t m_firstByte;
    std::size_t m_size;
};
} // namespace Hellfire::Engine::Graphics::Commands
