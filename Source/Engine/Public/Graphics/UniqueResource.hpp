#pragma once

#include "NoCopy.hpp"
#include "ResourceHandle.hpp"

#include <utility>

namespace Hellfire::Engine::Graphics
{
class RenderDevice;

template<ResourceHandleType HandleType>
class ResourceRetirer;

template<>
class ResourceRetirer<TextureHandle> final
{
public:
    static void retire(RenderDevice& device, TextureHandle texture) noexcept;
};

template<>
class ResourceRetirer<BufferHandle> final
{
public:
    static void retire(RenderDevice& device, BufferHandle buffer) noexcept;
};

template<>
class ResourceRetirer<ShaderHandle> final
{
public:
    static void retire(RenderDevice& device, ShaderHandle shader) noexcept;
};

template<>
class ResourceRetirer<GraphicsPipelineHandle> final
{
public:
    static void retire(RenderDevice& device, GraphicsPipelineHandle pipeline) noexcept;
};

template<ResourceHandleType HandleType>
class UniqueResource final : public NoCopy
{
public:
    UniqueResource() noexcept
        : m_device(nullptr)
        , m_handle()
    {
    }

    UniqueResource(RenderDevice& device, HandleType handle) noexcept
        : m_device(&device)
        , m_handle(handle)
    {
    }

    UniqueResource(UniqueResource&& other) noexcept
        : m_device(std::exchange(other.m_device, nullptr))
        , m_handle(std::exchange(other.m_handle, HandleType{}))
    {
    }

    ~UniqueResource()
    {
        retire();
    }

    [[nodiscard]] HandleType handle() const noexcept
    {
        return m_handle;
    }

    UniqueResource& operator=(UniqueResource&& other) noexcept
    {
        if (this != &other)
        {
            retire();

            m_device = std::exchange(other.m_device, nullptr);
            m_handle = std::exchange(other.m_handle, HandleType{});
        }

        return *this;
    }

    void retire() noexcept
    {
        if (m_handle.isValid())
        {
            ResourceRetirer<HandleType>::retire(*std::exchange(m_device, nullptr), std::exchange(m_handle, HandleType{}));
        }
    }

private:
    RenderDevice* m_device;
    HandleType m_handle;
};

using UniqueTexture = UniqueResource<TextureHandle>;
using UniqueBuffer = UniqueResource<BufferHandle>;
using UniqueShader = UniqueResource<ShaderHandle>;
using UniqueGraphicsPipeline = UniqueResource<GraphicsPipelineHandle>;
} // namespace Hellfire::Engine::Graphics
