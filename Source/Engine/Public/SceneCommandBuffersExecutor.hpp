#pragma once

#include "CommandBuffer.hpp"
#include "NoCopyNoMove.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <utility>
#include <vector>

namespace Hellfire::Engine
{
class Scene;

class SceneCommandBuffersExecutor final : public NoCopyNoMove
{
public:
    SceneCommandBuffersExecutor() noexcept;

    void resize(uint32_t threadCount) noexcept;
    [[nodiscard]] std::span<CommandBuffer> buffers() noexcept;
    void apply(Scene& scene) noexcept;

private:
    std::unique_ptr<CommandBuffer[]> m_buffers;
    uint32_t m_count;
    std::vector<std::pair<CommandBuffer*, size_t>> m_order;
};
} // namespace Hellfire::Engine
