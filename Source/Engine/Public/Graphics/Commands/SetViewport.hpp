#pragma once

#include "glm/ext/vector_int2.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class SetViewport final
{
public:
    constexpr SetViewport(glm::ivec2 position, glm::ivec2 size) noexcept
        : m_position(position)
        , m_size(size)
    {
    }

    [[nodiscard]] constexpr glm::ivec2 position() const noexcept
    {
        return m_position;
    }

    [[nodiscard]] constexpr glm::ivec2 size() const noexcept
    {
        return m_size;
    }

private:
    glm::ivec2 m_position;
    glm::ivec2 m_size;
};
} // namespace Hellfire::Engine::Graphics::Commands
