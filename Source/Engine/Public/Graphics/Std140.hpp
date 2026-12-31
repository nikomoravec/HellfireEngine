#pragma once

#include "StaticOnly.hpp"

#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <type_traits>

namespace Hellfire::Engine::Graphics
{
static_assert(sizeof(glm::vec3) == 3 * sizeof(float));

template<typename T>
struct Std140Alignment;

template<>
struct Std140Alignment<float> : std::integral_constant<std::size_t, 4>
{
};

template<>
struct Std140Alignment<int32_t> : std::integral_constant<std::size_t, 4>
{
};

template<>
struct Std140Alignment<uint32_t> : std::integral_constant<std::size_t, 4>
{
};

template<>
struct Std140Alignment<glm::vec2> : std::integral_constant<std::size_t, 8>
{
};

template<>
struct Std140Alignment<glm::vec3> : std::integral_constant<std::size_t, 16>
{
};

template<>
struct Std140Alignment<glm::vec4> : std::integral_constant<std::size_t, 16>
{
};

template<>
struct Std140Alignment<glm::mat4> : std::integral_constant<std::size_t, 16>
{
};

template<typename T>
concept Std140Type = requires { Std140Alignment<T>::value; };

class Std140 final : public StaticOnly
{
public:
    static constexpr std::size_t BLOCK_ALIGNMENT = 16;

    [[nodiscard]] static constexpr std::size_t align(std::size_t offset, std::size_t alignment) noexcept
    {
        return (offset + alignment - 1) / alignment * alignment;
    }

    template<Std140Type... Ts>
    [[nodiscard]] static constexpr std::size_t size() noexcept
    {
        std::size_t end = 0;
        ((end = align(end, Std140Alignment<Ts>::value) + sizeof(Ts)), ...);

        return align(end, BLOCK_ALIGNMENT);
    }

    template<Std140Type... Ts> requires(sizeof...(Ts) > 0)
    [[nodiscard]] static std::array<std::byte, size<Ts...>()> pack(const Ts&... values) noexcept
    {
        std::array<std::byte, size<Ts...>()> bytes{};
        std::size_t end = 0;
        ((end = write(bytes, end, values)), ...);

        return bytes;
    }

private:
    template<Std140Type T>
    static std::size_t write(std::span<std::byte> bytes, std::size_t end, const T& value) noexcept
    {
        const std::size_t offset = align(end, Std140Alignment<T>::value);
        std::memcpy(bytes.data() + offset, &value, sizeof(T));

        return offset + sizeof(T);
    }
};
} // namespace Hellfire::Engine::Graphics
