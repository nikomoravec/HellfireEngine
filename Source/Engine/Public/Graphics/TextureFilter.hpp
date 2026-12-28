#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class TextureFilter : uint32_t
{
    NEAREST,
    LINEAR,
    TRILINEAR
};
} // namespace Hellfire::Engine::Graphics
