#pragma once

#include <cstdint>
#include <type_traits>

namespace Hellfire::Engine
{
template<typename Tag>
class ResourceHandle final
{
public:
    constexpr ResourceHandle() noexcept
        : m_index(0)
        , m_generation(0)
    {
    }

    constexpr ResourceHandle(uint32_t index, uint32_t generation) noexcept
        : m_index(index)
        , m_generation(generation)
    {
    }

    [[nodiscard]] constexpr uint32_t index() const noexcept
    {
        return m_index;
    }

    [[nodiscard]] constexpr uint32_t generation() const noexcept
    {
        return m_generation;
    }

    [[nodiscard]] constexpr bool isValid() const noexcept
    {
        return m_generation != 0;
    }

    constexpr bool operator==(const ResourceHandle& other) const noexcept = default;

private:
    uint32_t m_index; // ResourceTable index
    uint32_t m_generation;
};

template<typename T>
struct IsResourceHandle : std::false_type
{
};

template<typename Tag>
struct IsResourceHandle<ResourceHandle<Tag>> : std::true_type
{
};

template<typename T>
concept ResourceHandleType = IsResourceHandle<T>::value;

using TextureHandle = ResourceHandle<struct TextureTag>;
using BufferHandle = ResourceHandle<struct BufferTag>;
using ShaderHandle = ResourceHandle<struct ShaderTag>; // glProgram or 2x(fragment, vertex) VkShaderModule/MTLFunction
using GraphicsPipelineHandle = ResourceHandle<struct GraphicsPipelineTag>;
} // namespace Hellfire::Engine
