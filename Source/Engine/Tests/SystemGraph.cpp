#include "SystemGraph.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "System.hpp"
#include "SystemBase.hpp"

#include "TaskScheduler.h"
#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <span>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace Hellfire::Engine::SystemGraphTests
{
using Catch::Matchers::ContainsSubstring;

constexpr uint32_t THREAD_COUNT = 4;
constexpr std::size_t FRAME_COUNT = 3;
constexpr uint32_t PAIR = 2;
// Waited in full only when an expected meeting fails
constexpr std::chrono::milliseconds MEETING_PATIENCE{5000};
// Waited in full by every probe that must not overlap another
constexpr std::chrono::milliseconds OVERLAP_PATIENCE{100};

class PositionComponent final
{
};

class VelocityComponent final
{
};

class HealthComponent final
{
};

// Shared by the probes of one test: orders their events and lets them detect each other running at the same time
class Timeline final
{
public:
    Timeline() noexcept
        : m_clock(0)
        , m_running(0)
        , m_peakRunning(0)
    {
    }

    uint32_t stamp() noexcept
    {
        return m_clock.fetch_add(1);
    }

    // The peak never decreases, so a meeting is seen even if the other probe already left
    bool meet(uint32_t participants, std::chrono::milliseconds patience) noexcept
    {
        const uint32_t running = m_running.fetch_add(1) + 1;
        uint32_t peakRunning = m_peakRunning.load();
        while (peakRunning < running && !m_peakRunning.compare_exchange_weak(peakRunning, running))
        {
        }

        const auto deadline = std::chrono::steady_clock::now() + patience;
        while (m_peakRunning.load() < participants && std::chrono::steady_clock::now() < deadline)
        {
            std::this_thread::yield();
        }

        m_running.fetch_sub(1);
        return m_peakRunning.load() >= participants;
    }

private:
    std::atomic<uint32_t> m_clock;
    std::atomic<uint32_t> m_running;
    std::atomic<uint32_t> m_peakRunning;
};

template<SystemUpdatePhase Phase, typename... Components>
class ProbeSystem final : public System<ProbeSystem<Phase, Components...>, Phase, Components...>
{
public:
    explicit ProbeSystem(Timeline& timeline) noexcept
        : System<ProbeSystem, Phase, Components...>()
        , m_timeline(timeline)
        , m_workSize(1)
        , m_participants(0)
        , m_patience()
        , m_mutex()
        , m_ranges()
        , m_startedAt(0)
        , m_finishedAt(0)
        , m_metOthers(false)
    {
    }

    ProbeSystem& splits(uint32_t workSize) noexcept
    {
        m_workSize = workSize;
        return *this;
    }

    ProbeSystem& meets(uint32_t participants, std::chrono::milliseconds patience) noexcept
    {
        m_participants = participants;
        m_patience = patience;
        return *this;
    }

    uint32_t workSize() const noexcept override
    {
        return m_workSize;
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        const uint32_t startedAt = m_timeline.stamp();
        bool metOthers = false;
        if (m_participants > 0)
        {
            metOthers = m_timeline.meet(m_participants, m_patience);
        }
        const uint32_t finishedAt = m_timeline.stamp();

        const std::scoped_lock lock{m_mutex};
        m_ranges.emplace_back(first, last);
        m_startedAt = startedAt;
        m_finishedAt = finishedAt;
        m_metOthers = metOthers;
    }

    const std::vector<std::pair<uint32_t, uint32_t>>& ranges() const noexcept
    {
        return m_ranges;
    }

    uint32_t startedAt() const noexcept
    {
        return m_startedAt;
    }

    uint32_t finishedAt() const noexcept
    {
        return m_finishedAt;
    }

    bool metOthers() const noexcept
    {
        return m_metOthers;
    }

private:
    Timeline& m_timeline;
    uint32_t m_workSize;
    uint32_t m_participants;
    std::chrono::milliseconds m_patience;
    std::mutex m_mutex;
    std::vector<std::pair<uint32_t, uint32_t>> m_ranges;
    uint32_t m_startedAt;
    uint32_t m_finishedAt;
    bool m_metOthers;
};

class CollectingSystem final : public System<CollectingSystem, SystemUpdatePhase::UPDATE, PositionComponent>
{
public:
    CollectingSystem() noexcept
        : System()
        , m_nextCount(0)
        , m_collectedCount(0)
    {
    }

    void collects(uint32_t count) noexcept
    {
        m_nextCount = count;
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        m_collectedCount = m_nextCount;
    }

    [[nodiscard]] uint32_t collectedCount() const noexcept
    {
        return m_collectedCount;
    }

private:
    uint32_t m_nextCount;
    uint32_t m_collectedCount;
};

class ProcessingSystem final : public System<ProcessingSystem, SystemUpdatePhase::UPDATE, const PositionComponent>
{
public:
    explicit ProcessingSystem(const CollectingSystem& collector) noexcept
        : System()
        , m_collector(collector)
        , m_processedCount(0)
    {
    }

    uint32_t workSize() const noexcept override
    {
        return m_collector.collectedCount();
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        m_processedCount.fetch_add(last - first);
    }

    [[nodiscard]] uint32_t takeProcessedCount() noexcept
    {
        return m_processedCount.exchange(0);
    }

private:
    const CollectingSystem& m_collector;
    std::atomic<uint32_t> m_processedCount;
};

class RecordingOutput final : public LogOutput
{
public:
    explicit RecordingOutput(std::vector<std::string>& messages) noexcept
        : m_messages(messages)
    {
    }

    void write(const LogMessage& message) noexcept override
    {
        m_messages.emplace_back(message.text());
    }

private:
    std::vector<std::string>& m_messages;
};

class SystemGraphFixture
{
public:
    SystemGraphFixture()
        : m_messages()
        , m_logger()
        , m_scene()
        , m_timeline()
        , m_scheduler()
        , m_systems()
        , m_time()
        , m_input()
        , m_commandBuffers()
        , m_graph()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
        m_scheduler.Initialize(THREAD_COUNT);
        m_commandBuffers.resize(m_scheduler.GetNumTaskThreads());
    }

protected:
    template<SystemUpdatePhase Phase, typename... Components>
    ProbeSystem<Phase, Components...>& addProbe()
    {
        std::unique_ptr<ProbeSystem<Phase, Components...>> probe = SystemBase::create<ProbeSystem<Phase, Components...>>(m_scene, m_timeline);
        ProbeSystem<Phase, Components...>& system = *probe;
        m_systems.push_back(std::move(probe));
        return system;
    }

    void run() noexcept
    {
        for (const SystemUpdatePhase phase : magic_enum::enum_values<SystemUpdatePhase>())
        {
            m_graph.run(phase, m_time, m_input, m_commandBuffers.buffers(), m_systems, m_scheduler);
            m_commandBuffers.apply(m_scene);
        }
    }

    void runPhase(SystemUpdatePhase phase) noexcept
    {
        m_graph.run(phase, m_time, m_input, m_commandBuffers.buffers(), m_systems, m_scheduler);
        m_commandBuffers.apply(m_scene);
    }

    void runWithCommandBuffers(std::span<CommandBuffer> commandBuffers) noexcept
    {
        m_graph.run(SystemUpdatePhase::UPDATE, m_time, m_input, commandBuffers, m_systems, m_scheduler);
    }

    void invalidate() noexcept
    {
        m_graph.invalidate();
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
    Timeline m_timeline;
    enki::TaskScheduler m_scheduler;
    std::vector<std::unique_ptr<SystemBase>> m_systems;

private:
    Time m_time;
    Input m_input;
    SceneCommandBuffersExecutor m_commandBuffers;
    SystemGraph m_graph;
};

TEST_CASE_METHOD(SystemGraphFixture, "Running a graph without systems does nothing", "[SystemGraph]")
{
    run();

    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "Every system is ticked with its whole work once per run", "[SystemGraph]")
{
    const auto& writer = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();
    const auto& reader = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>();
    const auto& postUpdateSystem = addProbe<SystemUpdatePhase::POST_UPDATE>();

    for (std::size_t frame = 0; frame < FRAME_COUNT; frame++)
    {
        run();
    }

    const std::vector<std::pair<uint32_t, uint32_t>> expected(FRAME_COUNT, {0u, 1u});
    CHECK(writer.ranges() == expected);
    CHECK(reader.ranges() == expected);
    CHECK(postUpdateSystem.ranges() == expected);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "A system that splits its work receives ranges that cover it exactly once", "[SystemGraph]")
{
    constexpr uint32_t WORK_SIZE = 1000;
    const auto& probe = addProbe<SystemUpdatePhase::UPDATE>().splits(WORK_SIZE);

    run();

    std::vector<std::pair<uint32_t, uint32_t>> ranges = probe.ranges();
    std::ranges::sort(ranges);
    REQUIRE_FALSE(ranges.empty());
    CHECK(ranges.front().first == 0u);
    CHECK(ranges.back().second == WORK_SIZE);
    for (std::size_t index = 1; index < ranges.size(); index++)
    {
        CHECK(ranges[index].first == ranges[index - 1].second);
    }
}

TEST_CASE_METHOD(SystemGraphFixture, "A system without work is not ticked and still lets the systems waiting for it run", "[SystemGraph]")
{
    const auto& idleSystem = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>().splits(0);
    const auto& waitingSystem = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();

    run();

    CHECK(idleSystem.ranges().empty());
    CHECK(waitingSystem.ranges().size() == 1u);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "A system is asked for its work size after the systems it waits for have run", "[SystemGraph]")
{
    auto collectingSystem = SystemBase::create<CollectingSystem>(m_scene);
    CollectingSystem& collector = *collectingSystem;
    m_systems.push_back(std::move(collectingSystem));
    auto processingSystem = SystemBase::create<ProcessingSystem>(m_scene, collector);
    ProcessingSystem& processor = *processingSystem;
    m_systems.push_back(std::move(processingSystem));

    for (const uint32_t count : {100u, 10u, 0u, 50u})
    {
        collector.collects(count);

        run();

        CHECK(processor.takeProcessedCount() == count);
    }
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems that access a resource another system writes run in the order they were added", "[SystemGraph]")
{
    const auto& firstWriter = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();
    const auto& firstReader = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>();
    const auto& secondReader = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>();
    const auto& secondWriter = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();

    run();

    CHECK(firstWriter.finishedAt() < firstReader.startedAt());
    CHECK(firstWriter.finishedAt() < secondReader.startedAt());
    CHECK(firstReader.finishedAt() < secondWriter.startedAt());
    CHECK(secondReader.finishedAt() < secondWriter.startedAt());
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems that only read the same resource run at the same time", "[SystemGraph]")
{
    addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();
    const auto& firstReader = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>().meets(PAIR, MEETING_PATIENCE);
    const auto& secondReader = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>().meets(PAIR, MEETING_PATIENCE);

    run();

    CHECK(firstReader.metOthers());
    CHECK(secondReader.metOthers());
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems with disjoint access in a later phase run at the same time", "[SystemGraph]")
{
    addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();
    const auto& velocitySystem = addProbe<SystemUpdatePhase::POST_UPDATE, VelocityComponent>().meets(PAIR, MEETING_PATIENCE);
    const auto& healthSystem = addProbe<SystemUpdatePhase::POST_UPDATE, HealthComponent>().meets(PAIR, MEETING_PATIENCE);

    run();

    CHECK(velocitySystem.metOthers());
    CHECK(healthSystem.metOthers());
}

TEST_CASE_METHOD(SystemGraphFixture, "A later phase starts after every system of an earlier phase finished, whatever order they were added in", "[SystemGraph]")
{
    const auto& postUpdateSystem = addProbe<SystemUpdatePhase::POST_UPDATE>().meets(PAIR, OVERLAP_PATIENCE);
    const auto& updateSystem = addProbe<SystemUpdatePhase::UPDATE>().meets(PAIR, OVERLAP_PATIENCE);

    run();

    CHECK_FALSE(updateSystem.metOthers());
    CHECK_FALSE(postUpdateSystem.metOthers());
    CHECK(updateSystem.finishedAt() < postUpdateSystem.startedAt());
}

TEST_CASE_METHOD(SystemGraphFixture, "A graph that was not invalidated after its systems changed reports it and runs nothing", "[SystemGraph]")
{
    const auto& firstSystem = addProbe<SystemUpdatePhase::UPDATE>();
    run();
    const auto& addedSystem = addProbe<SystemUpdatePhase::UPDATE>();

    run();

    CHECK(firstSystem.ranges().size() == 1u);
    CHECK(addedSystem.ranges().empty());
    REQUIRE(m_messages.size() == magic_enum::enum_count<SystemUpdatePhase>());
    for (const std::string& message : m_messages)
    {
        CHECK_THAT(message, ContainsSubstring("SystemGraph was not invalidated after its systems changed"));
    }
}

TEST_CASE_METHOD(SystemGraphFixture, "An invalidated graph is rebuilt from the current systems on its next run", "[SystemGraph]")
{
    const auto& firstSystem = addProbe<SystemUpdatePhase::UPDATE, PositionComponent>();
    run();
    const auto& addedSystem = addProbe<SystemUpdatePhase::UPDATE, const PositionComponent>();
    invalidate();

    run();

    CHECK(firstSystem.ranges().size() == 2u);
    REQUIRE(addedSystem.ranges().size() == 1u);
    CHECK(firstSystem.finishedAt() < addedSystem.startedAt());
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "run ticks only the systems of the phase it was given", "[SystemGraph]")
{
    const auto& fixedSystem = addProbe<SystemUpdatePhase::FIXED_UPDATE>();
    const auto& updateSystem = addProbe<SystemUpdatePhase::UPDATE>();
    const auto& postUpdateSystem = addProbe<SystemUpdatePhase::POST_UPDATE>();

    runPhase(SystemUpdatePhase::UPDATE);

    CHECK(fixedSystem.ranges().empty());
    CHECK(updateSystem.ranges().size() == 1u);
    CHECK(postUpdateSystem.ranges().empty());

    runPhase(SystemUpdatePhase::FIXED_UPDATE);
    runPhase(SystemUpdatePhase::FIXED_UPDATE);

    CHECK(fixedSystem.ranges().size() == 2u);
    CHECK(updateSystem.ranges().size() == 1u);
    CHECK(postUpdateSystem.ranges().empty());
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "run reports a command buffer count that does not match the task threads and ticks nothing", "[SystemGraph]")
{
    const auto& probe = addProbe<SystemUpdatePhase::UPDATE>();
    SceneCommandBuffersExecutor tooFew{};
    tooFew.resize(1);

    runWithCommandBuffers(tooFew.buffers());

    CHECK(probe.ranges().empty());
    REQUIRE(m_messages.size() == 1u);
    CHECK_THAT(m_messages[0], ContainsSubstring("Expected one command buffer per task thread"));
}
} // namespace Hellfire::Engine::SystemGraphTests
