#include "Graphics/VertexLayout.hpp"

#include "Assertion.hpp"

#include <algorithm>
#include <utility>

namespace Hellfire::Engine::Graphics
{
VertexLayout::VertexLayout(uint32_t stride, std::vector<VertexAttribute> attributes) noexcept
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

uint32_t VertexLayout::stride() const noexcept
{
    return m_stride;
}

std::span<const VertexAttribute> VertexLayout::attributes() const noexcept
{
    return m_attributes;
}

bool VertexLayout::contains(VertexAttribute::Semantic semantic) const noexcept
{
    return std::ranges::contains(m_attributes, semantic, &VertexAttribute::semantic);
}
} // namespace Hellfire::Engine::Graphics
