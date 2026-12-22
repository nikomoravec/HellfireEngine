#pragma once

#include <concepts>
#include <initializer_list>

namespace Hellfire::Engine
{
class AnyInitializerList final
{
public:
    template<typename Element>
    operator std::initializer_list<Element>() const noexcept;
};

template<typename Type>
concept ConstructibleFromInitializerList = std::constructible_from<Type, AnyInitializerList>;
} // namespace Hellfire::Engine
