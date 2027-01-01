#pragma once

#include "ResourceHandle.hpp"

#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class SetTexture final
{
public:
    constexpr SetTexture(uint32_t binding, TextureHandle texture) noexcept
        : m_binding(binding)
        , m_texture(texture)
    {
    }

    [[nodiscard]] constexpr uint32_t binding() const noexcept
    {
        return m_binding;
    }

    [[nodiscard]] constexpr TextureHandle texture() const noexcept
    {
        return m_texture;
    }

private:
    uint32_t m_binding;
    TextureHandle m_texture;
};
} // namespace Hellfire::Engine::Graphics::Commands
