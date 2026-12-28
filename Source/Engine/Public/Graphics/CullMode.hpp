#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class CullMode : uint32_t
{
    NONE,
    FRONT,
    BACK
};
} // namespace Hellfire::Engine::Graphics
