#include "SystemGraph.hpp"

#include "Assertion.hpp"
#include "CacheLine.hpp"
#include "CommandBuffer.hpp"
#include "SystemBase.hpp"

#include "TaskScheduler.h"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <ranges>
#include <vector>

namespace Hellfire::Engine
{
class alignas(CACHE_LINE_SIZE) SystemGraph::Node final : public enki::ITaskSet
{
    class Preparation final : public enki::ICompletable
    {
    public:
        explicit Preparation(Node& node) noexcept
            : m_node(node)
        {
        }

    private:
        void OnDependenciesComplete(enki::TaskScheduler* scheduler, uint32_t threadNumber) override
        {
            m_node.m_SetSize = m_node.m_system->workSize();
            enki::ICompletable::OnDependenciesComplete(scheduler, threadNumber);
        }

    private:
        Node& m_node;
    };

public:
    Node() noexcept
        : m_system(nullptr)
        , m_index(0)
        , m_dependencies()
        , m_preparation(*this)
        , m_preparationDependency()
        , m_time(nullptr)
        , m_input(nullptr)
        , m_commandBuffers()
    {
    }

    void ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber) override
    {
        CommandBuffer& commands = m_commandBuffers[threadNumber];
        commands.beginSegment(m_index, range.start);
        m_system->tickRange(*m_time, *m_input, commands, range.start, range.end);
    }

    void bind(SystemBase& system, uint32_t index) noexcept
    {
        m_system = &system;
        m_index = index;
    }

    [[nodiscard]] SystemUpdatePhase phase() const noexcept
    {
        return m_system->phase();
    }

    void declareAccess(SystemFlow& flow) noexcept
    {
        m_system->declareAccess(flow);
    }

    void prepare(const Time& time, const Input& input, std::span<CommandBuffer> commandBuffers) noexcept
    {
        m_time = &time;
        m_input = &input;
        m_commandBuffers = commandBuffers;

        // enkiTS completes an empty set without calling ExecuteRange and still releases its dependents
        if (isRoot())
        {
            m_SetSize = m_system->workSize();
        }

        m_MinRange = std::max(m_system->minimumRangeSize(), 1u);
    }

    void dependOn(std::span<enki::Dependency> dependencies, std::span<const Node* const> parents) noexcept
    {
        m_dependencies = dependencies;
        for (std::size_t index = 0; index < parents.size(); index++)
        {
            m_preparation.SetDependency(m_dependencies[index], parents[index]);
        }

        if (!isRoot())
        {
            SetDependency(m_preparationDependency, &m_preparation);
        }
    }

    [[nodiscard]] bool isRoot() const noexcept
    {
        return m_dependencies.empty();
    }

private:
    SystemBase* m_system;
    uint32_t m_index;
    std::span<enki::Dependency> m_dependencies;
    Preparation m_preparation;
    enki::Dependency m_preparationDependency;
    const Time* m_time;
    const Input* m_input;
    std::span<CommandBuffer> m_commandBuffers;
};

SystemGraph::SystemGraph() noexcept
    : m_nodes()
    , m_dependencies()
    , m_nodeCount(0)
    , m_valid(false)
{
}

SystemGraph::~SystemGraph() = default;

void SystemGraph::invalidate() noexcept
{
    m_valid = false;
}

void SystemGraph::run(SystemUpdatePhase phase, const Time& time, const Input& input, std::span<CommandBuffer> commandBuffers, std::span<const std::unique_ptr<SystemBase>> systems, enki::TaskScheduler& scheduler) noexcept
{
    if (!m_valid)
    {
        rebuild(systems);
    }

    HELLFIRE_VERIFY_RETURN_VOID(systems.size() == m_nodeCount, "SystemGraph was not invalidated after its systems changed");
    HELLFIRE_VERIFY_RETURN_VOID(commandBuffers.size() == scheduler.GetNumTaskThreads(), "Expected one command buffer per task thread, got {} for {} threads", commandBuffers.size(), scheduler.GetNumTaskThreads());

    const std::span<Node> nodes{m_nodes.get(), m_nodeCount};
    const auto phaseNodes = std::ranges::equal_range(nodes, phase, {}, &Node::phase);

    for (Node& node : phaseNodes)
    {
        node.prepare(time, input, commandBuffers);
    }

    for (Node& node : phaseNodes | std::views::filter(&Node::isRoot))
    {
        scheduler.AddTaskSetToPipe(&node);
    }

    for (Node& node : phaseNodes)
    {
        scheduler.WaitforTask(&node, node.m_Priority);
    }
}

void SystemGraph::rebuild(std::span<const std::unique_ptr<SystemBase>> systems) noexcept
{
    std::vector<SystemBase*> ordered;
    ordered.reserve(systems.size());
    std::ranges::transform(systems, std::back_inserter(ordered), [](const std::unique_ptr<SystemBase>& system) { return system.get(); });
    std::ranges::stable_sort(ordered, {}, &SystemBase::phase);

    m_nodes = std::make_unique<Node[]>(ordered.size());
    m_nodeCount = ordered.size();
    for (std::size_t index = 0; index < m_nodeCount; index++)
    {
        m_nodes[index].bind(*ordered[index], static_cast<uint32_t>(index));
    }

    const std::span<Node> nodes{m_nodes.get(), m_nodeCount};
    std::vector<const Node*> parents;
    std::vector<std::size_t> parentCounts(m_nodeCount);
    for (const SystemUpdatePhase phase : magic_enum::enum_values<SystemUpdatePhase>())
    {
        const auto [phaseBegin, phaseEnd] = std::ranges::equal_range(nodes, phase, {}, &Node::phase);
        const std::span<Node> phaseNodes{phaseBegin, phaseEnd};
        const auto phaseFirst = static_cast<std::size_t>(phaseBegin - nodes.begin());

        SystemFlow flow{};
        for (std::size_t vertex = 0; vertex < phaseNodes.size(); vertex++)
        {
            flow.bind(static_cast<entt::id_type>(vertex));
            phaseNodes[vertex].declareAccess(flow);
            HELLFIRE_VERIFY_TERMINATE(flow.size() == vertex + 1, "System {} must only declare access, not bind tasks", ordered[phaseFirst + vertex]->type());
        }

        const SystemFlow::graph_type graph = flow.graph();
        for (std::size_t vertex = 0; vertex < phaseNodes.size(); vertex++)
        {
            for (const auto [parent, child] : graph.in_edges(vertex))
            {
                parents.push_back(&phaseNodes[parent]);
                parentCounts[phaseFirst + vertex]++;
            }
        }
    }

    m_dependencies = std::make_unique<enki::Dependency[]>(parents.size());
    const std::span<enki::Dependency> dependencies{m_dependencies.get(), parents.size()};
    const std::span<const Node* const> allParents{parents};
    std::size_t first = 0;
    for (std::size_t index = 0; index < m_nodeCount; index++)
    {
        const std::size_t count = parentCounts[index];
        m_nodes[index].dependOn(dependencies.subspan(first, count), allParents.subspan(first, count));
        first += count;
    }

    m_valid = true;
}
} // namespace Hellfire::Engine
