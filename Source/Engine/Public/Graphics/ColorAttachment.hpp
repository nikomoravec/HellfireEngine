#pragma once

#include "Graphics/LoadAction.hpp"
#include "Graphics/StoreAction.hpp"
#include "ResourceHandle.hpp"

#include "glm/ext/vector_float4.hpp"

namespace Hellfire::Engine::Graphics
{
class ColorAttachment final
{
public:
    constexpr ColorAttachment(TextureHandle texture, LoadAction loadAction, StoreAction storeAction, glm::vec4 clearColor) noexcept
        : m_texture(texture)
        , m_loadAction(loadAction)
        , m_storeAction(storeAction)
        , m_clearColor(clearColor)
    {
    }

    [[nodiscard]] constexpr TextureHandle texture() const noexcept
    {
        return m_texture;
    }

    [[nodiscard]] constexpr LoadAction loadAction() const noexcept
    {
        return m_loadAction;
    }

    [[nodiscard]] constexpr StoreAction storeAction() const noexcept
    {
        return m_storeAction;
    }

    [[nodiscard]] constexpr const glm::vec4& clearColor() const noexcept
    {
        return m_clearColor;
    }

private:
    TextureHandle m_texture;
    LoadAction m_loadAction;
    StoreAction m_storeAction;
    glm::vec4 m_clearColor;
};
} // namespace Hellfire::Engine::Graphics
