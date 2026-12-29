#include "Graphics/GraphicsPipelineDescription.hpp"

#include <utility>

namespace Hellfire::Engine::Graphics
{
GraphicsPipelineDescription::GraphicsPipelineDescription(ShaderHandle shader, VertexLayout vertexLayout, PrimitiveTopology primitiveTopology, CullMode cullMode, std::vector<ColorTarget> colorTargets, std::optional<DepthTarget> depthTarget) noexcept
    : m_shader(shader)
    , m_vertexLayout(std::move(vertexLayout))
    , m_primitiveTopology(primitiveTopology)
    , m_cullMode(cullMode)
    , m_colorTargets(std::move(colorTargets))
    , m_depthTarget(depthTarget)
{
}

ShaderHandle GraphicsPipelineDescription::shader() const noexcept
{
    return m_shader;
}

const VertexLayout& GraphicsPipelineDescription::vertexLayout() const noexcept
{
    return m_vertexLayout;
}

PrimitiveTopology GraphicsPipelineDescription::primitiveTopology() const noexcept
{
    return m_primitiveTopology;
}

CullMode GraphicsPipelineDescription::cullMode() const noexcept
{
    return m_cullMode;
}

std::span<const ColorTarget> GraphicsPipelineDescription::colorTargets() const noexcept
{
    return m_colorTargets;
}

std::optional<DepthTarget> GraphicsPipelineDescription::depthTarget() const noexcept
{
    return m_depthTarget;
}
} // namespace Hellfire::Engine::Graphics
