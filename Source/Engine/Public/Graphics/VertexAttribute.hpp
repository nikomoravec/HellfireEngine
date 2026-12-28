#pragma once

#include "Graphics/VertexFormat.hpp"

#include <cstdint>
#include <utility>

namespace Hellfire::Engine::Graphics
{
class VertexAttribute final
{
public:
    enum class Semantic : uint32_t
    {
        POSITION = 0,
        COLOR_0 = 1,
        NORMAL = 2,
        TANGENT = 3,
        TEXCOORD_0 = 4,
        TEXCOORD_1 = 5,
        TEXCOORD_2 = 6,
        TEXCOORD_3 = 7,
        TEXCOORD_4 = 8,
        TEXCOORD_5 = 9,
        TEXCOORD_6 = 10,
        TEXCOORD_7 = 11,
        BLEND_WEIGHTS = 12,
        BLEND_INDICES = 13
    };

    constexpr VertexAttribute(Semantic semantic, VertexFormat format, uint32_t offset) noexcept
        : m_semantic(semantic)
        , m_format(format)
        , m_offset(offset)
    {
    }

    [[nodiscard]] constexpr Semantic semantic() const noexcept
    {
        return m_semantic;
    }

    [[nodiscard]] constexpr VertexFormat format() const noexcept
    {
        return m_format;
    }

    [[nodiscard]] constexpr uint32_t offset() const noexcept
    {
        return m_offset;
    }

    [[nodiscard]] constexpr uint32_t size() const noexcept
    {
        switch (m_format)
        {
        case VertexFormat::FLOAT:
        case VertexFormat::BYTE4_NORMALIZED:
        case VertexFormat::UBYTE4:
        case VertexFormat::UBYTE4_NORMALIZED:
        case VertexFormat::USHORT2_NORMALIZED:
        case VertexFormat::UINT:
            return 4;
        case VertexFormat::FLOAT2:
        case VertexFormat::USHORT4:
        case VertexFormat::USHORT4_NORMALIZED:
            return 8;
        case VertexFormat::FLOAT3:
            return 12;
        case VertexFormat::FLOAT4:
            return 16;
        }

        std::unreachable();
    }

    constexpr bool operator==(const VertexAttribute& other) const noexcept = default;

private:
    Semantic m_semantic;
    VertexFormat m_format;
    uint32_t m_offset;
};
} // namespace Hellfire::Engine::Graphics
