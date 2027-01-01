#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics::Commands
{
class PushDebugGroup final
{
public:
    constexpr explicit PushDebugGroup(uint32_t firstCharacter) noexcept
        : m_firstCharacter(firstCharacter)
    {
    }

    [[nodiscard]] constexpr uint32_t firstCharacter() const noexcept
    {
        return m_firstCharacter;
    }

private:
    uint32_t m_firstCharacter; // CommandList::debugNames index
};
} // namespace Hellfire::Engine::Graphics::Commands
