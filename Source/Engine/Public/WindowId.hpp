#pragma once

#include <cstdint>

namespace Hellfire::Engine
{
enum class WindowId : uint32_t
{
};

inline constexpr WindowId INVALID_WINDOW_ID = static_cast<WindowId>(0);
} // namespace Hellfire::Engine
