#pragma once

#include "Graphics/DepthFunction.hpp"
#include "Graphics/TextureFormat.hpp"

namespace Hellfire::Engine::Graphics
{
class DepthTarget final
{
public:
    constexpr DepthTarget(TextureFormat format, DepthFunction function, bool written) noexcept
        : m_format(format)
        , m_function(function)
        , m_written(written)
    {
    }

    [[nodiscard]] constexpr TextureFormat format() const noexcept
    {
        return m_format;
    }

    [[nodiscard]] constexpr DepthFunction function() const noexcept
    {
        return m_function;
    }

    [[nodiscard]] constexpr bool isWritten() const noexcept
    {
        return m_written;
    }

    constexpr bool operator==(const DepthTarget& other) const noexcept = default;

private:
    TextureFormat m_format;
    DepthFunction m_function;
    bool m_written;
};
} // namespace Hellfire::Engine::Graphics
