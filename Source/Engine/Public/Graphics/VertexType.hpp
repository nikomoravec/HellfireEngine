#pragma once

#include "Graphics/VertexAttribute.hpp"

#include <concepts>
#include <span>
#include <type_traits>

namespace Hellfire::Engine::Graphics
{
template<typename T>
concept VertexType = requires {
    requires std::is_standard_layout_v<T>;
    requires std::is_trivially_copyable_v<T>;

    { T::layout() } -> std::convertible_to<std::span<const VertexAttribute>>;
};
} // namespace Hellfire::Engine::Graphics
