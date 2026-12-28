#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class TextureWrap : uint32_t
{
    REPEAT,
    CLAMP_TO_EDGE
};
} // namespace Hellfire::Engine::Graphics
