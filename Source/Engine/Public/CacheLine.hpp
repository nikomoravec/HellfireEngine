#pragma once

#include <cstddef>
#include <new>

namespace Hellfire::Engine
{
#ifdef __cpp_lib_hardware_interference_size
inline constexpr std::size_t CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
#else
inline constexpr std::size_t CACHE_LINE_SIZE = 64;
#endif
} // namespace Hellfire::Engine
