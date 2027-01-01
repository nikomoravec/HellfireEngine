#pragma once

#include "Graphics/BufferState.hpp"
#include "Graphics/ColorAttachment.hpp"
#include "Graphics/DepthAttachment.hpp"
#include "Graphics/IndexFormat.hpp"
#include "Graphics/RenderCommand.hpp"
#include "Graphics/Std140.hpp"
#include "Graphics/TextureState.hpp"

#include "NoCopyNoMove.hpp"
#include "ResourceHandle.hpp"

#include "glm/ext/vector_int2.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Hellfire::Engine::Graphics
{
class CommandList final : NoCopyNoMove
{
public:
    static constexpr std::size_t MAXIMUM_UNIFORM_SIZE = 16 * 1024;
    static constexpr std::size_t UNIFORM_ALIGNMENT = 256;
    static constexpr std::size_t BUFFER_UPLOAD_ALIGNMENT = 4;
    static constexpr std::size_t TEXTURE_UPLOAD_ALIGNMENT = 16;

    CommandList() noexcept;

    void beginRendering(std::span<const ColorAttachment> colors, const std::optional<DepthAttachment>& depth) noexcept;
    void endRendering() noexcept;

    void textureBarrier(TextureHandle texture, TextureState before, TextureState after) noexcept;
    void bufferBarrier(BufferHandle buffer, BufferState before, BufferState after) noexcept;

    void setViewport(glm::ivec2 position, glm::ivec2 size) noexcept;
    void setScissor(glm::ivec2 position, glm::ivec2 size) noexcept;
    void setPipeline(GraphicsPipelineHandle pipeline) noexcept;
    void setVertexBuffer(BufferHandle buffer) noexcept;
    void setIndexBuffer(BufferHandle buffer, IndexFormat format) noexcept;
    void setTexture(uint32_t binding, TextureHandle texture) noexcept;
    void setUniformFromBytes(uint32_t binding, std::span<const std::byte> bytes) noexcept;

    template<Std140Type... Ts> requires(sizeof...(Ts) > 0)
    void setUniform(uint32_t binding, const Ts&... values) noexcept
    {
        setUniformFromBytes(binding, Std140::pack(values...));
    }

    void draw(uint32_t vertexCount) noexcept;
    void drawIndexed(uint32_t indexCount, uint32_t firstIndex, uint32_t firstVertex) noexcept;

    void uploadBuffer(BufferHandle buffer, std::size_t offset, std::span<const std::byte> bytes) noexcept;
    void uploadTexture(TextureHandle texture, uint32_t level, std::span<const std::byte> bytes) noexcept;
    void copyBuffer(BufferHandle source, BufferHandle target, std::size_t size) noexcept;

    void pushDebugGroup(std::string_view name) noexcept;
    void popDebugGroup() noexcept;

    void reset() noexcept;

    [[nodiscard]] bool isComplete() const noexcept;
    [[nodiscard]] std::span<const RenderCommand> commands() const noexcept;
    [[nodiscard]] std::span<const ColorAttachment> colorAttachments() const noexcept;
    [[nodiscard]] std::span<const std::byte> uniformBytes() const noexcept;
    [[nodiscard]] std::span<const std::byte> uploadBytes() const noexcept;
    [[nodiscard]] std::span<const char> debugNames() const noexcept;

private:
    class DebugState final
    {
    public:
        constexpr DebugState() noexcept
            : m_debugGroupDepth(0)
            , m_rendering(false)
            , m_pipelineSet(false)
            , m_indexBufferSet(false)
        {
        }

        constexpr void beginRendering() noexcept
        {
            m_rendering = true;
            m_pipelineSet = false;
            m_indexBufferSet = false;
        }

        constexpr void endRendering() noexcept
        {
            m_rendering = false;
        }

        constexpr void setPipeline() noexcept
        {
            m_pipelineSet = true;
        }

        constexpr void setIndexBuffer() noexcept
        {
            m_indexBufferSet = true;
        }

        constexpr void pushDebugGroup() noexcept
        {
            ++m_debugGroupDepth;
        }

        constexpr void popDebugGroup() noexcept
        {
            --m_debugGroupDepth;
        }

        [[nodiscard]] constexpr bool isRendering() const noexcept
        {
            return m_rendering;
        }

        [[nodiscard]] constexpr bool isPipelineSet() const noexcept
        {
            return m_pipelineSet;
        }

        [[nodiscard]] constexpr bool isIndexBufferSet() const noexcept
        {
            return m_indexBufferSet;
        }

        [[nodiscard]] constexpr bool isInsideDebugGroup() const noexcept
        {
            return m_debugGroupDepth > 0;
        }

    private:
        uint32_t m_debugGroupDepth;
        bool m_rendering;
        bool m_pipelineSet;
        bool m_indexBufferSet;
    };

private:
    [[nodiscard]] static std::size_t append(std::vector<std::byte>& target, std::span<const std::byte> bytes, std::size_t alignment) noexcept;

    std::vector<RenderCommand> m_commands;
    std::vector<ColorAttachment> m_colorAttachments;
    std::vector<std::byte> m_uniformBytes;
    std::vector<std::byte> m_uploadBytes;
    std::vector<char> m_debugNames; // null-terminated, one after another
    DebugState m_debugState;
};
} // namespace Hellfire::Engine::Graphics
