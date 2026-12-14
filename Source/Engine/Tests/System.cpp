#include "System.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "SystemBase.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"
#include "entt/core/type_info.hpp"
#include "entt/graph/flow.hpp"
#include "fmt/format.h"

#include <concepts>
#include <cstdint>
#include <memory>
#include <memory_resource>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

namespace Hellfire::Engine::SystemTests
{
using Catch::Matchers::ContainsSubstring;

template<typename T, typename... Args>
concept CreatableSystem = requires(Scene& scene, Args&&... args) { SystemBase::create<T>(scene, std::forward<Args>(args)...); };

class PositionComponent final
{
};

class VelocityComponent final
{
};

class NotASystem final
{
public:
    explicit NotASystem(Scene&) noexcept
    {
    }
};

class TickCountingSystem final : public System<TickCountingSystem>
{
public:
    explicit TickCountingSystem(Scene& scene) noexcept
        : System(scene)
        , m_typeDuringConstruction(type())
        , m_tickCount(0)
    {
    }

    void declareAccess(SystemFlow& flow) noexcept override
    {
        flow.rw(type());
    }

    void tick() noexcept override
    {
        ++m_tickCount;
    }

    const Scene& boundScene() const noexcept
    {
        return scene();
    }

    entt::id_type typeDuringConstruction() const noexcept
    {
        return m_typeDuringConstruction;
    }

    uint32_t tickCount() const noexcept
    {
        return m_tickCount;
    }

private:
    entt::id_type m_typeDuringConstruction;
    uint32_t m_tickCount;
};

class PostUpdateSystem final : public System<PostUpdateSystem, PositionComponent, VelocityComponent>
{
public:
    explicit PostUpdateSystem(Scene& scene) noexcept
        : System(scene)
    {
    }

    SystemUpdatePhase phase() const noexcept override
    {
        return SystemUpdatePhase::POST_UPDATE;
    }

    void declareAccess(SystemFlow&) noexcept override
    {
    }

    void tick() noexcept override
    {
    }
};

class SplitSystem final : public System<SplitSystem>
{
public:
    static constexpr uint32_t WORK_SIZE = 8;

    explicit SplitSystem(Scene& scene) noexcept
        : System(scene)
        , m_ranges()
        , m_tickCount(0)
    {
    }

    void declareAccess(SystemFlow&) noexcept override
    {
    }

    void tick() noexcept override
    {
        ++m_tickCount;
    }

    uint32_t workSize() const noexcept override
    {
        return WORK_SIZE;
    }

    void tickRange(uint32_t first, uint32_t last) noexcept override
    {
        m_ranges.emplace_back(first, last);
    }

    const std::vector<std::pair<uint32_t, uint32_t>>& ranges() const noexcept
    {
        return m_ranges;
    }

    uint32_t tickCount() const noexcept
    {
        return m_tickCount;
    }

private:
    std::vector<std::pair<uint32_t, uint32_t>> m_ranges;
    uint32_t m_tickCount;
};

class ArgumentSystem final : public System<ArgumentSystem>
{
public:
    ArgumentSystem(Scene& scene, int& value, std::unique_ptr<int> payload) noexcept
        : System(scene)
        , m_value(value)
        , m_payload(std::move(payload))
    {
    }

    void declareAccess(SystemFlow&) noexcept override
    {
    }

    void tick() noexcept override
    {
    }

    const int& value() const noexcept
    {
        return m_value;
    }

    const std::unique_ptr<int>& payload() const noexcept
    {
        return m_payload;
    }

private:
    int& m_value;
    std::unique_ptr<int> m_payload;
};

class DestructionTrackingSystem final : public System<DestructionTrackingSystem>
{
public:
    DestructionTrackingSystem(Scene& scene, bool& destroyed) noexcept
        : System(scene)
        , m_destroyed(destroyed)
    {
    }

    ~DestructionTrackingSystem() override
    {
        m_destroyed = true;
    }

    void declareAccess(SystemFlow&) noexcept override
    {
    }

    void tick() noexcept override
    {
    }

private:
    bool& m_destroyed;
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

class SystemFixture
{
public:
    SystemFixture()
        : m_messages()
        , m_logger()
        , m_scene()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
};

TEST_CASE("A system cannot be copied or moved and SystemBase cannot be instantiated", "[System]")
{
    STATIC_CHECK(std::is_abstract_v<SystemBase>);
    STATIC_CHECK_FALSE(std::is_copy_constructible_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_copy_assignable_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_move_constructible_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_move_assignable_v<TickCountingSystem>);
}

TEST_CASE("create accepts only systems constructible from the scene and the given arguments", "[System]")
{
    STATIC_CHECK(CreatableSystem<TickCountingSystem>);
    STATIC_CHECK(CreatableSystem<ArgumentSystem, int&, std::unique_ptr<int>>);
    STATIC_CHECK_FALSE(CreatableSystem<TickCountingSystem, int>);
    STATIC_CHECK_FALSE(CreatableSystem<ArgumentSystem, int, std::unique_ptr<int>>);
    STATIC_CHECK_FALSE(CreatableSystem<ArgumentSystem, int&, std::unique_ptr<int>&>);
    STATIC_CHECK_FALSE(CreatableSystem<SystemBase>);
    STATIC_CHECK_FALSE(CreatableSystem<NotASystem>);
}

TEST_CASE_METHOD(SystemFixture, "create returns the requested system bound to the given scene", "[System]")
{
    const auto system = SystemBase::create<TickCountingSystem>(m_scene);

    STATIC_CHECK(std::same_as<decltype(SystemBase::create<TickCountingSystem>(m_scene)), std::unique_ptr<TickCountingSystem>>);
    REQUIRE(system != nullptr);
    CHECK(&system->boundScene() == &m_scene);
}

TEST_CASE_METHOD(SystemFixture, "create forwards lvalue and move-only arguments to the system constructor", "[System]")
{
    int value = 3;

    const auto system = SystemBase::create<ArgumentSystem>(m_scene, value, std::make_unique<int>(7));

    CHECK(&system->value() == &value);
    REQUIRE(system->payload() != nullptr);
    CHECK(*system->payload() == 7);
}

TEST_CASE_METHOD(SystemFixture, "A system's type is the hash of its own class whatever components it lists", "[System]")
{
    const auto tickCountingSystem = SystemBase::create<TickCountingSystem>(m_scene);
    const auto postUpdateSystem = SystemBase::create<PostUpdateSystem>(m_scene);

    CHECK(tickCountingSystem->type() == entt::type_hash<TickCountingSystem>::value());
    CHECK(postUpdateSystem->type() == entt::type_hash<PostUpdateSystem>::value());
    CHECK(tickCountingSystem->type() != postUpdateSystem->type());
}

TEST_CASE_METHOD(SystemFixture, "A system's type is already set while its own constructor runs", "[System]")
{
    const auto system = SystemBase::create<TickCountingSystem>(m_scene);

    CHECK(system->typeDuringConstruction() == entt::type_hash<TickCountingSystem>::value());
}

TEST_CASE_METHOD(SystemFixture, "A system runs in the UPDATE phase unless it overrides phase", "[System]")
{
    const std::unique_ptr<SystemBase> updateSystem = SystemBase::create<TickCountingSystem>(m_scene);
    const std::unique_ptr<SystemBase> postUpdateSystem = SystemBase::create<PostUpdateSystem>(m_scene);

    CHECK(updateSystem->phase() == SystemUpdatePhase::UPDATE);
    CHECK(postUpdateSystem->phase() == SystemUpdatePhase::POST_UPDATE);
}

TEST_CASE_METHOD(SystemFixture, "A system that does not split its work has a work size of one", "[System]")
{
    const std::unique_ptr<SystemBase> system = SystemBase::create<TickCountingSystem>(m_scene);

    CHECK(system->workSize() == 1u);
}

TEST_CASE_METHOD(SystemFixture, "The default tickRange ticks the system once for the whole range", "[System]")
{
    const auto system = SystemBase::create<TickCountingSystem>(m_scene);

    system->tickRange(0, system->workSize());

    CHECK(system->tickCount() == 1u);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemFixture, "The default tickRange reports and skips a range that is not the whole work", "[System]")
{
    const auto [first, last] = GENERATE(table<uint32_t, uint32_t>({
        {0u, 0u},
        {0u, 2u},
        {1u, 1u},
        {1u, 2u},
    }));
    const auto system = SystemBase::create<TickCountingSystem>(m_scene);

    system->tickRange(first, last);

    CHECK(system->tickCount() == 0u);
    REQUIRE(m_messages.size() == 1u);
    CHECK_THAT(m_messages[0], ContainsSubstring(fmt::format("System {} overrides workSize but not tickRange", entt::type_hash<TickCountingSystem>::value())));
}

TEST_CASE_METHOD(SystemFixture, "A system that overrides workSize and tickRange receives each range and is never ticked whole", "[System]")
{
    const auto splitSystem = SystemBase::create<SplitSystem>(m_scene);
    SystemBase& system = *splitSystem;

    system.tickRange(0, 4);
    system.tickRange(4, system.workSize());

    CHECK(splitSystem->ranges() == std::vector<std::pair<uint32_t, uint32_t>>{{0u, 4u}, {4u, SplitSystem::WORK_SIZE}});
    CHECK(splitSystem->tickCount() == 0u);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemFixture, "Destroying a system through SystemBase runs its own destructor", "[System]")
{
    bool destroyed = false;
    std::unique_ptr<SystemBase> system = SystemBase::create<DestructionTrackingSystem>(m_scene, destroyed);

    system.reset();

    CHECK(destroyed);
}

TEST_CASE_METHOD(SystemFixture, "A system declares its access on the task bound for it in a SystemFlow that allocates from a memory resource", "[System]")
{
    std::pmr::monotonic_buffer_resource resource;
    SystemFlow flow{&resource};
    const std::unique_ptr<SystemBase> system = SystemBase::create<TickCountingSystem>(m_scene);
    flow.bind(0);

    system->declareAccess(flow);
    flow.bind(1).rw(system->type());

    CHECK(flow.get_allocator().resource() == &resource);
    REQUIRE(flow.size() == 2u);
    CHECK(flow.graph().contains(0u, 1u));
}
} // namespace Hellfire::Engine::SystemTests
