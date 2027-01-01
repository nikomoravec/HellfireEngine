#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class GraphicsPipelineError : uint32_t
{
    INVALID_SHADER,
    INCOMPATIBLE_VERTEX_LAYOUT,
    UNSUPPORTED_FORMAT,
    CREATION_FAILED
};
} // namespace Hellfire::Engine::Graphics
