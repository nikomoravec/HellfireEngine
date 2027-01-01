#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class ShaderError : uint32_t
{
    INVALID_BYTECODE,
    TRANSLATION_FAILED,
    COMPILATION_FAILED,
    LINKING_FAILED
};
} // namespace Hellfire::Engine::Graphics
