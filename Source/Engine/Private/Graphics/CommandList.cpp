#include "Graphics/CommandList.hpp"
#include "Assertion.hpp"

namespace Hellfire::Engine::Graphics
{
CommandList::CommandList() noexcept
    : m_commands()
    , m_colorAttachments()
    , m_uniformBytes()
    , m_uploadBytes()
    , m_debugNames()
    , m_debugState()
{
}

void CommandList::beginRendering(std::span<const ColorAttachment> colors, const std::optional<DepthAttachment>& depth) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot begin rendering before the previous rendering ends");
    HELLFIRE_VERIFY_RETURN_VOID(!colors.empty() || depth.has_value(), "Cannot begin rendering without attachments");

    const auto firstColor = static_cast<uint32_t>(m_colorAttachments.size());
    const auto colorCount = static_cast<uint32_t>(colors.size());

    m_colorAttachments.insert(m_colorAttachments.end(), colors.begin(), colors.end());
    m_commands.push_back(Commands::BeginRendering{firstColor, colorCount, depth});
    m_debugState.beginRendering();
}

void CommandList::endRendering() noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot end rendering that has not begun");

    m_commands.push_back(Commands::EndRendering{});
    m_debugState.endRendering();
}

void CommandList::textureBarrier(TextureHandle texture, TextureState before, TextureState after) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot add a texture barrier during rendering");

    m_commands.push_back(Commands::TextureBarrier{texture, before, after});
}

void CommandList::bufferBarrier(BufferHandle buffer, BufferState before, BufferState after) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot add a buffer barrier during rendering");

    m_commands.push_back(Commands::BufferBarrier{buffer, before, after});
}

void CommandList::setViewport(glm::ivec2 position, glm::ivec2 size) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a viewport outside of rendering");

    m_commands.push_back(Commands::SetViewport{position, size});
}

void CommandList::setScissor(glm::ivec2 position, glm::ivec2 size) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a scissor outside of rendering");

    m_commands.push_back(Commands::SetScissor{position, size});
}

void CommandList::setPipeline(GraphicsPipelineHandle pipeline) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a pipeline outside of rendering");

    m_commands.push_back(Commands::SetPipeline{pipeline});
    m_debugState.setPipeline();
}

void CommandList::setVertexBuffer(BufferHandle buffer) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a vertex buffer outside of rendering");

    m_commands.push_back(Commands::SetVertexBuffer{buffer});
}

void CommandList::setIndexBuffer(BufferHandle buffer, IndexFormat format) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set an index buffer outside of rendering");

    m_commands.push_back(Commands::SetIndexBuffer{buffer, format});
    m_debugState.setIndexBuffer();
}

void CommandList::setTexture(uint32_t binding, TextureHandle texture) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a texture outside of rendering");

    m_commands.push_back(Commands::SetTexture{binding, texture});
}

void CommandList::setUniformFromBytes(uint32_t binding, std::span<const std::byte> bytes) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot set a uniform outside of rendering");
    HELLFIRE_VERIFY_RETURN_VOID(!bytes.empty() && bytes.size() <= MAXIMUM_UNIFORM_SIZE, "A uniform must have from 1 to {} bytes, got {}", MAXIMUM_UNIFORM_SIZE, bytes.size());

    const std::size_t firstByte = append(m_uniformBytes, bytes, UNIFORM_ALIGNMENT);
    m_commands.push_back(Commands::SetUniform{binding, static_cast<uint32_t>(firstByte), static_cast<uint32_t>(bytes.size())});
}

void CommandList::draw(uint32_t vertexCount) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot draw outside of rendering");
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isPipelineSet(), "Cannot draw without a pipeline");

    m_commands.push_back(Commands::Draw{vertexCount});
}

void CommandList::drawIndexed(uint32_t indexCount, uint32_t firstIndex, uint32_t firstVertex) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isRendering(), "Cannot draw outside of rendering");
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isPipelineSet(), "Cannot draw without a pipeline");
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isIndexBufferSet(), "Cannot draw indexed vertices without an index buffer");

    m_commands.push_back(Commands::DrawIndexed{indexCount, firstIndex, firstVertex});
}

void CommandList::uploadBuffer(BufferHandle buffer, std::size_t offset, std::span<const std::byte> bytes) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot upload a buffer during rendering");
    HELLFIRE_VERIFY_RETURN_VOID(!bytes.empty(), "Cannot upload an empty range to a buffer");

    const std::size_t firstByte = append(m_uploadBytes, bytes, BUFFER_UPLOAD_ALIGNMENT);
    m_commands.push_back(Commands::UploadBuffer{buffer, offset, firstByte, bytes.size()});
}

void CommandList::uploadTexture(TextureHandle texture, uint32_t level, std::span<const std::byte> bytes) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot upload a texture during rendering");
    HELLFIRE_VERIFY_RETURN_VOID(!bytes.empty(), "Cannot upload an empty texture level");

    const std::size_t firstByte = append(m_uploadBytes, bytes, TEXTURE_UPLOAD_ALIGNMENT);
    m_commands.push_back(Commands::UploadTexture{texture, level, firstByte, bytes.size()});
}

void CommandList::copyBuffer(BufferHandle source, BufferHandle target, std::size_t size) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(!m_debugState.isRendering(), "Cannot copy a buffer during rendering");
    HELLFIRE_VERIFY_RETURN_VOID(source != target, "Cannot copy a buffer to itself");
    HELLFIRE_VERIFY_RETURN_VOID(size > 0, "Cannot copy an empty range of a buffer");

    m_commands.push_back(Commands::CopyBuffer{source, target, size});
}

void CommandList::pushDebugGroup(std::string_view name) noexcept
{
    const auto firstCharacter = static_cast<uint32_t>(m_debugNames.size());

    m_debugNames.insert(m_debugNames.end(), name.begin(), name.end());
    m_debugNames.push_back('\0');
    m_commands.push_back(Commands::PushDebugGroup{firstCharacter});
    m_debugState.pushDebugGroup();
}

void CommandList::popDebugGroup() noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(m_debugState.isInsideDebugGroup(), "Cannot pop a debug group that was not pushed");

    m_commands.push_back(Commands::PopDebugGroup{});
    m_debugState.popDebugGroup();
}

void CommandList::reset() noexcept
{
    m_commands.clear();
    m_colorAttachments.clear();
    m_uniformBytes.clear();
    m_uploadBytes.clear();
    m_uploadBytes.shrink_to_fit();
    m_debugNames.clear();
    m_debugState = DebugState{};
}

bool CommandList::isComplete() const noexcept
{
    return !m_debugState.isRendering() && !m_debugState.isInsideDebugGroup();
}

std::span<const RenderCommand> CommandList::commands() const noexcept
{
    return m_commands;
}

std::span<const ColorAttachment> CommandList::colorAttachments() const noexcept
{
    return m_colorAttachments;
}

std::span<const std::byte> CommandList::uniformBytes() const noexcept
{
    return m_uniformBytes;
}

std::span<const std::byte> CommandList::uploadBytes() const noexcept
{
    return m_uploadBytes;
}

std::span<const char> CommandList::debugNames() const noexcept
{
    return m_debugNames;
}

std::size_t CommandList::append(std::vector<std::byte>& target, std::span<const std::byte> bytes, std::size_t alignment) noexcept
{
    const std::size_t firstByte = Std140::align(target.size(), alignment);

    target.resize(firstByte);
    target.insert(target.end(), bytes.begin(), bytes.end());

    return firstByte;
}
} // namespace Hellfire::Engine::Graphics
