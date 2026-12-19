#pragma once

#include "UUIDv4.hpp"

#include "entt/entity/fwd.hpp"

#include <variant>

namespace Hellfire::Engine
{
using EntityReference = std::variant<entt::entity, UUIDv4>;
} // namespace Hellfire::Engine
