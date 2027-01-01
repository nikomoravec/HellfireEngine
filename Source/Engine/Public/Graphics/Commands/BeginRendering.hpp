#pragma once

#include "Graphics/DepthAttachment.hpp"

#include <cstdint>
#include <optional>

namespace Hellfire::Engine::Graphics::Commands
{
class BeginRendering final
{
public:
    constexpr BeginRendering(uint32_t firstColor, uint32_t colorCount, const std::optional<DepthAttachment>& depth) noexcept
        : m_firstColor(firstColor)
        , m_colorCount(colorCount)
        , m_depth(depth)
    {
    }

    [[nodiscard]] constexpr uint32_t firstColor() const noexcept
    {
        return m_firstColor;
    }

    [[nodiscard]] constexpr uint32_t colorCount() const noexcept
    {
        return m_colorCount;
    }

    [[nodiscard]] constexpr const std::optional<DepthAttachment>& depth() const noexcept
    {
        return m_depth;
    }

private:
    uint32_t m_firstColor;
    uint32_t m_colorCount;
    std::optional<DepthAttachment> m_depth;
};
} // namespace Hellfire::Engine::Graphics::Commands
