#pragma once

#include "ResourceHandle.hpp"

#include <cstddef>
#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class UploadTexture final
{
public:
    constexpr UploadTexture(TextureHandle texture, uint32_t level, std::size_t firstByte, std::size_t size) noexcept
        : m_texture(texture)
        , m_level(level)
        , m_firstByte(firstByte)
        , m_size(size)
    {
    }

    [[nodiscard]] constexpr TextureHandle texture() const noexcept
    {
        return m_texture;
    }

    [[nodiscard]] constexpr uint32_t level() const noexcept
    {
        return m_level;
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
    TextureHandle m_texture;
    uint32_t m_level;
    std::size_t m_firstByte;
    std::size_t m_size;
};
} // namespace Hellfire::Engine::Graphics::Commands
