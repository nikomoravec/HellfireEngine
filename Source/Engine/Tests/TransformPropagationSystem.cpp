#include "TransformPropagationSystem.hpp"
#include "CommandBuffer.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "StaticOnly.hpp"
#include "System.hpp"

#include "Components/GlobalTransform.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"

#include "TaskScheduler.h"
#include "catch2/catch_test_macros.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/vector_double3.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Hellfire::Engine::TransformPropagationSystemTests
{
using namespace std::chrono_literals;

constexpr double TOLERANCE = 1e-9;
constexpr Components::Transform PARENT_TRANSFORM{glm::dvec3{10.0, -5.0, 2.0}, Math::Rotator{30.0, 45.0, 60.0}, glm::dvec3{2.0}};
constexpr Components::Transform CHILD_TRANSFORM{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{5.0, -15.0, 25.0}, glm::dvec3{1.0, 2.0, 3.0}};
constexpr Components::Transform GRANDCHILD_TRANSFORM{glm::dvec3{-4.0, 0.5, 8.0}, Math::Rotator{90.0, 0.0, -45.0}, glm::dvec3{0.5}};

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

class StepMovingSystem final : public System<StepMovingSystem, SystemUpdatePhase::FIXED_UPDATE, Components::Transform>
{
public:
    StepMovingSystem() noexcept
        : System()
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        for (auto [entity, transform] : view<Components::Transform>().each())
        {
            transform.setPosition(transform.position() + glm::dvec3{1.0, 0.0, 0.0});
        }
    }
};

template<SystemUpdatePhase Phase>
class WorldRecordingSystem final : public System<WorldRecordingSystem<Phase>, Phase, const Components::GlobalTransform>
{
public:
    explicit WorldRecordingSystem(std::vector<double>& seenPositions) noexcept
        : System<WorldRecordingSystem, Phase, const Components::GlobalTransform>()
        , m_seenPositions(seenPositions)
    {
    }

    void tick(const Time&, const Input&, CommandBuffer&) noexcept override
    {
        for (auto [entity, globalTransform] : this->template view<const Components::GlobalTransform>().each())
        {
            m_seenPositions.push_back(globalTransform.position().x);
        }
    }

private:
    std::vector<double>& m_seenPositions;
};

class TransformPropagationFixture
{
public:
    TransformPropagationFixture()
        : m_messages()
        , m_logger()
        , m_scene()
        , m_system(SystemBase::create<TransformPropagationSystem<SystemUpdatePhase::POST_UPDATE>>(m_scene))
        , m_time()
        , m_input()
        , m_commands()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    entt::entity create(const Components::Transform& transform) noexcept
    {
        return m_scene.instantiate(UUIDv4::generate(), transform);
    }

    void propagate() noexcept
    {
        m_system->tick(m_time, m_input, m_commands);
    }

    Components::Transform& transformOf(entt::entity entity) noexcept
    {
        return *m_scene.getComponent<Components::Transform>(entity);
    }

    const Components::GlobalTransform& globalOf(entt::entity entity) noexcept
    {
        return *m_scene.getComponent<const Components::GlobalTransform>(entity);
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
    std::unique_ptr<TransformPropagationSystem<SystemUpdatePhase::POST_UPDATE>> m_system;
    Time m_time;
    Input m_input;
    CommandBuffer m_commands;
};

TEST_CASE_METHOD(TransformPropagationFixture, "TransformPropagationSystem runs after UPDATE and splits its work by entity", "[TransformPropagationSystem]")
{
    create(PARENT_TRANSFORM);
    create(CHILD_TRANSFORM);
    create(GRANDCHILD_TRANSFORM);

    CHECK(m_system->phase() == SystemUpdatePhase::POST_UPDATE);
    CHECK(m_system->workSize() == 3u);
}

TEST_CASE_METHOD(TransformPropagationFixture, "A root's world matrix is its own model matrix", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);

    propagate();

    CHECK(Matrix::distance(globalOf(root).matrix(), PARENT_TRANSFORM.model()) < TOLERANCE);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(TransformPropagationFixture, "A descendant's world matrix composes the models of all its ancestors", "[TransformPropagationSystem]")
{
    const entt::entity root = create(Components::Transform{});
    const entt::entity child = create(Components::Transform{});
    const entt::entity grandchild = create(Components::Transform{});
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);
    transformOf(root) = PARENT_TRANSFORM;
    transformOf(child) = CHILD_TRANSFORM;
    transformOf(grandchild) = GRANDCHILD_TRANSFORM;

    propagate();

    CHECK(Matrix::distance(globalOf(child).matrix(), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
    CHECK(Matrix::distance(globalOf(grandchild).matrix(), PARENT_TRANSFORM.model() * CHILD_TRANSFORM.model() * GRANDCHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Nothing is recomputed when no Transform has changed", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    propagate();
    const uint32_t rootVersion = globalOf(root).version();
    const uint32_t childVersion = globalOf(child).version();

    propagate();
    propagate();

    CHECK(globalOf(root).version() == rootVersion);
    CHECK(globalOf(child).version() == childVersion);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Changing a Transform recomputes its entity and the whole subtree but nothing else", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(GRANDCHILD_TRANSFORM);
    const entt::entity otherRoot = create(CHILD_TRANSFORM);
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);
    propagate();
    const uint32_t rootVersion = globalOf(root).version();
    const uint32_t childVersion = globalOf(child).version();
    const uint32_t grandchildVersion = globalOf(grandchild).version();
    const uint32_t otherVersion = globalOf(otherRoot).version();

    transformOf(child).setPosition(glm::dvec3{100.0, 0.0, 0.0});
    propagate();

    const Components::Transform movedChild{glm::dvec3{100.0, 0.0, 0.0}, CHILD_TRANSFORM.rotator(), CHILD_TRANSFORM.scale()};
    CHECK(globalOf(root).version() == rootVersion);
    CHECK(globalOf(child).version() == childVersion + 1);
    CHECK(globalOf(grandchild).version() == grandchildVersion + 1);
    CHECK(globalOf(otherRoot).version() == otherVersion);
    CHECK(Matrix::distance(globalOf(grandchild).matrix(), PARENT_TRANSFORM.model() * movedChild.model() * GRANDCHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Changing a Transform recomputes only its own branch among siblings", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity firstChild = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(GRANDCHILD_TRANSFORM);
    const entt::entity secondChild = create(CHILD_TRANSFORM);
    m_scene.attach(firstChild, root, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, firstChild, AttachRule::KEEP_LOCAL);
    m_scene.attach(secondChild, root, AttachRule::KEEP_LOCAL);
    propagate();
    const uint32_t firstChildVersion = globalOf(firstChild).version();
    const uint32_t grandchildVersion = globalOf(grandchild).version();
    const uint32_t secondChildVersion = globalOf(secondChild).version();

    transformOf(grandchild).setPosition(glm::dvec3{1.0, 0.0, 0.0});
    propagate();

    CHECK(globalOf(firstChild).version() == firstChildVersion);
    CHECK(globalOf(grandchild).version() == grandchildVersion + 1);
    CHECK(globalOf(secondChild).version() == secondChildVersion);

    transformOf(firstChild).setPosition(glm::dvec3{2.0, 0.0, 0.0});
    propagate();

    CHECK(globalOf(firstChild).version() == firstChildVersion + 1);
    CHECK(globalOf(grandchild).version() == grandchildVersion + 2);
    CHECK(globalOf(secondChild).version() == secondChildVersion);

    transformOf(secondChild).setPosition(glm::dvec3{3.0, 0.0, 0.0});
    propagate();

    CHECK(globalOf(firstChild).version() == firstChildVersion + 1);
    CHECK(globalOf(grandchild).version() == grandchildVersion + 2);
    CHECK(globalOf(secondChild).version() == secondChildVersion + 1);
    CHECK(Matrix::distance(globalOf(secondChild).matrix(), PARENT_TRANSFORM.model() * transformOf(secondChild).model()) < TOLERANCE);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Changing a Transform by assignment is noticed too", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    propagate();
    const uint32_t rootVersion = globalOf(root).version();

    transformOf(root) = CHILD_TRANSFORM;
    propagate();

    CHECK(globalOf(root).version() == rootVersion + 1);
    CHECK(Matrix::distance(globalOf(root).matrix(), CHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Reattaching an entity recomputes it even though its Transform did not change", "[TransformPropagationSystem]")
{
    const entt::entity firstParent = create(PARENT_TRANSFORM);
    const entt::entity secondParent = create(GRANDCHILD_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    m_scene.attach(child, firstParent, AttachRule::KEEP_LOCAL);
    propagate();
    const uint32_t childVersion = globalOf(child).version();

    m_scene.attach(child, secondParent, AttachRule::KEEP_LOCAL);
    propagate();

    CHECK(globalOf(child).version() == childVersion + 1);
    CHECK(Matrix::distance(globalOf(child).matrix(), GRANDCHILD_TRANSFORM.model() * CHILD_TRANSFORM.model()) < TOLERANCE);
}

TEST_CASE_METHOD(TransformPropagationFixture, "attach leaves nothing in the subtree for the next propagation to recompute", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    const entt::entity child = create(CHILD_TRANSFORM);
    const entt::entity grandchild = create(GRANDCHILD_TRANSFORM);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);
    transformOf(child).setPosition(glm::dvec3{1.0, 0.0, 0.0});
    transformOf(grandchild).setPosition(glm::dvec3{2.0, 0.0, 0.0});
    m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
    const uint32_t childVersion = globalOf(child).version();
    const uint32_t grandchildVersion = globalOf(grandchild).version();

    propagate();

    CHECK(globalOf(child).version() == childVersion);
    CHECK(globalOf(grandchild).version() == grandchildVersion);
}

TEST_CASE_METHOD(TransformPropagationFixture, "Ranges that together cover the work compute every root exactly once", "[TransformPropagationSystem]")
{
    std::vector<entt::entity> roots;
    for (uint32_t index = 0; index < 10; index++)
    {
        roots.push_back(create(Components::Transform{}));
        transformOf(roots.back()).setPosition(glm::dvec3{static_cast<double>(index)});
    }
    const uint32_t version = globalOf(roots.front()).version();

    m_system->tickRange(m_time, m_input, m_commands, 0, 3);
    m_system->tickRange(m_time, m_input, m_commands, 3, m_system->workSize());

    for (uint32_t index = 0; index < roots.size(); index++)
    {
        CHECK(globalOf(roots[index]).version() == version + 1);
        CHECK(globalOf(roots[index]).position() == glm::dvec3{static_cast<double>(index)});
    }
}

TEST_CASE_METHOD(TransformPropagationFixture, "Scene::update propagates a large hierarchy across threads", "[TransformPropagationSystem]")
{
    enki::TaskScheduler scheduler{};
    scheduler.Initialize(4);
    std::vector<entt::entity> children;
    for (uint32_t index = 0; index < 2'000; index++)
    {
        const entt::entity root = create(Components::Transform{});
        const entt::entity child = create(Components::Transform{glm::dvec3{0.0, 1.0, 0.0}, Math::Rotator{}, glm::dvec3{1.0}});
        m_scene.attach(child, root, AttachRule::KEEP_LOCAL);
        transformOf(root).setPosition(glm::dvec3{static_cast<double>(index), 0.0, 0.0});
        children.push_back(child);
    }

    m_scene.update(0ns, Input{}, scheduler);

    for (uint32_t index = 0; index < children.size(); index++)
    {
        REQUIRE(globalOf(children[index]).position() == glm::dvec3{static_cast<double>(index), 1.0, 0.0});
    }
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(TransformPropagationFixture, "Each fixed step sees the world matrices left by the step before it and UPDATE sees those of the last step", "[TransformPropagationSystem]")
{
    enki::TaskScheduler scheduler{};
    scheduler.Initialize(4);
    std::vector<double> seenByFixedSteps;
    std::vector<double> seenByUpdate;
    m_scene.emplaceSystem<StepMovingSystem>();
    m_scene.emplaceSystem<WorldRecordingSystem<SystemUpdatePhase::FIXED_UPDATE>>(seenByFixedSteps);
    m_scene.emplaceSystem<WorldRecordingSystem<SystemUpdatePhase::UPDATE>>(seenByUpdate);
    create(Components::Transform{});

    m_scene.update(50ms, Input{}, scheduler);

    CHECK(seenByFixedSteps == std::vector<double>{0.0, 1.0, 2.0});
    CHECK(seenByUpdate == std::vector<double>{3.0});
    CHECK(m_messages.empty());
}

#if defined(HELLFIRE_EDITOR)
TEST_CASE_METHOD(TransformPropagationFixture, "A root marked as removed is not recomputed until it is restored", "[TransformPropagationSystem]")
{
    const entt::entity root = create(PARENT_TRANSFORM);
    propagate();
    const uint32_t rootVersion = globalOf(root).version();
    m_scene.markAsRemoved(root);

    transformOf(root).setPosition(glm::dvec3{5.0});
    propagate();

    CHECK(globalOf(root).version() == rootVersion);
    CHECK(globalOf(root).position() == PARENT_TRANSFORM.position());

    m_scene.restoreRemoved(root);
    propagate();

    CHECK(globalOf(root).version() == rootVersion + 1);
    CHECK(globalOf(root).position() == glm::dvec3{5.0});
}
#endif
} // namespace Hellfire::Engine::TransformPropagationSystemTests
