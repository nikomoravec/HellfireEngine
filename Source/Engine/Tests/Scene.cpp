#include "Scene.hpp"
#include "CommandBuffer.hpp"
#include "Logger.hpp"
#include "SceneCommands.hpp"
#include "StaticOnly.hpp"
#include "System.hpp"

#include "Components/EntityUUID.hpp"
#include "Components/GlobalTransform.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"

#include "TaskScheduler.h"
#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "fmt/format.h"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/vector_double3.hpp"

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <memory>
#include <numeric>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

namespace Hellfire::Engine::SceneTests
{
using namespace std::chrono_literals;

constexpr uint32_t THREAD_COUNT = 4;
constexpr double TOLERANCE = 1e-9;
constexpr Components::Transform PARENT_TRANSFORM{glm::dvec3{10.0, -5.0, 2.0}, Math::Rotator{30.0, 45.0, 60.0}, glm::dvec3{2.0}};
constexpr Components::Transform OTHER_PARENT_TRANSFORM{glm::dvec3{-3.0, 7.0, 1.0}, Math::Rotator{-20.0, 10.0, 90.0}, glm::dvec3{0.5}};
constexpr Components::Transform CHILD_TRANSFORM{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{5.0, -15.0, 25.0}, glm::dvec3{1.0, 2.0, 3.0}};
constexpr Components::Transform FLAT_TRANSFORM{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{5.0, -15.0, 25.0}, glm::dvec3{1.0, 2.0, 0.0}};
constexpr Components::Transform WOUND_TRANSFORM{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{100.0, 720.0, 30.0}, glm::dvec3{1.0, 2.0, 3.0}};

class Matrix final : public StaticOnly
{
public:
    [[nodiscard]] static double distance(const glm::dmat4& first, const glm::dmat4& second)
    {
        const glm::dmat4 difference = first - second;
        double sumOfSquares = 0.0;
        for (glm::length_t column = 0; column < difference.length(); ++column)
        {
            for (glm::length_t row = 0; row < difference[column].length(); ++row)
            {
                sumOfSquares += difference[column][row] * difference[column][row];
            }
        }

        return std::sqrt(sumOfSquares);
    }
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

class RecordCommand final
{
public:
    RecordCommand(std::vector<uint32_t>& log, uint32_t value) noexcept
        : m_log(log)
        , m_value(value)
    {
    }

    void apply(Scene&) noexcept
    {
        m_log.push_back(m_value);
    }

private:
    std::vector<uint32_t>& m_log;
    uint32_t m_value;
};

class Health final
{
public:
    explicit Health(int32_t value) noexcept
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

class PlayerTag final
{
};

class Call final
{
public:
    Call(SystemUpdatePhase phase, double deltaTime, double timeScale, bool spaceDown) noexcept
        : m_phase(phase)
        , m_deltaTime(deltaTime)
        , m_timeScale(timeScale)
        , m_spaceDown(spaceDown)
    {
    }

    SystemUpdatePhase m_phase;
    double m_deltaTime;
    double m_timeScale;
    bool m_spaceDown;
};

template<SystemUpdatePhase Phase>
class RecordingSystem final : public System<RecordingSystem<Phase>, Phase>
{
public:
    explicit RecordingSystem(std::vector<Call>& calls) noexcept
        : System<RecordingSystem, Phase>()
        , m_calls(calls)
    {
    }

    void tick(const Time& time, const Input& input, CommandBuffer&) noexcept override
    {
        m_calls.emplace_back(Phase, time.deltaTime(), time.scale(), input.getKeyDown(Input::Key::SPACE));
    }

private:
    std::vector<Call>& m_calls;
};

template<SystemUpdatePhase Phase>
class SpawningSystem final : public System<SpawningSystem<Phase>, Phase>
{
public:
    SpawningSystem() noexcept
        : System<SpawningSystem, Phase>()
        , m_uuid()
        , m_seenSpawned()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer& commands) noexcept override
    {
        if (m_uuid.isEmpty())
        {
            m_uuid = commands.generateUUID();
            commands.emplaceCommand<InstantiateCommand>(m_uuid, Components::Transform{});
            return;
        }

        m_seenSpawned.push_back(this->scene().resolve(m_uuid) != entt::null);
    }

    [[nodiscard]] const UUIDv4& uuid() const noexcept
    {
        return m_uuid;
    }

    [[nodiscard]] const std::vector<bool>& seenSpawned() const noexcept
    {
        return m_seenSpawned;
    }

private:
    UUIDv4 m_uuid;
    std::vector<bool> m_seenSpawned;
};

class CheckingSystem final : public System<CheckingSystem, SystemUpdatePhase::POST_UPDATE>
{
public:
    explicit CheckingSystem(const SpawningSystem<SystemUpdatePhase::UPDATE>& spawner) noexcept
        : System()
        , m_spawner(spawner)
        , m_seenSpawned()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        m_seenSpawned.push_back(scene().resolve(m_spawner.uuid()) != entt::null);
    }

    [[nodiscard]] const std::vector<bool>& seenSpawned() const noexcept
    {
        return m_seenSpawned;
    }

private:
    const SpawningSystem<SystemUpdatePhase::UPDATE>& m_spawner;
    std::vector<bool> m_seenSpawned;
};

class PauseCommand final
{
public:
    void apply(Scene& scene) noexcept
    {
        scene.pause();
    }
};

class ZeroTimeScaleCommand final
{
public:
    void apply(Scene& scene) noexcept
    {
        scene.setTimeScale(0.0);
    }
};

template<SceneCommand Command>
class FixedStepCommandSystem final : public System<FixedStepCommandSystem<Command>, SystemUpdatePhase::FIXED_UPDATE>
{
public:
    FixedStepCommandSystem() noexcept
        : System<FixedStepCommandSystem, SystemUpdatePhase::FIXED_UPDATE>()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer& commands) noexcept override
    {
        commands.emplaceCommand<Command>();
    }
};

class NestedUpdateCommand final
{
public:
    explicit NestedUpdateCommand(enki::TaskScheduler& scheduler) noexcept
        : m_scheduler(scheduler)
    {
    }

    void apply(Scene& scene) noexcept
    {
        scene.update(50ms, Input{}, m_scheduler);
    }

private:
    enki::TaskScheduler& m_scheduler;
};

class NestedUpdateSystem final : public System<NestedUpdateSystem, SystemUpdatePhase::UPDATE>
{
public:
    NestedUpdateSystem(enki::TaskScheduler& scheduler, std::vector<uint32_t>& log) noexcept
        : System()
        , m_scheduler(scheduler)
        , m_log(log)
    {
    }

    void tick(const Time&, const Input&, CommandBuffer& commands) noexcept override
    {
        commands.emplaceCommand<NestedUpdateCommand>(m_scheduler);
        commands.emplaceCommand<RecordCommand>(m_log, 1u);
    }

private:
    enki::TaskScheduler& m_scheduler;
    std::vector<uint32_t>& m_log;
};

template<uint32_t Offset>
class OrderedCommandSystem final : public System<OrderedCommandSystem<Offset>, SystemUpdatePhase::UPDATE>
{
public:
    static constexpr uint32_t WORK_SIZE = 4096;

    explicit OrderedCommandSystem(std::vector<uint32_t>& log) noexcept
        : System<OrderedCommandSystem, SystemUpdatePhase::UPDATE>()
        , m_log(log)
    {
    }

    uint32_t workSize() const noexcept override
    {
        return WORK_SIZE;
    }

    void tickRange(const Time&, const Input&, CommandBuffer& commands, uint32_t first, uint32_t last) noexcept override
    {
        for (uint32_t index = first; index < last; index++)
        {
            commands.emplaceCommand<RecordCommand>(m_log, Offset + index);
        }
    }

private:
    std::vector<uint32_t>& m_log;
};

class SceneFixture
{
public:
    SceneFixture()
        : m_messages()
        , m_logger()
        , m_scheduler()
        , m_scene()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
        m_scheduler.Initialize(THREAD_COUNT);
    }

protected:
    entt::entity create(const Components::Transform& transform) noexcept
    {
        return m_scene.instantiate(UUIDv4::generate(), transform);
    }

    void update(std::chrono::nanoseconds delta, const Input& input) noexcept
    {
        m_scene.update(delta, input, m_scheduler);
    }

    void update() noexcept
    {
        update(0ns, Input{});
    }

    const Components::Hierarchy& hierarchyOf(entt::entity entity) noexcept
    {
        return *m_scene.getComponent<const Components::Hierarchy>(entity);
    }

    const Components::Transform& transformOf(entt::entity entity) noexcept
    {
        return *m_scene.getComponent<const Components::Transform>(entity);
    }

    const glm::dmat4& worldOf(entt::entity entity) noexcept
    {
        return m_scene.getComponent<const Components::GlobalTransform>(entity)->matrix();
    }

    UUIDv4 uuidOf(entt::entity entity) noexcept
    {
        return m_scene.getComponent<const Components::EntityUUID>(entity)->value();
    }

    [[nodiscard]] bool wasLogged(const std::string& text) const noexcept
    {
        return std::ranges::any_of(m_messages, [&text](const std::string& message) { return message.find(text) != std::string::npos; });
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
    enki::TaskScheduler m_scheduler;
    Scene m_scene;
};

TEST_CASE_METHOD(SceneFixture, "instantiate with a UUID creates a root entity that resolves by that UUID", "[Scene]")
{
    const UUIDv4 uuid = UUIDv4::generate();

    const entt::entity entity = m_scene.instantiate(uuid, CHILD_TRANSFORM);

    REQUIRE(entity != entt::null);
    CHECK(m_scene.resolve(uuid) == entity);
    CHECK(uuidOf(entity) == uuid);
    CHECK(transformOf(entity) == CHILD_TRANSFORM);
    CHECK(hierarchyOf(entity).parent() == entt::null);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "instantiate with a nil or used UUID reports it and returns null", "[Scene]")
{
    const UUIDv4 uuid = UUIDv4::generate();
    const entt::entity first = m_scene.instantiate(uuid, CHILD_TRANSFORM);

    CHECK(m_scene.instantiate(UUIDv4{}, CHILD_TRANSFORM) == entt::null);
    CHECK(m_scene.instantiate(uuid, Components::Transform{}) == entt::null);

    CHECK(m_scene.resolve(uuid) == first);
    CHECK(m_messages.size() == 2u);
    CHECK(wasLogged("must not be nil"));
    CHECK(wasLogged("is already in use"));
}

TEST_CASE_METHOD(SceneFixture, "resolve passes an entt::entity through and returns null for an unknown UUID without reporting it", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);

    CHECK(m_scene.resolve(entity) == entity);
    CHECK(m_scene.resolve(entt::entity{12345}) == entt::entity{12345});
    CHECK(m_scene.resolve(UUIDv4::generate()) == entt::null);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "A default EntityReference resolves to null even when entities exist", "[Scene]")
{
    create(CHILD_TRANSFORM);

    CHECK(m_scene.resolve(EntityReference{}) == entt::null);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "destroy by entt::entity destroys the entity and reports one that no longer exists", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    const UUIDv4 uuid = uuidOf(entity);

    m_scene.destroy(entity);
    m_scene.destroy(entity);

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot destroy an entity that no longer exists"));
    CHECK(m_scene.resolve(uuid) == entt::null);
}

TEST_CASE_METHOD(SceneFixture, "destroy destroys every branch of the subtree", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity firstChild = create(CHILD_TRANSFORM);
    const entt::entity secondChild = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(CHILD_TRANSFORM);
    m_scene.attach(firstChild, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(secondChild, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, secondChild, AttachRule::KEEP_LOCAL);
    const UUIDv4 secondChildUUID = uuidOf(secondChild);

    m_scene.destroy(root);

    CHECK_FALSE(m_scene.isValid(firstChild));
    CHECK_FALSE(m_scene.isValid(secondChild));
    CHECK_FALSE(m_scene.isValid(grandchild));
    CHECK(m_scene.resolve(secondChildUUID) == entt::null);
}

TEST_CASE_METHOD(SceneFixture, "addComponent and removeComponent change a live entity and report one that no longer exists", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    const entt::entity destroyed = create(CHILD_TRANSFORM);
    m_scene.destroy(destroyed);

    m_scene.addComponent<Health>(entity, 7);
    CHECK(m_scene.getComponent<const Health>(entity)->value() == 7);
    m_scene.removeComponent<Health>(entity);
    CHECK(m_scene.getComponent<const Health>(entity) == nullptr);
    CHECK(m_messages.empty());

    m_scene.addComponent<Health>(destroyed, 7);
    m_scene.removeComponent<Health>(destroyed);

    CHECK(m_messages.size() == 2u);
    CHECK(wasLogged("Cannot add"));
    CHECK(wasLogged("Cannot remove"));
}

TEST_CASE_METHOD(SceneFixture, "attach links children in order and keeps their Transform with KEEP_LOCAL", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity first = create(CHILD_TRANSFORM);
    const entt::entity second = create(CHILD_TRANSFORM);

    m_scene.attach(first, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(second, parent, AttachRule::KEEP_LOCAL);

    CHECK(hierarchyOf(parent).firstChild() == first);
    CHECK(hierarchyOf(parent).lastChild() == second);
    CHECK(hierarchyOf(first).parent() == parent);
    CHECK(hierarchyOf(first).nextSibling() == second);
    CHECK(hierarchyOf(second).previousSibling() == first);
    CHECK(transformOf(first) == CHILD_TRANSFORM);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "attach moves an entity away from its previous parent", "[Scene]")
{
    const entt::entity oldParent = create(PARENT_TRANSFORM);
    const entt::entity newParent = create(OTHER_PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, oldParent, AttachRule::KEEP_LOCAL);

    m_scene.attach(child, newParent, AttachRule::KEEP_LOCAL);

    CHECK(hierarchyOf(oldParent).firstChild() == entt::null);
    CHECK(hierarchyOf(oldParent).lastChild() == entt::null);
    CHECK(hierarchyOf(newParent).firstChild() == child);
    CHECK(hierarchyOf(child).parent() == newParent);
}

TEST_CASE_METHOD(SceneFixture, "attach with KEEP_LOCAL places the child relative to its new parent", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);

    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    update();

    CHECK(Matrix::distance(worldOf(child), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(SceneFixture, "attach with KEEP_WORLD keeps the world matrix and rewrites the Transform", "[Scene]")
{
    const bool fromParent = GENERATE(false, true);
    const entt::entity oldParent = create(PARENT_TRANSFORM);
    const entt::entity newParent = create(OTHER_PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    if (fromParent)
    {
        m_scene.attach(child, oldParent, AttachRule::KEEP_LOCAL);
    }
    update();
    const glm::dmat4 worldBefore = worldOf(child);

    m_scene.attach(child, newParent, AttachRule::KEEP_WORLD);
    update();

    CHECK(hierarchyOf(child).parent() == newParent);
    CHECK(Matrix::distance(worldOf(child), worldBefore) < TOLERANCE);
    CHECK(transformOf(child) != CHILD_TRANSFORM);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "attach refuses to make an entity its own ancestor", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);

    m_scene.attach(root, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(root, grandchild, AttachRule::KEEP_WORLD);

    CHECK(hierarchyOf(root).parent() == entt::null);
    CHECK(hierarchyOf(child).parent() == root);
    CHECK(hierarchyOf(grandchild).parent() == child);
    CHECK(transformOf(root) == PARENT_TRANSFORM);
    CHECK(m_messages.size() == 2u);
    CHECK(wasLogged("would make it its own ancestor"));
}

TEST_CASE_METHOD(SceneFixture, "attach reports an entity or a parent that no longer exists", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    const entt::entity destroyed = create(PARENT_TRANSFORM);
    m_scene.destroy(destroyed);

    m_scene.attach(destroyed, entity, AttachRule::KEEP_LOCAL);
    m_scene.attach(entity, destroyed, AttachRule::KEEP_LOCAL);

    CHECK(hierarchyOf(entity).parent() == entt::null);
    CHECK(m_messages.size() == 2u);
    CHECK(wasLogged("Cannot attach an entity that no longer exists"));
    CHECK(wasLogged("to a parent that no longer exists"));
}

TEST_CASE_METHOD(SceneFixture, "attach with KEEP_WORLD under a parent with a zero scale axis reports it and changes nothing", "[Scene]")
{
    const glm::dvec3 parentScale = GENERATE(glm::dvec3{0.0, 1.0, 1.0}, glm::dvec3{1.0, 0.0, 1.0}, glm::dvec3{1.0, 1.0, 0.0}, glm::dvec3{0.0});
    const entt::entity parent = create(Components::Transform{PARENT_TRANSFORM.position(), PARENT_TRANSFORM.rotator(), parentScale});
    const entt::entity child = create(CHILD_TRANSFORM);

    m_scene.attach(child, parent, AttachRule::KEEP_WORLD);

    CHECK(hierarchyOf(child).parent() == entt::null);
    CHECK(hierarchyOf(parent).firstChild() == entt::null);
    CHECK(transformOf(child) == CHILD_TRANSFORM);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("cannot be decomposed: NOT_FINITE"));
}

TEST_CASE_METHOD(SceneFixture, "attach with KEEP_WORLD of an entity with a zero scale axis reports it and changes nothing", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(FLAT_TRANSFORM);

    m_scene.attach(child, parent, AttachRule::KEEP_WORLD);

    CHECK(hierarchyOf(child).parent() == entt::null);
    CHECK(transformOf(child) == FLAT_TRANSFORM);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("cannot be decomposed: DEGENERATE_AXIS"));
}

TEST_CASE_METHOD(SceneFixture, "detach with KEEP_WORLD makes a root that stays where it was in the world", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    update();
    const glm::dmat4 worldBefore = worldOf(child);

    m_scene.detach(child, AttachRule::KEEP_WORLD);
    update();

    CHECK(hierarchyOf(child).parent() == entt::null);
    CHECK(hierarchyOf(parent).firstChild() == entt::null);
    CHECK(Matrix::distance(worldOf(child), worldBefore) < TOLERANCE);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "detach with KEEP_LOCAL makes a root whose world matrix is its own Transform", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    update();

    m_scene.detach(child, AttachRule::KEEP_LOCAL);
    update();

    CHECK(transformOf(child) == CHILD_TRANSFORM);
    CHECK(Matrix::distance(worldOf(child), CHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(SceneFixture, "attach and detach with KEEP_LOCAL move the world matrices of the whole subtree without an update", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity firstGrandchild = create(OTHER_PARENT_TRANSFORM);
    const entt::entity secondGrandchild = create(PARENT_TRANSFORM);
    const entt::entity greatGrandchild = create(CHILD_TRANSFORM);
    m_scene.attach(firstGrandchild, child, AttachRule::KEEP_LOCAL);
    m_scene.attach(secondGrandchild, child, AttachRule::KEEP_LOCAL);
    m_scene.attach(greatGrandchild, firstGrandchild, AttachRule::KEEP_LOCAL);

    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);

    CHECK(Matrix::distance(worldOf(child), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(firstGrandchild), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model() * OTHER_PARENT_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(greatGrandchild), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model() * OTHER_PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(secondGrandchild), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model() * PARENT_TRANSFORM.model()) < TOLERANCE);

    m_scene.detach(child, AttachRule::KEEP_LOCAL);

    CHECK(Matrix::distance(worldOf(child), CHILD_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(firstGrandchild), CHILD_TRANSFORM.model() * OTHER_PARENT_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(greatGrandchild), CHILD_TRANSFORM.model() * OTHER_PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(worldOf(secondGrandchild), CHILD_TRANSFORM.model() * PARENT_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(SceneFixture, "attach with KEEP_WORLD to the current parent moves the entity to the end and leaves its Transform untouched", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(WOUND_TRANSFORM);
    const entt::entity sibling = create(CHILD_TRANSFORM);
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(sibling, parent, AttachRule::KEEP_LOCAL);

    m_scene.attach(child, parent, AttachRule::KEEP_WORLD);

    CHECK(transformOf(child) == WOUND_TRANSFORM);
    CHECK(hierarchyOf(child).parent() == parent);
    CHECK(hierarchyOf(parent).firstChild() == sibling);
    CHECK(hierarchyOf(parent).lastChild() == child);
}

TEST_CASE_METHOD(SceneFixture, "attach to null and detach with KEEP_WORLD leave the Transform of a root untouched", "[Scene]")
{
    const entt::entity root = create(WOUND_TRANSFORM);

    m_scene.detach(root, AttachRule::KEEP_WORLD);
    CHECK(transformOf(root) == WOUND_TRANSFORM);

    m_scene.attach(root, entt::null, AttachRule::KEEP_WORLD);
    CHECK(transformOf(root) == WOUND_TRANSFORM);
    CHECK(hierarchyOf(root).parent() == entt::null);
}

TEST_CASE_METHOD(SceneFixture, "detach reports an entity that no longer exists", "[Scene]")
{
    const entt::entity destroyed = create(CHILD_TRANSFORM);
    m_scene.destroy(destroyed);

    m_scene.detach(destroyed, AttachRule::KEEP_WORLD);

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot detach an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneFixture, "detach with KEEP_WORLD of an entity with a zero scale axis reports it and keeps it attached", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(FLAT_TRANSFORM);
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);

    m_scene.detach(child, AttachRule::KEEP_WORLD);

    CHECK(hierarchyOf(child).parent() == parent);
    CHECK(transformOf(child) == FLAT_TRANSFORM);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("its world matrix cannot be decomposed: DEGENERATE_AXIS"));
}

TEST_CASE_METHOD(SceneFixture, "update with a task scheduler that was never initialized reports it and runs no system", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    enki::TaskScheduler idleScheduler{};

    m_scene.update(50ms, Input{}, idleScheduler);

    CHECK(calls.empty());
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("needs an initialized task scheduler"));
}

TEST_CASE_METHOD(SceneFixture, "update from a thread the task scheduler does not know reports it and runs no system", "[Scene]")
{
    std::vector<Call> calls;

    std::thread foreignThread{[this, &calls] {
        Scene scene{};
        scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
        scene.update(50ms, Input{}, m_scheduler);
    }};
    foreignThread.join();

    CHECK(calls.empty());
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("needs an initialized task scheduler"));
}

TEST_CASE_METHOD(SceneFixture, "emplaceSystem reports a system that is already registered and returns the first one", "[Scene]")
{
    std::vector<Call> calls;
    std::vector<Call> otherCalls;
    const auto& first = m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);

    const auto& second = m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(otherCalls);
    update();

    CHECK(&second == &first);
    CHECK(calls.size() == 1u);
    CHECK(otherCalls.empty());
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("is already registered"));
}

TEST_CASE_METHOD(SceneFixture, "A system added after the first update runs from the next update on", "[Scene]")
{
    std::vector<Call> calls;
    update();
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);

    update();

    CHECK(calls.size() == 1u);
}

TEST_CASE_METHOD(SceneFixture, "update runs the fixed steps, then UPDATE, then POST_UPDATE", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);

    update(33'333'333ns, Input{});

    REQUIRE(calls.size() == 4u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[1].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[2].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[3].m_phase == SystemUpdatePhase::POST_UPDATE);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "POST_FIXED_UPDATE runs after every fixed step with the fixed clock", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);

    update(33'333'333ns, Input{});

    REQUIRE(calls.size() == 6u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[1].m_phase == SystemUpdatePhase::POST_FIXED_UPDATE);
    CHECK(calls[2].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[3].m_phase == SystemUpdatePhase::POST_FIXED_UPDATE);
    CHECK(calls[4].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[5].m_phase == SystemUpdatePhase::POST_UPDATE);
    CHECK(calls[1].m_deltaTime == 1.0 / 64.0);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "Fixed systems get the fixed clock and the other phases the frame clock", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    m_scene.setTimeScale(0.5);

    update(100ms, Input{});

    REQUIRE(calls.size() == 4u);
    CHECK(calls[0].m_deltaTime == 1.0 / 64.0);
    CHECK(calls[2].m_deltaTime == 1.0 / 64.0);
    CHECK(calls[3].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[3].m_deltaTime == 0.05);
}

TEST_CASE_METHOD(SceneFixture, "Fixed systems see the time scale of the scene", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    m_scene.setTimeScale(0.5);

    update(100ms, Input{});

    REQUIRE(calls.size() == 4u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[0].m_timeScale == 0.5);
    CHECK(calls[3].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[3].m_timeScale == 0.5);
}

TEST_CASE_METHOD(SceneFixture, "time gives read-only access to the frame clock of the scene", "[Scene]")
{
    m_scene.setTimeScale(0.5);

    update(100ms, Input{});

    STATIC_CHECK(std::is_const_v<std::remove_reference_t<decltype(m_scene.time())>>);
    CHECK(m_scene.time().scale() == 0.5);
    CHECK(m_scene.time().deltaTime() == 0.05);
    CHECK(m_scene.time().frame() == 1u);
}

TEST_CASE_METHOD(SceneFixture, "A paused scene runs no fixed steps but still runs UPDATE", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    m_scene.pause();

    update(100ms, Input{});

    REQUIRE(calls.size() == 1u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[0].m_deltaTime == 0.0);
}

TEST_CASE_METHOD(SceneFixture, "Pausing from a command of a fixed step finishes that step and skips the rest of the frame's fixed steps", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<FixedStepCommandSystem<PauseCommand>>();
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);

    update(50ms, Input{});

    CHECK(m_scene.time().isPaused());
    REQUIRE(calls.size() == 3u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[1].m_phase == SystemUpdatePhase::POST_FIXED_UPDATE);
    CHECK(calls[2].m_phase == SystemUpdatePhase::UPDATE);
}

TEST_CASE_METHOD(SceneFixture, "Setting a zero time scale from a command of a fixed step finishes that step and skips the rest of the frame's fixed steps", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<FixedStepCommandSystem<ZeroTimeScaleCommand>>();
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);

    update(50ms, Input{});

    CHECK(m_scene.time().scale() == 0.0);
    REQUIRE(calls.size() == 3u);
    CHECK(calls[0].m_phase == SystemUpdatePhase::FIXED_UPDATE);
    CHECK(calls[1].m_phase == SystemUpdatePhase::POST_FIXED_UPDATE);
    CHECK(calls[2].m_phase == SystemUpdatePhase::UPDATE);
}

TEST_CASE_METHOD(SceneFixture, "A key pressed in a frame is seen pressed by only the first fixed step", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::UPDATE>>(calls);
    Input input{};
    input.pressKey(Input::Key::SPACE);

    update(50ms, input);

    REQUIRE(calls.size() == 4u);
    CHECK(calls[0].m_spaceDown);
    CHECK_FALSE(calls[1].m_spaceDown);
    CHECK_FALSE(calls[2].m_spaceDown);
    CHECK(calls[3].m_phase == SystemUpdatePhase::UPDATE);
    CHECK(calls[3].m_spaceDown);
}

TEST_CASE_METHOD(SceneFixture, "A key pressed in a frame without fixed steps reaches the first fixed step of a later frame", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    Input input{};
    input.pressKey(Input::Key::SPACE);
    update(10ms, input);
    REQUIRE(calls.empty());
    input.beginFrame();

    update(10ms, input);

    REQUIRE(calls.size() == 1u);
    CHECK(calls[0].m_spaceDown);
}

TEST_CASE_METHOD(SceneFixture, "A key pressed while the scene is paused is not seen pressed by the fixed step after unpausing", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    Input input{};
    input.pressKey(Input::Key::SPACE);
    m_scene.pause();
    update(50ms, input);
    REQUIRE(calls.empty());
    input.beginFrame();
    m_scene.unpause();

    update(20ms, input);

    REQUIRE(calls.size() == 1u);
    CHECK_FALSE(calls[0].m_spaceDown);
}

TEST_CASE_METHOD(SceneFixture, "A key pressed while the time scale is zero is not seen pressed by the fixed step after the scale is restored", "[Scene]")
{
    std::vector<Call> calls;
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(calls);
    Input input{};
    input.pressKey(Input::Key::SPACE);
    m_scene.setTimeScale(0.0);
    update(50ms, input);
    REQUIRE(calls.empty());
    input.beginFrame();
    m_scene.setTimeScale(1.0);

    update(20ms, input);

    REQUIRE(calls.size() == 1u);
    CHECK_FALSE(calls[0].m_spaceDown);
}

TEST_CASE_METHOD(SceneFixture, "Commands of a fixed step are applied before the next fixed step", "[Scene]")
{
    const auto& spawner = m_scene.emplaceSystem<SpawningSystem<SystemUpdatePhase::FIXED_UPDATE>>();

    update(50ms, Input{});

    CHECK(spawner.seenSpawned() == std::vector<bool>{true, true});
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "Commands of UPDATE are applied before POST_UPDATE", "[Scene]")
{
    const auto& spawner = m_scene.emplaceSystem<SpawningSystem<SystemUpdatePhase::UPDATE>>();
    const CheckingSystem& checker = m_scene.emplaceSystem<CheckingSystem>(spawner);

    update();

    CHECK(checker.seenSpawned() == std::vector<bool>{true});
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "update called from a command is refused and the frame in progress finishes as usual", "[Scene]")
{
    std::vector<uint32_t> log;
    std::vector<Call> calls;
    m_scene.emplaceSystem<NestedUpdateSystem>(m_scheduler, log);
    m_scene.emplaceSystem<RecordingSystem<SystemUpdatePhase::POST_UPDATE>>(calls);

    update();
    update();

    CHECK(log == std::vector<uint32_t>{1u, 1u});
    CHECK(calls.size() == 2u);
    CHECK(m_scene.time().frame() == 2u);
}

TEST_CASE_METHOD(SceneFixture, "Commands of split systems are applied in system order, then index order, on any thread", "[Scene]")
{
    std::vector<uint32_t> log;
    m_scene.emplaceSystem<OrderedCommandSystem<0>>(log);
    m_scene.emplaceSystem<OrderedCommandSystem<100'000>>(log);
    std::vector<uint32_t> expected(OrderedCommandSystem<0>::WORK_SIZE);
    std::iota(expected.begin(), expected.end(), 0u);
    const std::vector<uint32_t> firstSystem = expected;
    for (const uint32_t index : firstSystem)
    {
        expected.push_back(100'000 + index);
    }

    for (uint32_t frame = 0; frame < 20; frame++)
    {
        log.clear();
        update();
        REQUIRE(log == expected);
    }

    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "instantiate without a UUID creates a root entity with a fresh UUID", "[Scene]")
{
    const entt::entity first = m_scene.instantiate(CHILD_TRANSFORM);
    const entt::entity second = m_scene.instantiate(CHILD_TRANSFORM);

    REQUIRE(m_scene.isValid(first));
    REQUIRE(m_scene.isValid(second));
    CHECK(transformOf(first) == CHILD_TRANSFORM);
    CHECK(hierarchyOf(first).parent() == entt::null);
    CHECK_FALSE(uuidOf(first).isEmpty());
    CHECK(uuidOf(first) != uuidOf(second));
    CHECK(m_scene.resolve(uuidOf(first)) == first);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "isValid accepts a live entity and rejects null and a destroyed one even after its slot is reused", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);

    CHECK(m_scene.isValid(entity));
    CHECK_FALSE(m_scene.isValid(entt::null));

    m_scene.destroy(entity);
    const entt::entity reused = create(CHILD_TRANSFORM);

    CHECK_FALSE(m_scene.isValid(entity));
    CHECK(m_scene.isValid(reused));
}

TEST_CASE_METHOD(SceneFixture, "getComponent gives writable access to a component and null when there is none", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    const entt::entity withoutHealth = create(CHILD_TRANSFORM);
    m_scene.addComponent<Health>(entity, 3);

    m_scene.getComponent<Components::Transform>(entity)->setPosition(glm::dvec3{9.0});

    CHECK(m_scene.getComponent<Health>(entity)->value() == 3);
    CHECK(m_scene.getComponent<const Components::Transform>(entity)->position() == glm::dvec3{9.0});
    CHECK(m_scene.getComponent<Health>(withoutHealth) == nullptr);

    m_scene.destroy(entity);

    CHECK(m_scene.getComponent<Health>(entity) == nullptr);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "hasComponent finds a component with a value and an empty tag until it is removed", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    const entt::entity other = create(CHILD_TRANSFORM);
    CHECK_FALSE(m_scene.hasComponent<PlayerTag>(entity));

    m_scene.addComponent<PlayerTag>(entity);
    m_scene.addComponent<Health>(entity, 3);

    CHECK(m_scene.hasComponent<PlayerTag>(entity));
    CHECK(m_scene.hasComponent<Health>(entity));
    CHECK_FALSE(m_scene.hasComponent<PlayerTag>(other));
    CHECK_FALSE(m_scene.hasComponent<Health>(other));

    m_scene.removeComponent<PlayerTag>(entity);

    CHECK_FALSE(m_scene.hasComponent<PlayerTag>(entity));
    CHECK(m_scene.hasComponent<Health>(entity));
}

TEST_CASE_METHOD(SceneFixture, "hasComponent finds nothing on null and on an entity that no longer exists", "[Scene]")
{
    const entt::entity entity = create(CHILD_TRANSFORM);
    m_scene.addComponent<PlayerTag>(entity);
    m_scene.destroy(entity);

    CHECK_FALSE(m_scene.hasComponent<PlayerTag>(entity));
    CHECK_FALSE(m_scene.hasComponent<Components::Transform>(entity));
    CHECK_FALSE(m_scene.hasComponent<PlayerTag>(entt::null));
}

TEST_CASE_METHOD(SceneFixture, "clear removes every entity and leaves a scene that works as new", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    const UUIDv4 parentUUID = uuidOf(parent);

    m_scene.clear();

    CHECK_FALSE(m_scene.isValid(parent));
    CHECK_FALSE(m_scene.isValid(child));
    CHECK(m_scene.resolve(parentUUID) == entt::null);
    const entt::entity entity = create(CHILD_TRANSFORM);
    REQUIRE(entity != entt::null);
    CHECK(hierarchyOf(entity).parent() == entt::null);
    update();
    CHECK(Matrix::distance(worldOf(entity), CHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(SceneFixture, "roots lists the root entities in creation order", "[Scene]")
{
    const entt::entity first = create(PARENT_TRANSFORM);
    const entt::entity second = create(CHILD_TRANSFORM);
    const entt::entity third = create(CHILD_TRANSFORM);

    m_scene.attach(second, first, AttachRule::KEEP_LOCAL);

    CHECK(m_scene.roots().firstChild() == first);
    CHECK(m_scene.roots().lastChild() == third);
    CHECK(m_scene.roots().childCount() == 2u);
    CHECK(hierarchyOf(first).nextSibling() == third);
    CHECK(hierarchyOf(third).previousSibling() == first);
}

TEST_CASE_METHOD(SceneFixture, "Destroying a child unlinks it and keeps its siblings linked", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity first = create(CHILD_TRANSFORM);
    const entt::entity second = create(CHILD_TRANSFORM);
    const entt::entity third = create(CHILD_TRANSFORM);
    m_scene.attach(first, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(second, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(third, parent, AttachRule::KEEP_LOCAL);

    m_scene.destroy(second);

    CHECK(hierarchyOf(parent).childCount() == 2u);
    CHECK(hierarchyOf(first).nextSibling() == third);
    CHECK(hierarchyOf(third).previousSibling() == first);
    CHECK(m_messages.empty());
}

#if defined(HELLFIRE_EDITOR)
TEST_CASE_METHOD(SceneFixture, "markAsRemoved marks the whole subtree and keeps it linked, and restoreRemoved brings it back", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(CHILD_TRANSFORM);
    const entt::entity other = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);

    m_scene.markAsRemoved(root);

    CHECK(m_scene.isMarkedAsRemoved(root));
    CHECK(m_scene.isMarkedAsRemoved(child));
    CHECK(m_scene.isMarkedAsRemoved(grandchild));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(other));
    CHECK(m_scene.isValid(child));
    CHECK(hierarchyOf(root).firstChild() == child);
    CHECK(hierarchyOf(grandchild).parent() == child);

    m_scene.restoreRemoved(root);

    CHECK_FALSE(m_scene.isMarkedAsRemoved(root));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(child));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(grandchild));
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "Marking an entity that is already marked is harmless", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);

    m_scene.markAsRemoved(child);
    m_scene.markAsRemoved(root);
    m_scene.markAsRemoved(root);

    CHECK(m_scene.isMarkedAsRemoved(root));
    CHECK(m_scene.isMarkedAsRemoved(child));
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "restoreRemoved refuses an entity whose parent is still marked", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(root);

    m_scene.restoreRemoved(child);

    CHECK(m_scene.isMarkedAsRemoved(child));
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("while its parent is marked as removed"));
}

TEST_CASE_METHOD(SceneFixture, "attach refuses to put a live entity under a parent marked as removed", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.markAsRemoved(parent);

    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);

    CHECK(hierarchyOf(child).parent() == entt::null);
    CHECK(hierarchyOf(parent).childCount() == 0u);
}

TEST_CASE_METHOD(SceneFixture, "attach refuses to put an entity under a parent marked as removed before it, so restoring leaves no live entity under a removed one", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity markedFirst = create(CHILD_TRANSFORM);
    const entt::entity markedWithRoot = create(CHILD_TRANSFORM);
    m_scene.attach(markedFirst, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(markedWithRoot, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(markedFirst);
    m_scene.markAsRemoved(root);

    m_scene.attach(markedWithRoot, markedFirst, AttachRule::KEEP_LOCAL);
    m_scene.restoreRemoved(root);

    CHECK(hierarchyOf(markedWithRoot).parent() == root);
    CHECK_FALSE(m_scene.isMarkedAsRemoved(markedWithRoot));
    CHECK(m_scene.isMarkedAsRemoved(markedFirst));
}

TEST_CASE_METHOD(SceneFixture, "attach moves an entity marked as removed under a parent marked together with it or after it", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity markedFirst = create(CHILD_TRANSFORM);
    const entt::entity markedWithRoot = create(CHILD_TRANSFORM);
    const entt::entity otherMarkedWithRoot = create(CHILD_TRANSFORM);
    m_scene.attach(markedFirst, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(markedWithRoot, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(otherMarkedWithRoot, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(markedFirst);
    m_scene.markAsRemoved(root);

    m_scene.attach(markedFirst, markedWithRoot, AttachRule::KEEP_LOCAL);
    m_scene.attach(otherMarkedWithRoot, markedWithRoot, AttachRule::KEEP_LOCAL);
    m_scene.restoreRemoved(root);

    CHECK(hierarchyOf(markedFirst).parent() == markedWithRoot);
    CHECK(hierarchyOf(otherMarkedWithRoot).parent() == markedWithRoot);
    CHECK_FALSE(m_scene.isMarkedAsRemoved(markedWithRoot));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(otherMarkedWithRoot));
    CHECK(m_scene.isMarkedAsRemoved(markedFirst));
}

TEST_CASE_METHOD(SceneFixture, "Restoring a parent keeps a child that was marked on its own removed", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(CHILD_TRANSFORM);
    const entt::entity sibling = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);
    m_scene.attach(sibling, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(child);
    m_scene.markAsRemoved(root);

    m_scene.restoreRemoved(root);

    CHECK_FALSE(m_scene.isMarkedAsRemoved(root));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(sibling));
    CHECK(m_scene.isMarkedAsRemoved(child));
    CHECK(m_scene.isMarkedAsRemoved(grandchild));

    m_scene.restoreRemoved(child);

    CHECK_FALSE(m_scene.isMarkedAsRemoved(child));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(grandchild));
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "An entity marked twice is brought back by one restoreRemoved", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(root);
    m_scene.markAsRemoved(root);

    m_scene.restoreRemoved(root);

    CHECK_FALSE(m_scene.isMarkedAsRemoved(root));
    CHECK_FALSE(m_scene.isMarkedAsRemoved(child));
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneFixture, "restoreRemoved reports an entity that is not marked and leaves its marked child alone", "[Scene]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(child);

    m_scene.restoreRemoved(root);

    CHECK(m_scene.isMarkedAsRemoved(child));
    CHECK(wasLogged("is not marked as removed"));
}

TEST_CASE_METHOD(SceneFixture, "markAsRemoved and restoreRemoved report an entity that no longer exists", "[Scene]")
{
    const entt::entity destroyed = create(CHILD_TRANSFORM);
    m_scene.destroy(destroyed);

    m_scene.markAsRemoved(destroyed);
    m_scene.restoreRemoved(destroyed);

    CHECK_FALSE(m_scene.isMarkedAsRemoved(destroyed));
    CHECK(m_messages.size() == 2u);
    CHECK(wasLogged("Cannot mark an entity that no longer exists as removed"));
    CHECK(wasLogged("Cannot restore an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneFixture, "Destroying a marked entity unlinks it from its parent", "[Scene]")
{
    const entt::entity parent = create(PARENT_TRANSFORM);
    const entt::entity first = create(CHILD_TRANSFORM);
    const entt::entity second = create(CHILD_TRANSFORM);
    m_scene.attach(first, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(second, parent, AttachRule::KEEP_LOCAL);
    m_scene.markAsRemoved(first);

    m_scene.destroy(first);

    CHECK(hierarchyOf(parent).firstChild() == second);
    CHECK(hierarchyOf(parent).childCount() == 1u);
    CHECK(hierarchyOf(second).previousSibling() == entt::null);
    CHECK(m_messages.empty());
}
#endif

#if defined(HELLFIRE_DEBUG)
constexpr int TERMINATE_EXIT_CODE = 44;
constexpr auto FOREIGN_THREAD_PROCESS_TAG = "[.sceneForeignThreadProcess]";
constexpr auto RUNNING_PHASE_PROCESS_TAG = "[.sceneRunningPhaseProcess]";

class SmugglingSystem final : public System<SmugglingSystem, SystemUpdatePhase::UPDATE>
{
public:
    explicit SmugglingSystem(Scene& scene) noexcept
        : System()
        , m_smuggledScene(scene)
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        static_cast<void>(m_smuggledScene.instantiate(Components::Transform{}));
    }

private:
    Scene& m_smuggledScene;
};

class TerminatingScene final : public StaticOnly
{
public:
    static void changeFromForeignThread()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        Scene scene{};
        std::thread worker{[&scene] { static_cast<void>(scene.instantiate(Components::Transform{})); }};
        worker.join();
    }

    static void changeDuringPhase()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        Scene scene{};
        enki::TaskScheduler scheduler{};
        scheduler.Initialize(1);
        scene.emplaceSystem<SmugglingSystem>(scene);
        scene.update(0ns, Input{}, scheduler);
    }

    static int run([[maybe_unused]] const char* tag, [[maybe_unused]] void (*scenario)())
    {
#ifdef _WIN32
        const auto quotedProgramPath = fmt::format("\"{}\"", _pgmptr);
        return static_cast<int>(_spawnl(_P_WAIT, _pgmptr, quotedProgramPath.c_str(), tag, nullptr));
#else
        const pid_t processId = fork();
        if (processId == 0)
        {
            scenario();
            _exit(EXIT_SUCCESS);
        }

        int status = 0;
        waitpid(processId, &status, 0);
        return WEXITSTATUS(status);
#endif
    }
};

TEST_CASE("Changing the scene from a thread that does not own it terminates", "[Scene]")
{
    CHECK(TerminatingScene::run(FOREIGN_THREAD_PROCESS_TAG, &TerminatingScene::changeFromForeignThread) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Changing the scene while a phase is running terminates even on the owner thread", "[Scene]")
{
    CHECK(TerminatingScene::run(RUNNING_PHASE_PROCESS_TAG, &TerminatingScene::changeDuringPhase) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Scene changed from a foreign thread child process", FOREIGN_THREAD_PROCESS_TAG)
{
    TerminatingScene::changeFromForeignThread();
}

TEST_CASE("Scene changed during a phase child process", RUNNING_PHASE_PROCESS_TAG)
{
    TerminatingScene::changeDuringPhase();
}
#endif
} // namespace Hellfire::Engine::SceneTests
