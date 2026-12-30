#pragma once

#include "Assertion.hpp"
#include "Graphics/TextureFilter.hpp"
#include "Graphics/TextureFormat.hpp"
#include "Graphics/TextureWrap.hpp"

#include "glm/ext/vector_int2.hpp"

#include <algorithm>
#include <bit>
#include <cstdint>

namespace Hellfire::Engine::Graphics
{
class TextureDescription final
{
public:
    constexpr TextureDescription(TextureFormat format, glm::ivec2 size, uint32_t levelCount, TextureFilter filter, TextureWrap wrap, bool renderTarget) noexcept
        : m_format(format)
        , m_size(size)
        , m_levelCount(levelCount)
        , m_filter(filter)
        , m_wrap(wrap)
        , m_renderTarget(renderTarget)
    {
        HELLFIRE_VERIFY_TERMINATE(size.x > 0 && size.y > 0, "Texture size {}x{} must be positive", size.x, size.y);
        HELLFIRE_VERIFY_TERMINATE(levelCount > 0 && levelCount <= maximumLevelCount(size), "A {}x{} texture cannot have {} levels", size.x, size.y, levelCount);
        HELLFIRE_VERIFY_TERMINATE(format != TextureFormat::R32UI || filter == TextureFilter::NEAREST, "An integer texture supports only the nearest filter");
    }

    [[nodiscard]] static constexpr uint32_t maximumLevelCount(glm::ivec2 size) noexcept
    {
        return static_cast<uint32_t>(std::bit_width(static_cast<uint32_t>(std::max(size.x, size.y))));
    }

    [[nodiscard]] constexpr TextureFormat format() const noexcept
    {
        return m_format;
    }

    [[nodiscard]] constexpr glm::ivec2 size() const noexcept
    {
        return m_size;
    }

    [[nodiscard]] constexpr uint32_t levelCount() const noexcept
    {
        return m_levelCount;
    }

    [[nodiscard]] constexpr TextureFilter filter() const noexcept
    {
        return m_filter;
    }

    [[nodiscard]] constexpr TextureWrap wrap() const noexcept
    {
        return m_wrap;
    }

    [[nodiscard]] constexpr bool isRenderTarget() const noexcept
    {
        return m_renderTarget;
    }

    constexpr bool operator==(const TextureDescription& other) const noexcept = default;

private:
    TextureFormat m_format;
    glm::ivec2 m_size;
    uint32_t m_levelCount;
    TextureFilter m_filter;
    TextureWrap m_wrap;
    bool m_renderTarget;
};
} // namespace Hellfire::Engine::Graphics
