#include "SystemGraph.hpp"

#include "Assertion.hpp"
#include "SystemBase.hpp"

#include "TaskScheduler.h"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <memory>
#include <new>
#include <ranges>
#include <vector>

namespace Hellfire::Engine
{
#ifdef __cpp_lib_hardware_interference_size
constexpr std::size_t CACHE_LINE_SIZE = std::hardware_destructive_interference_size;
#else
constexpr std::size_t CACHE_LINE_SIZE = 64;
#endif

class alignas(CACHE_LINE_SIZE) SystemGraph::Node final : public enki::ITaskSet
{
public:
    Node() noexcept
        : m_system(nullptr)
        , m_dependencies()
    {
    }

    void ExecuteRange(enki::TaskSetPartition range, uint32_t) override
    {
        m_system->tickRange(range.start, range.end);
    }

    void bind(SystemBase& system) noexcept
    {
        m_system = &system;
    }

    [[nodiscard]] SystemUpdatePhase phase() const noexcept
    {
        return m_system->phase();
    }

    void declareAccess(SystemFlow& flow) noexcept
    {
        m_system->declareAccess(flow);
    }

    void prepare() noexcept
    {
        // enkiTS completes an empty set without calling ExecuteRange and still releases its dependents
        m_SetSize = m_system->workSize();
    }

    void dependOn(std::span<enki::Dependency> dependencies, std::span<const Node* const> parents) noexcept
    {
        m_dependencies = dependencies;
        for (std::size_t index = 0; index < parents.size(); index++)
        {
            SetDependency(m_dependencies[index], parents[index]);
        }
    }

    [[nodiscard]] bool isRoot() const noexcept
    {
        return m_dependencies.empty();
    }

private:
    SystemBase* m_system;
    std::span<enki::Dependency> m_dependencies;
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

void SystemGraph::run(std::span<const std::unique_ptr<SystemBase>> systems, enki::TaskScheduler& scheduler) noexcept
{
    if (!m_valid)
    {
        rebuild(systems);
    }

    HELLFIRE_VERIFY_RETURN_VOID(systems.size() == m_nodeCount, "SystemGraph was not invalidated after its systems changed");

    const std::span<Node> nodes{m_nodes.get(), m_nodeCount};
    for (const SystemUpdatePhase phase : magic_enum::enum_values<SystemUpdatePhase>())
    {
        const auto phaseNodes = std::ranges::equal_range(nodes, phase, {}, &Node::phase);

        for (Node& node : phaseNodes)
        {
            node.prepare();
        }

        for (Node& node : phaseNodes | std::views::filter(&Node::isRoot))
        {
            scheduler.AddTaskSetToPipe(&node);
        }

        for (Node& node : phaseNodes)
        {
            scheduler.WaitforTask(&node);
        }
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
        m_nodes[index].bind(*ordered[index]);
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
