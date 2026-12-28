#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class TextureFormat : uint32_t
{
    BGRA8,
    BGRA8_SRGB,
    RGBA8,
    RGBA8_SRGB,
    RGBA16F,
    R32UI,
    R8,
    DEPTH32F
};
} // namespace Hellfire::Engine::Graphics
