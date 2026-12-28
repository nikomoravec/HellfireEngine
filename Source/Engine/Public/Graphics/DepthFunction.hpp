#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class DepthFunction : uint32_t
{
    ALWAYS,
    GREATER,
    GREATER_OR_EQUAL
};
} // namespace Hellfire::Engine::Graphics
