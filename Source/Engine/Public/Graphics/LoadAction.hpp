#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class LoadAction : uint32_t
{
    LOAD,
    CLEAR,
    DONT_CARE
};
} // namespace Hellfire::Engine::Graphics
