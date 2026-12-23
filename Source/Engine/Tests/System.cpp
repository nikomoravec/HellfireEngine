#include "System.hpp"
#include "Components/EntityUUID.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "SystemBase.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "catch2/matchers/catch_matchers_string.hpp"
#include "catch2/matchers/catch_matchers_vector.hpp"
#include "entt/core/type_info.hpp"
#include "entt/graph/flow.hpp"
#include "fmt/format.h"
#include "glm/ext/vector_double3.hpp"

#include <concepts>
#include <cstdint>
#include <memory>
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

class TickCountingSystem final : public System<TickCountingSystem, SystemUpdatePhase::UPDATE>
{
public:
    TickCountingSystem() noexcept
        : System()
        , m_typeDuringConstruction(type())
        , m_tickCount(0)
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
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

class PostUpdateSystem final : public System<PostUpdateSystem, SystemUpdatePhase::POST_UPDATE, PositionComponent, VelocityComponent>
{
public:
    PostUpdateSystem() noexcept
        : System()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
    }
};

class MovementSystem final : public System<MovementSystem, SystemUpdatePhase::UPDATE, const VelocityComponent, PositionComponent>
{
public:
    MovementSystem() noexcept
        : System()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
    }
};

class PositionShiftingSystem final : public System<PositionShiftingSystem, SystemUpdatePhase::UPDATE, Components::Transform>
{
public:
    explicit PositionShiftingSystem(const glm::dvec3& offset) noexcept
        : System()
        , m_offset(offset)
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        for (auto [entity, transform] : view<Components::Transform>().each())
        {
            transform.setPosition(transform.position() + m_offset);
        }
    }

private:
    glm::dvec3 m_offset;
};

class TransformReadingSystem final : public System<TransformReadingSystem, SystemUpdatePhase::UPDATE, const Components::EntityUUID, const Components::Transform>
{
public:
    TransformReadingSystem() noexcept
        : System()
        , m_viewedPositions()
        , m_lookedUpPositions()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        m_viewedPositions.clear();
        for (auto [entity, transform] : view<const Components::Transform>().each())
        {
            m_viewedPositions.push_back(transform.position());
        }

        m_lookedUpPositions.clear();
        for (auto [entity, uuid] : view<const Components::EntityUUID>().each())
        {
            m_lookedUpPositions.push_back(getComponent<const Components::Transform>(entity)->position());
        }
    }

    auto transformOf(entt::entity entity) noexcept
    {
        return getComponent<const Components::Transform>(entity);
    }

    [[nodiscard]] bool seesAsValid(entt::entity entity) const noexcept
    {
        return isValid(entity);
    }

    const std::vector<glm::dvec3>& viewedPositions() const noexcept
    {
        return m_viewedPositions;
    }

    const std::vector<glm::dvec3>& lookedUpPositions() const noexcept
    {
        return m_lookedUpPositions;
    }

private:
    std::vector<glm::dvec3> m_viewedPositions;
    std::vector<glm::dvec3> m_lookedUpPositions;
};

class SplitSystem final : public System<SplitSystem, SystemUpdatePhase::UPDATE>
{
public:
    static constexpr uint32_t WORK_SIZE = 8;

    SplitSystem() noexcept
        : System()
        , m_ranges()
    {
    }

    uint32_t workSize() const noexcept override
    {
        return WORK_SIZE;
    }

    void tickRange(const Time&, const Input&, CommandBuffer&, uint32_t first, uint32_t last) noexcept override
    {
        m_ranges.emplace_back(first, last);
    }

    const std::vector<std::pair<uint32_t, uint32_t>>& ranges() const noexcept
    {
        return m_ranges;
    }

private:
    std::vector<std::pair<uint32_t, uint32_t>> m_ranges;
};

class ScoreComponent final
{
public:
    explicit ScoreComponent(int32_t value) noexcept
        : m_value(value)
    {
    }

    [[nodiscard]] int32_t value() const noexcept
    {
        return m_value;
    }

private:
    int32_t m_value;
};

class BonusComponent final
{
public:
    explicit BonusComponent(int32_t value) noexcept
        : m_value(value)
    {
    }

    void add(int32_t value) noexcept
    {
        m_value += value;
    }

    [[nodiscard]] int32_t value() const noexcept
    {
        return m_value;
    }

private:
    int32_t m_value;
};

class ScoreRangeSystem final : public System<ScoreRangeSystem, SystemUpdatePhase::UPDATE, const ScoreComponent, BonusComponent>
{
public:
    ScoreRangeSystem() noexcept
        : System()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
    }

    [[nodiscard]] uint32_t scoreCount() const noexcept
    {
        return rangeSize<const ScoreComponent>();
    }

    [[nodiscard]] uint32_t bonusCount() const noexcept
    {
        return rangeSize<BonusComponent>();
    }

    [[nodiscard]] std::vector<entt::entity> visitScores(uint32_t first, uint32_t last) noexcept
    {
        std::vector<entt::entity> visited;
        forEachInRange<const ScoreComponent>(first, last, [&visited](entt::entity entity, const ScoreComponent&) { visited.push_back(entity); });

        return visited;
    }

    [[nodiscard]] std::vector<entt::entity> addScoresToBonuses(uint32_t first, uint32_t last) noexcept
    {
        std::vector<entt::entity> visited;
        forEachInRange<const ScoreComponent, BonusComponent>(first, last, [&visited](entt::entity entity, const ScoreComponent& score, BonusComponent& bonus) {
            bonus.add(score.value());
            visited.push_back(entity);
        });

        return visited;
    }

    [[nodiscard]] int32_t bonusOf(entt::entity entity) noexcept
    {
        return getComponent<const BonusComponent>(entity)->value();
    }
};

class ChildListingSystem final : public System<ChildListingSystem, SystemUpdatePhase::UPDATE, const Components::Hierarchy>
{
public:
    ChildListingSystem() noexcept
        : System()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
    }

    [[nodiscard]] std::vector<entt::entity> childrenOf(entt::entity parent) const noexcept
    {
        std::vector<entt::entity> children;
        forEachChild(parent, [&children](entt::entity child) { children.push_back(child); });

        return children;
    }

    [[nodiscard]] std::vector<entt::entity> roots() const noexcept
    {
        std::vector<entt::entity> roots;
        forEachRoot([&roots](entt::entity root) { roots.push_back(root); });

        return roots;
    }
};

class ArgumentSystem final : public System<ArgumentSystem, SystemUpdatePhase::UPDATE>
{
public:
    ArgumentSystem(int& value, std::unique_ptr<int> payload) noexcept
        : System()
        , m_value(value)
        , m_payload(std::move(payload))
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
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

class DestructionTrackingSystem final : public System<DestructionTrackingSystem, SystemUpdatePhase::UPDATE>
{
public:
    explicit DestructionTrackingSystem(bool& destroyed) noexcept
        : System()
        , m_destroyed(destroyed)
    {
    }

    ~DestructionTrackingSystem() override
    {
        m_destroyed = true;
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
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
        , m_time()
        , m_input()
        , m_commands()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
    Time m_time;
    Input m_input;
    CommandBuffer m_commands;
};

TEST_CASE("A system cannot be copied or moved and SystemBase cannot be instantiated", "[System]")
{
    STATIC_CHECK(std::is_abstract_v<SystemBase>);
    STATIC_CHECK_FALSE(std::is_copy_constructible_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_copy_assignable_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_move_constructible_v<TickCountingSystem>);
    STATIC_CHECK_FALSE(std::is_move_assignable_v<TickCountingSystem>);
}

TEST_CASE("create accepts only systems constructible from the given arguments alone", "[System]")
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

TEST_CASE_METHOD(SystemFixture, "A system runs in the phase named in its System base", "[System]")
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

    system->tickRange(m_time, m_input, m_commands, 0, system->workSize());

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

    system->tickRange(m_time, m_input, m_commands, first, last);

    CHECK(system->tickCount() == 0u);
    REQUIRE(m_messages.size() == 1u);
    CHECK_THAT(m_messages[0], ContainsSubstring(fmt::format("Range [{}, {}) is not the whole work of system {}", first, last, entt::type_hash<TickCountingSystem>::value())));
}

TEST_CASE_METHOD(SystemFixture, "A system that overrides workSize and tickRange receives each range", "[System]")
{
    const auto splitSystem = SystemBase::create<SplitSystem>(m_scene);
    SystemBase& system = *splitSystem;

    system.tickRange(m_time, m_input, m_commands, 0, 4);
    system.tickRange(m_time, m_input, m_commands, 4, system.workSize());

    CHECK(splitSystem->ranges() == std::vector<std::pair<uint32_t, uint32_t>>{{0u, 4u}, {4u, SplitSystem::WORK_SIZE}});
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemFixture, "tick of a system that splits its work hands the whole work over as one range", "[System]")
{
    const auto splitSystem = SystemBase::create<SplitSystem>(m_scene);

    splitSystem->tick(m_time, m_input, m_commands);

    CHECK(splitSystem->ranges() == std::vector<std::pair<uint32_t, uint32_t>>{{0u, SplitSystem::WORK_SIZE}});
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SystemFixture, "Destroying a system through SystemBase runs its own destructor", "[System]")
{
    bool destroyed = false;
    std::unique_ptr<SystemBase> system = SystemBase::create<DestructionTrackingSystem>(m_scene, destroyed);

    system.reset();

    CHECK(destroyed);
}

TEST_CASE_METHOD(SystemFixture, "A system declares its const components as read and its other components as written on the task bound for it", "[System]")
{
    SystemFlow flow{};
    const std::unique_ptr<SystemBase> system = SystemBase::create<MovementSystem>(m_scene);
    flow.bind(0);

    system->declareAccess(flow);
    flow.bind(1).ro(entt::type_hash<VelocityComponent>::value());
    flow.bind(2).ro(entt::type_hash<PositionComponent>::value());

    const SystemFlow::graph_type graph = flow.graph();
    REQUIRE(flow.size() == 3u);
    CHECK_FALSE(graph.contains(0u, 1u));
    CHECK(graph.contains(0u, 2u));
}

TEST_CASE("A system can access only the components it declares and its const components only for reading", "[System]")
{
    STATIC_CHECK(AccessibleBySystem<const VelocityComponent, const VelocityComponent, PositionComponent>);
    STATIC_CHECK(AccessibleBySystem<PositionComponent, const VelocityComponent, PositionComponent>);
    STATIC_CHECK(AccessibleBySystem<const PositionComponent, const VelocityComponent, PositionComponent>);
    STATIC_CHECK_FALSE(AccessibleBySystem<VelocityComponent, const VelocityComponent, PositionComponent>);
    STATIC_CHECK_FALSE(AccessibleBySystem<const Components::Transform, const VelocityComponent, PositionComponent>);
    STATIC_CHECK_FALSE(AccessibleBySystem<const PositionComponent>);
}

TEST_CASE_METHOD(SystemFixture, "A system writes its components and reads its const components through a view", "[System]")
{
    m_scene.instantiate(Components::Transform{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{}, glm::dvec3{1.0}});
    m_scene.instantiate(Components::Transform{glm::dvec3{-4.0, 5.0, -6.0}, Math::Rotator{}, glm::dvec3{1.0}});
    const auto shiftingSystem = SystemBase::create<PositionShiftingSystem>(m_scene, glm::dvec3{10.0, 0.0, 0.0});
    const auto readingSystem = SystemBase::create<TransformReadingSystem>(m_scene);

    shiftingSystem->tick(m_time, m_input, m_commands);
    readingSystem->tick(m_time, m_input, m_commands);

    CHECK_THAT(readingSystem->viewedPositions(), Catch::Matchers::UnorderedEquals(std::vector<glm::dvec3>{glm::dvec3{11.0, 2.0, 3.0}, glm::dvec3{6.0, 5.0, -6.0}}));
}

TEST_CASE_METHOD(SystemFixture, "A system looks up a declared component of any entity and gets null for an entity without it", "[System]")
{
    m_scene.instantiate(Components::Transform{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{}, glm::dvec3{1.0}});
    m_scene.instantiate(Components::Transform{glm::dvec3{-4.0, 5.0, -6.0}, Math::Rotator{}, glm::dvec3{1.0}});
    const auto system = SystemBase::create<TransformReadingSystem>(m_scene);

    system->tick(m_time, m_input, m_commands);

    STATIC_CHECK(std::same_as<decltype(system->transformOf(entt::null)), const Components::Transform*>);
    CHECK_THAT(system->lookedUpPositions(), Catch::Matchers::UnorderedEquals(std::vector<glm::dvec3>{glm::dvec3{1.0, 2.0, 3.0}, glm::dvec3{-4.0, 5.0, -6.0}}));
    CHECK(system->transformOf(entt::null) == nullptr);
}

TEST_CASE_METHOD(SystemFixture, "A system sees a live entity as valid and null or a destroyed one as not valid", "[System]")
{
    const entt::entity entity = m_scene.instantiate(Components::Transform{});
    const auto system = SystemBase::create<TransformReadingSystem>(m_scene);

    CHECK(system->seesAsValid(entity));
    CHECK_FALSE(system->seesAsValid(entt::null));

    m_scene.destroy(entity);

    CHECK_FALSE(system->seesAsValid(entity));
}

class ScoreFixture : public SystemFixture
{
public:
    static constexpr int32_t BONUS = 10;

    ScoreFixture()
        : SystemFixture()
        , m_entities()
        , m_system(SystemBase::create<ScoreRangeSystem>(m_scene))
    {
        for (int32_t index = 0; index < 8; index++)
        {
            m_entities.push_back(m_scene.instantiate(UUIDv4::generate(), Components::Transform{}));
        }
        for (int32_t index = 0; index < 5; index++)
        {
            m_scene.addComponent<ScoreComponent>(m_entities[index], index + 1);
        }
        for (const int32_t index : {1, 3, 6})
        {
            m_scene.addComponent<BonusComponent>(m_entities[index], BONUS);
        }
    }

protected:
    [[nodiscard]] std::vector<entt::entity> scored() const noexcept
    {
        return {m_entities.begin(), m_entities.begin() + 5};
    }

    std::vector<entt::entity> m_entities;
    std::unique_ptr<ScoreRangeSystem> m_system;
};

TEST_CASE_METHOD(ScoreFixture, "rangeSize counts the entities that have the lead component", "[System]")
{
    CHECK(m_system->scoreCount() == 5u);
    CHECK(m_system->bonusCount() == 3u);
}

TEST_CASE_METHOD(ScoreFixture, "forEachInRange over the whole range visits each entity with the lead component once", "[System]")
{
    const std::vector<entt::entity> visited = m_system->visitScores(0, m_system->scoreCount());

    CHECK_THAT(visited, Catch::Matchers::UnorderedEquals(scored()));
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(ScoreFixture, "Ranges that cover the work visit every entity exactly once", "[System]")
{
    std::vector<entt::entity> visited = m_system->visitScores(0, 2);
    const std::vector<entt::entity> rest = m_system->visitScores(2, m_system->scoreCount());
    visited.insert(visited.end(), rest.begin(), rest.end());

    CHECK(rest.size() == 3u);
    CHECK_THAT(visited, Catch::Matchers::UnorderedEquals(scored()));
}

TEST_CASE_METHOD(ScoreFixture, "forEachInRange skips entities without another component and writes to it", "[System]")
{
    const std::vector<entt::entity> visited = m_system->addScoresToBonuses(0, m_system->scoreCount());

    CHECK_THAT(visited, Catch::Matchers::UnorderedEquals(std::vector<entt::entity>{m_entities[1], m_entities[3]}));
    CHECK(m_system->bonusOf(m_entities[1]) == BONUS + 2);
    CHECK(m_system->bonusOf(m_entities[3]) == BONUS + 4);
    CHECK(m_system->bonusOf(m_entities[6]) == BONUS);
}

TEST_CASE_METHOD(ScoreFixture, "An empty range visits nothing", "[System]")
{
    CHECK(m_system->visitScores(2, 2).empty());
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(ScoreFixture, "A range outside the lead component storage is reported and visits nothing", "[System]")
{
    const auto [first, last] = GENERATE(table<uint32_t, uint32_t>({
        {0u, 6u},
        {5u, 6u},
        {3u, 2u},
    }));

    CHECK(m_system->visitScores(first, last).empty());
    REQUIRE(m_messages.size() == 1u);
    CHECK_THAT(m_messages[0], ContainsSubstring("is out of"));
}

TEST_CASE_METHOD(SystemFixture, "forEachChild visits the direct children of an entity in their order", "[System]")
{
    const entt::entity parent = m_scene.instantiate(Components::Transform{});
    const entt::entity first = m_scene.instantiate(Components::Transform{});
    const entt::entity second = m_scene.instantiate(Components::Transform{});
    const entt::entity grandchild = m_scene.instantiate(Components::Transform{});
    m_scene.attach(second, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(first, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, second, AttachRule::KEEP_LOCAL);
    const auto system = SystemBase::create<ChildListingSystem>(m_scene);

    CHECK(system->childrenOf(parent) == std::vector<entt::entity>{second, first});
    CHECK(system->childrenOf(second) == std::vector<entt::entity>{grandchild});
    CHECK(system->childrenOf(first).empty());
}

TEST_CASE_METHOD(SystemFixture, "forEachChild visits nothing for null and for an entity that no longer exists", "[System]")
{
    const entt::entity parent = m_scene.instantiate(Components::Transform{});
    const entt::entity child = m_scene.instantiate(Components::Transform{});
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    m_scene.destroy(parent);
    const auto system = SystemBase::create<ChildListingSystem>(m_scene);

    CHECK(system->childrenOf(parent).empty());
    CHECK(system->childrenOf(entt::null).empty());
}

TEST_CASE_METHOD(SystemFixture, "forEachRoot visits only the root entities in their order", "[System]")
{
    const auto system = SystemBase::create<ChildListingSystem>(m_scene);
    CHECK(system->roots().empty());

    const entt::entity first = m_scene.instantiate(Components::Transform{});
    const entt::entity child = m_scene.instantiate(Components::Transform{});
    const entt::entity second = m_scene.instantiate(Components::Transform{});
    m_scene.attach(child, first, AttachRule::KEEP_LOCAL);

    CHECK(system->roots() == std::vector<entt::entity>{first, second});
}

#if defined(HELLFIRE_EDITOR)
TEST_CASE_METHOD(SystemFixture, "forEachChild skips a child marked as removed and still visits the children after it", "[System]")
{
    const entt::entity parent = m_scene.instantiate(Components::Transform{});
    const entt::entity first = m_scene.instantiate(Components::Transform{});
    const entt::entity marked = m_scene.instantiate(Components::Transform{});
    const entt::entity last = m_scene.instantiate(Components::Transform{});
    for (const entt::entity child : {first, marked, last})
    {
        m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    }
    m_scene.markAsRemoved(marked);
    const auto system = SystemBase::create<ChildListingSystem>(m_scene);

    CHECK(system->childrenOf(parent) == std::vector<entt::entity>{first, last});

    m_scene.restoreRemoved(marked);

    CHECK(system->childrenOf(parent) == std::vector<entt::entity>{first, marked, last});
}

TEST_CASE_METHOD(SystemFixture, "forEachRoot skips a root marked as removed and still visits the roots after it", "[System]")
{
    const entt::entity first = m_scene.instantiate(Components::Transform{});
    const entt::entity marked = m_scene.instantiate(Components::Transform{});
    const entt::entity last = m_scene.instantiate(Components::Transform{});
    m_scene.markAsRemoved(marked);
    const auto system = SystemBase::create<ChildListingSystem>(m_scene);

    CHECK(system->roots() == std::vector<entt::entity>{first, last});

    m_scene.restoreRemoved(marked);

    CHECK(system->roots() == std::vector<entt::entity>{first, marked, last});
}

TEST_CASE_METHOD(SystemFixture, "A view does not see entities marked as removed", "[System]")
{
    m_scene.instantiate(Components::Transform{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{}, glm::dvec3{1.0}});
    const entt::entity marked = m_scene.instantiate(Components::Transform{glm::dvec3{-4.0, 5.0, -6.0}, Math::Rotator{}, glm::dvec3{1.0}});
    m_scene.markAsRemoved(marked);
    const auto system = SystemBase::create<TransformReadingSystem>(m_scene);

    system->tick(m_time, m_input, m_commands);

    CHECK(system->viewedPositions() == std::vector<glm::dvec3>{glm::dvec3{1.0, 2.0, 3.0}});
}

TEST_CASE_METHOD(SystemFixture, "A system gets null for a component of an entity marked as removed until it is restored", "[System]")
{
    const entt::entity entity = m_scene.instantiate(Components::Transform{});
    const auto system = SystemBase::create<TransformReadingSystem>(m_scene);
    m_scene.markAsRemoved(entity);

    CHECK(system->transformOf(entity) == nullptr);

    m_scene.restoreRemoved(entity);

    CHECK(system->transformOf(entity) == m_scene.getComponent<const Components::Transform>(entity));
}

TEST_CASE_METHOD(SystemFixture, "A system sees an entity marked as removed as not valid until it is restored", "[System]")
{
    const entt::entity entity = m_scene.instantiate(Components::Transform{});
    const auto system = SystemBase::create<TransformReadingSystem>(m_scene);
    m_scene.markAsRemoved(entity);

    CHECK_FALSE(system->seesAsValid(entity));
    CHECK(m_scene.isValid(entity));

    m_scene.restoreRemoved(entity);

    CHECK(system->seesAsValid(entity));
}

TEST_CASE_METHOD(ScoreFixture, "forEachInRange skips entities marked as removed", "[System]")
{
    m_scene.markAsRemoved(m_entities[1]);

    const std::vector<entt::entity> scores = m_system->visitScores(0, m_system->scoreCount());
    const std::vector<entt::entity> bonuses = m_system->addScoresToBonuses(0, m_system->scoreCount());

    CHECK_THAT(scores, Catch::Matchers::UnorderedEquals(std::vector<entt::entity>{m_entities[0], m_entities[2], m_entities[3], m_entities[4]}));
    CHECK(bonuses == std::vector<entt::entity>{m_entities[3]});
    CHECK(m_scene.getComponent<const BonusComponent>(m_entities[1])->value() == BONUS);
}
#endif
} // namespace Hellfire::Engine::SystemTests
