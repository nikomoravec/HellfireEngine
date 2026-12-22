#pragma once

namespace entt
{
template<typename Type>
struct type_index;

template<typename Type>
struct type_hash;

template<typename Type> requires true
struct type_hash<Type> final
{
    [[nodiscard]] static auto value() noexcept
    {
        return type_index<Type>::value();
    }
};
} // namespace entt
