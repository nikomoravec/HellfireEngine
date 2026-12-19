#pragma once

#include "NoCopyNoMove.hpp"
#include "SystemUpdatePhase.hpp"

#include <cstddef>
#include <memory>
#include <span>

namespace enki
{
class TaskScheduler;
class Dependency;
} // namespace enki

namespace Hellfire::Engine
{
class CommandBuffer;
class Input;
class Scene;
class SystemBase;
class Time;

namespace SystemGraphTests
{
class SystemGraphFixture;
}

class SystemGraph final : public NoCopyNoMove
{
    friend Scene;
    friend SystemGraphTests::SystemGraphFixture;

    class Node;

private:
    SystemGraph() noexcept;
    ~SystemGraph();

    void invalidate() noexcept;
    void run(SystemUpdatePhase phase, const Time& time, const Input& input, std::span<CommandBuffer> commandBuffers, std::span<const std::unique_ptr<SystemBase>> systems, enki::TaskScheduler& scheduler) noexcept;

private:
    void rebuild(std::span<const std::unique_ptr<SystemBase>> systems) noexcept;

private:
    std::unique_ptr<Node[]> m_nodes;
    std::unique_ptr<enki::Dependency[]> m_dependencies;
    std::size_t m_nodeCount;
    bool m_valid;
};
} // namespace Hellfire::Engine
