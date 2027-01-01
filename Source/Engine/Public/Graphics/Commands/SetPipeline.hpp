#pragma once

#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics::Commands
{
class SetPipeline final
{
public:
    constexpr explicit SetPipeline(GraphicsPipelineHandle pipeline) noexcept
        : m_pipeline(pipeline)
    {
    }

    [[nodiscard]] constexpr GraphicsPipelineHandle pipeline() const noexcept
    {
        return m_pipeline;
    }

private:
    GraphicsPipelineHandle m_pipeline;
};
} // namespace Hellfire::Engine::Graphics::Commands
