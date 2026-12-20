#pragma once

#include <cstdint>

namespace Hellfire::Engine
{
enum class SystemUpdatePhase : uint32_t
{
    FIXED_UPDATE,
    POST_FIXED_UPDATE,
    UPDATE,
    POST_UPDATE
};
} // namespace Hellfire::Engine
