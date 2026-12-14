#include "SystemGraph.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "System.hpp"
#include "SystemBase.hpp"

#include "TaskScheduler.h"
#include "catch2/catch_test_macros.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"
#include "entt/core/hashed_string.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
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
constexpr entt::id_type POSITION = entt::hashed_string::value("Position");
constexpr entt::id_type VELOCITY = entt::hashed_string::value("Velocity");
constexpr entt::id_type HEALTH = entt::hashed_string::value("Health");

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

class ProbeSystem final : public System<ProbeSystem>
{
public:
    ProbeSystem(Scene& scene, Timeline& timeline, SystemUpdatePhase phase) noexcept
        : System(scene)
        , m_timeline(timeline)
        , m_phase(phase)
        , m_reads()
        , m_writes()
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

    ProbeSystem& reads(entt::id_type resource) noexcept
    {
        m_reads.push_back(resource);
        return *this;
    }

    ProbeSystem& writes(entt::id_type resource) noexcept
    {
        m_writes.push_back(resource);
        return *this;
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

    SystemUpdatePhase phase() const noexcept override
    {
        return m_phase;
    }

    void declareAccess(SystemFlow& flow) noexcept override
    {
        for (const entt::id_type resource : m_reads)
        {
            flow.ro(resource);
        }

        for (const entt::id_type resource : m_writes)
        {
            flow.rw(resource);
        }
    }

    void tick() noexcept override
    {
    }

    uint32_t workSize() const noexcept override
    {
        return m_workSize;
    }

    void tickRange(uint32_t first, uint32_t last) noexcept override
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
    SystemUpdatePhase m_phase;
    std::vector<entt::id_type> m_reads;
    std::vector<entt::id_type> m_writes;
    uint32_t m_workSize;
    uint32_t m_participants;
    std::chrono::milliseconds m_patience;
    std::mutex m_mutex;
    std::vector<std::pair<uint32_t, uint32_t>> m_ranges;
    uint32_t m_startedAt;
    uint32_t m_finishedAt;
    bool m_metOthers;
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
        , m_graph()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
        m_scheduler.Initialize(THREAD_COUNT);
    }

protected:
    ProbeSystem& addProbe(SystemUpdatePhase phase)
    {
        std::unique_ptr<ProbeSystem> probe = SystemBase::create<ProbeSystem>(m_scene, m_timeline, phase);
        ProbeSystem& system = *probe;
        m_systems.push_back(std::move(probe));
        return system;
    }

    void run() noexcept
    {
        m_graph.run(m_systems, m_scheduler);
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
    SystemGraph m_graph;
};

TEST_CASE_METHOD(SystemGraphFixture, "Running a graph without systems does nothing", "[SystemGraph]")
{
    run();

    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "Every system is ticked with its whole work once per run", "[SystemGraph]")
{
    ProbeSystem& writer = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);
    ProbeSystem& reader = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION);
    ProbeSystem& postUpdateSystem = addProbe(SystemUpdatePhase::POST_UPDATE);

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
    const ProbeSystem& probe = addProbe(SystemUpdatePhase::UPDATE).splits(WORK_SIZE);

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
    const ProbeSystem& idleSystem = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION).splits(0);
    const ProbeSystem& waitingSystem = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);

    run();

    CHECK(idleSystem.ranges().empty());
    CHECK(waitingSystem.ranges().size() == 1u);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems that access a resource another system writes run in the order they were added", "[SystemGraph]")
{
    const ProbeSystem& firstWriter = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);
    const ProbeSystem& firstReader = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION);
    const ProbeSystem& secondReader = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION);
    const ProbeSystem& secondWriter = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);

    run();

    CHECK(firstWriter.finishedAt() < firstReader.startedAt());
    CHECK(firstWriter.finishedAt() < secondReader.startedAt());
    CHECK(firstReader.finishedAt() < secondWriter.startedAt());
    CHECK(secondReader.finishedAt() < secondWriter.startedAt());
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems that only read the same resource run at the same time", "[SystemGraph]")
{
    addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);
    const ProbeSystem& firstReader = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION).meets(PAIR, MEETING_PATIENCE);
    const ProbeSystem& secondReader = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION).meets(PAIR, MEETING_PATIENCE);

    run();

    CHECK(firstReader.metOthers());
    CHECK(secondReader.metOthers());
}

TEST_CASE_METHOD(SystemGraphFixture, "Systems with disjoint access in a later phase run at the same time", "[SystemGraph]")
{
    addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);
    const ProbeSystem& velocitySystem = addProbe(SystemUpdatePhase::POST_UPDATE).writes(VELOCITY).meets(PAIR, MEETING_PATIENCE);
    const ProbeSystem& healthSystem = addProbe(SystemUpdatePhase::POST_UPDATE).writes(HEALTH).meets(PAIR, MEETING_PATIENCE);

    run();

    CHECK(velocitySystem.metOthers());
    CHECK(healthSystem.metOthers());
}

TEST_CASE_METHOD(SystemGraphFixture, "A later phase starts after every system of an earlier phase finished, whatever order they were added in", "[SystemGraph]")
{
    const ProbeSystem& postUpdateSystem = addProbe(SystemUpdatePhase::POST_UPDATE).meets(PAIR, OVERLAP_PATIENCE);
    const ProbeSystem& updateSystem = addProbe(SystemUpdatePhase::UPDATE).meets(PAIR, OVERLAP_PATIENCE);

    run();

    CHECK_FALSE(updateSystem.metOthers());
    CHECK_FALSE(postUpdateSystem.metOthers());
    CHECK(updateSystem.finishedAt() < postUpdateSystem.startedAt());
}

TEST_CASE_METHOD(SystemGraphFixture, "A graph that was not invalidated after its systems changed reports it and runs nothing", "[SystemGraph]")
{
    const ProbeSystem& firstSystem = addProbe(SystemUpdatePhase::UPDATE);
    run();
    const ProbeSystem& addedSystem = addProbe(SystemUpdatePhase::UPDATE);

    run();

    CHECK(firstSystem.ranges().size() == 1u);
    CHECK(addedSystem.ranges().empty());
    REQUIRE(m_messages.size() == 1u);
    CHECK_THAT(m_messages[0], ContainsSubstring("SystemGraph was not invalidated after its systems changed"));
}

TEST_CASE_METHOD(SystemGraphFixture, "An invalidated graph is rebuilt from the current systems on its next run", "[SystemGraph]")
{
    const ProbeSystem& firstSystem = addProbe(SystemUpdatePhase::UPDATE).writes(POSITION);
    run();
    const ProbeSystem& addedSystem = addProbe(SystemUpdatePhase::UPDATE).reads(POSITION);
    invalidate();

    run();

    CHECK(firstSystem.ranges().size() == 2u);
    REQUIRE(addedSystem.ranges().size() == 1u);
    CHECK(firstSystem.finishedAt() < addedSystem.startedAt());
    CHECK(m_messages.empty());
}
} // namespace Hellfire::Engine::SystemGraphTests
