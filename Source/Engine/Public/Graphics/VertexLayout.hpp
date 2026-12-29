#pragma once

#include "Assertion.hpp"
#include "Graphics/VertexAttribute.hpp"
#include "Graphics/VertexType.hpp"


#include <algorithm>
#include <cstdint>
#include <ranges>
#include <span>
#include <utility>
#include <vector>

namespace Hellfire::Engine::Graphics
{
class VertexLayout final
{
public:
    template<VertexType Vertex>
    [[nodiscard]] static VertexLayout of() noexcept
    {
        return VertexLayout{static_cast<uint32_t>(sizeof(Vertex)), std::vector<VertexAttribute>{std::from_range, Vertex::layout()}};
    }

    VertexLayout(uint32_t stride, std::vector<VertexAttribute> attributes) noexcept
        : m_stride(stride)
        , m_attributes(std::move(attributes))
    {
        std::ranges::sort(m_attributes, {}, &VertexAttribute::semantic);

        HELLFIRE_VERIFY_TERMINATE(std::ranges::adjacent_find(m_attributes, {}, &VertexAttribute::semantic) == m_attributes.end(), "A vertex layout has two attributes with the same semantic");
        for (const VertexAttribute& attribute : m_attributes)
        {
            HELLFIRE_VERIFY_TERMINATE(attribute.size() <= m_stride && attribute.offset() <= m_stride - attribute.size(), "Vertex attribute {} at offset {} does not fit into stride {}", std::to_underlying(attribute.semantic()), attribute.offset(), m_stride);
        }
    }

    [[nodiscard]] uint32_t stride() const noexcept
    {
        return m_stride;
    }

    [[nodiscard]] std::span<const VertexAttribute> attributes() const noexcept
    {
        return m_attributes;
    }

    [[nodiscard]] bool contains(VertexAttribute::Semantic semantic) const noexcept
    {
        return std::ranges::contains(m_attributes, semantic, &VertexAttribute::semantic);
    }

    bool operator==(const VertexLayout& other) const noexcept = default;

private:
    uint32_t m_stride;
    std::vector<VertexAttribute> m_attributes;
};
} // namespace Hellfire::Engine::Graphics
