#pragma once

#include "Graphics/VertexAttribute.hpp"
#include "Graphics/VertexType.hpp"

#include <cstdint>
#include <ranges>
#include <span>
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

    VertexLayout(uint32_t stride, std::vector<VertexAttribute> attributes) noexcept;

    [[nodiscard]] uint32_t stride() const noexcept;
    [[nodiscard]] std::span<const VertexAttribute> attributes() const noexcept;
    [[nodiscard]] bool contains(VertexAttribute::Semantic semantic) const noexcept;

    bool operator==(const VertexLayout& other) const noexcept = default;

private:
    uint32_t m_stride;
    std::vector<VertexAttribute> m_attributes;
};
} // namespace Hellfire::Engine::Graphics
