#pragma once

#include "Graphics/TextureState.hpp"
#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class TextureBarrier final
{
public:
    constexpr TextureBarrier(TextureHandle texture, TextureState before, TextureState after) noexcept
        : m_texture(texture)
        , m_before(before)
        , m_after(after)
    {
    }

    [[nodiscard]] constexpr TextureHandle texture() const noexcept
    {
        return m_texture;
    }

    [[nodiscard]] constexpr TextureState before() const noexcept
    {
        return m_before;
    }

    [[nodiscard]] constexpr TextureState after() const noexcept
    {
        return m_after;
    }

private:
    TextureHandle m_texture;
    TextureState m_before;
    TextureState m_after;
};
} // namespace Hellfire::Engine::Graphics::Commands
