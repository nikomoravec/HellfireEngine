#pragma once

#include "Graphics/BlendMode.hpp"
#include "Graphics/TextureFormat.hpp"

namespace Hellfire::Engine::Graphics
{
class ColorTarget final
{
public:
    constexpr ColorTarget(TextureFormat format, BlendMode blendMode) noexcept
        : m_format(format)
        , m_blendMode(blendMode)
    {
    }

    [[nodiscard]] constexpr TextureFormat format() const noexcept
    {
        return m_format;
    }

    [[nodiscard]] constexpr BlendMode blendMode() const noexcept
    {
        return m_blendMode;
    }

    constexpr bool operator==(const ColorTarget& other) const noexcept = default;

private:
    TextureFormat m_format;
    BlendMode m_blendMode;
};
} // namespace Hellfire::Engine::Graphics
