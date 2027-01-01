#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class DrawIndexed final
{
public:
    constexpr DrawIndexed(uint32_t indexCount, uint32_t firstIndex, uint32_t firstVertex) noexcept
        : m_indexCount(indexCount)
        , m_firstIndex(firstIndex)
        , m_firstVertex(firstVertex)
    {
    }

    [[nodiscard]] constexpr uint32_t indexCount() const noexcept
    {
        return m_indexCount;
    }

    [[nodiscard]] constexpr uint32_t firstIndex() const noexcept
    {
        return m_firstIndex;
    }

    [[nodiscard]] constexpr uint32_t firstVertex() const noexcept
    {
        return m_firstVertex;
    }

private:
    uint32_t m_indexCount;
    uint32_t m_firstIndex;
    uint32_t m_firstVertex;
};
} // namespace Hellfire::Engine::Graphics::Commands
