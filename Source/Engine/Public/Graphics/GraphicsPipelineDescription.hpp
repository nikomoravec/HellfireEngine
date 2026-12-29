#pragma once

#include "Graphics/ColorTarget.hpp"
#include "Graphics/CullMode.hpp"
#include "Graphics/DepthTarget.hpp"
#include "Graphics/PrimitiveTopology.hpp"
#include "Graphics/VertexLayout.hpp"
#include "ResourceHandle.hpp"

#include <optional>
#include <span>
#include <vector>

namespace Hellfire::Engine::Graphics
{
class GraphicsPipelineDescription final
{
public:
    GraphicsPipelineDescription(ShaderHandle shader, VertexLayout vertexLayout, PrimitiveTopology primitiveTopology, CullMode cullMode, std::vector<ColorTarget> colorTargets, std::optional<DepthTarget> depthTarget) noexcept;

    [[nodiscard]] ShaderHandle shader() const noexcept;
    [[nodiscard]] const VertexLayout& vertexLayout() const noexcept;
    [[nodiscard]] PrimitiveTopology primitiveTopology() const noexcept;
    [[nodiscard]] CullMode cullMode() const noexcept;
    [[nodiscard]] std::span<const ColorTarget> colorTargets() const noexcept;
    [[nodiscard]] std::optional<DepthTarget> depthTarget() const noexcept;

    bool operator==(const GraphicsPipelineDescription& other) const noexcept = default;

private:
    ShaderHandle m_shader;
    VertexLayout m_vertexLayout;
    PrimitiveTopology m_primitiveTopology;
    CullMode m_cullMode;
    std::vector<ColorTarget> m_colorTargets;
    std::optional<DepthTarget> m_depthTarget;
};
} // namespace Hellfire::Engine::Graphics
