#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class TextureState : uint32_t
{
    UNDEFINED,
    COPY_TARGET,
    SHADER_READ,
    COLOR_TARGET,
    DEPTH_READ,
    DEPTH_WRITE,
    PRESENT
};
} // namespace Hellfire::Engine::Graphics
