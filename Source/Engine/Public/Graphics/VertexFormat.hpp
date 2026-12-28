#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class VertexFormat : uint32_t
{
    FLOAT,
    FLOAT2,
    FLOAT3,
    FLOAT4,
    BYTE4_NORMALIZED,
    UBYTE4,
    UBYTE4_NORMALIZED,
    USHORT2_NORMALIZED,
    USHORT4,
    USHORT4_NORMALIZED,
    UINT
};
} // namespace Hellfire::Engine::Graphics
