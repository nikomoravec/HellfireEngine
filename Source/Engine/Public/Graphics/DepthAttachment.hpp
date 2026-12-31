#pragma once

#include "Graphics/LoadAction.hpp"
#include "Graphics/StoreAction.hpp"
#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics
{
class DepthAttachment final
{
public:
    constexpr DepthAttachment(TextureHandle texture, LoadAction loadAction, StoreAction storeAction) noexcept
        : m_texture(texture)
        , m_loadAction(loadAction)
        , m_storeAction(storeAction)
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

private:
    TextureHandle m_texture;
    LoadAction m_loadAction;
    StoreAction m_storeAction;
};
} // namespace Hellfire::Engine::Graphics
