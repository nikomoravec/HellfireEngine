#include "Graphics/UniqueResource.hpp"
#include "Graphics/RenderDevice.hpp"
#include "ResourceHandle.hpp"

namespace Hellfire::Engine::Graphics
{
void ResourceRetirer<TextureHandle>::retire(RenderDevice& device, TextureHandle texture) noexcept
{
    device.retire(texture);
}

void ResourceRetirer<BufferHandle>::retire(RenderDevice& device, BufferHandle buffer) noexcept
{
    device.retire(buffer);
}

void ResourceRetirer<ShaderHandle>::retire(RenderDevice& device, ShaderHandle shader) noexcept
{
    device.retire(shader);
}

void ResourceRetirer<GraphicsPipelineHandle>::retire(RenderDevice& device, GraphicsPipelineHandle pipeline) noexcept
{
    device.retire(pipeline);
}
} // namespace Hellfire::Engine::Graphics
