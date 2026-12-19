#pragma once

#include "Components/GlobalTransform.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"
#include "System.hpp"
#include "SystemBase.hpp"

namespace Hellfire::Engine
{
class TransformPropagationSystem final : public System<TransformPropagationSystem, const Components::Transform, const Components::Hierarchy, Components::GlobalTransform>
{
public:
    TransformPropagationSystem() noexcept;

    SystemUpdatePhase phase() const noexcept override;

    uint32_t workSize() const noexcept override;
    void tickRange(const Time& time, const Input& input, CommandBuffer& commands, uint32_t first, uint32_t last) noexcept override;

private:
    void propagate(entt::entity entity, const glm::dmat4& parentMatrix, bool parentChanged) noexcept;
};
} // namespace Hellfire::Engine
