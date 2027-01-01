#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class Draw final
{
public:
    constexpr explicit Draw(uint32_t vertexCount) noexcept
        : m_vertexCount(vertexCount)
    {
    }

    [[nodiscard]] constexpr uint32_t vertexCount() const noexcept
    {
        return m_vertexCount;
    }

private:
    uint32_t m_vertexCount;
};
} // namespace Hellfire::Engine::Graphics::Commands
