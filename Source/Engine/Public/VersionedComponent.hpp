#pragma once

#include <concepts>
#include <cstdint>

namespace Hellfire::Engine
{
// The version only grows: assignment must bump it and equality must ignore it, otherwise a change can go unnoticed
template<typename Type>
concept VersionedComponent = std::default_initializable<Type> && std::equality_comparable<Type> && requires(const Type& component) {
    { component.version() } noexcept -> std::same_as<uint32_t>;
    requires []
    {
        const Type original{};

        Type copied{original};
        copied = original;

        Type moved{original};
        moved = Type{original};

        return copied.version() > original.version() && copied == original && moved.version() > original.version() && moved == original;
    }();
};
} // namespace Hellfire::Engine
