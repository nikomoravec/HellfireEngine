#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class BufferState : uint32_t
{
    UNDEFINED,
    COPY_SOURCE,
    COPY_TARGET,
    VERTEX_READ,
    INDEX_READ
};
} // namespace Hellfire::Engine::Graphics
