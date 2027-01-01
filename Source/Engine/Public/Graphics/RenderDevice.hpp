#pragma once

#include "Graphics/CommandQueue.hpp"
#include "Graphics/GraphicsPipelineDescription.hpp"
#include "Graphics/GraphicsPipelineError.hpp"
#include "Graphics/ShaderError.hpp"
#include "Graphics/Swapchain.hpp"
#include "Graphics/TextureDescription.hpp"
#include "Graphics/UniqueResource.hpp"

#include "NoCopyNoMove.hpp"
#include "ResourceHandle.hpp"

#include "glm/ext/vector_int2.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>

namespace Hellfire::Engine
{
class Window;
}

namespace Hellfire::Engine::Graphics
{
class RenderDevice : public NoCopyNoMove
{
public:
    virtual ~RenderDevice();

    [[nodiscard]] virtual std::unique_ptr<Swapchain> createSwapchain(const Window& window) noexcept = 0;
    [[nodiscard]] virtual UniqueTexture createTexture(const TextureDescription& description) noexcept = 0;
    [[nodiscard]] virtual UniqueBuffer createBuffer(std::size_t size) noexcept = 0;
    [[nodiscard]] virtual std::expected<UniqueShader, ShaderError> createShader(std::span<const uint32_t> vertexSpirvBytecode, std::span<const uint32_t> fragmentSpirvBytecode) noexcept = 0;
    [[nodiscard]] virtual std::expected<UniqueGraphicsPipeline, GraphicsPipelineError> createPipeline(const GraphicsPipelineDescription& description) noexcept = 0;

    virtual void retire(TextureHandle texture) noexcept = 0;
    virtual void retire(BufferHandle buffer) noexcept = 0;
    virtual void retire(ShaderHandle shader) noexcept = 0;
    virtual void retire(GraphicsPipelineHandle pipeline) noexcept = 0;

    [[nodiscard]] virtual CommandQueue& graphicsQueue() noexcept = 0;
    [[nodiscard]] virtual CommandQueue& transferQueue() noexcept = 0;

    [[nodiscard]] virtual uint32_t readPixel(TextureHandle texture, glm::ivec2 position) noexcept = 0;
    virtual void waitIdle() noexcept = 0;
};
} // namespace Hellfire::Engine::Graphics
