#include "EditorEntity.hpp"
#include "Logger.hpp"
#include "Scene.hpp"

#include "Components/EntityUUID.hpp"
#include "Components/Transform.hpp"

#include "catch2/catch_test_macros.hpp"
#include "glm/ext/vector_double3.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Hellfire::Editor::EditorEntityTests
{
class RecordingOutput final : public Engine::LogOutput
{
public:
    explicit RecordingOutput(std::vector<std::string>& messages) noexcept
        : m_messages(messages)
    {
    }

    void write(const Engine::LogMessage& message) noexcept override
    {
        m_messages.emplace_back(message.text());
    }

private:
    std::vector<std::string>& m_messages;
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

class EditorEntityFixture
{
public:
    EditorEntityFixture()
        : m_messages()
        , m_logger()
        , m_scene()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    EditorEntity create() noexcept
    {
        return EditorEntity{m_scene, m_scene.instantiate(Engine::Components::Transform{})};
    }

    [[nodiscard]] bool wasLogged(const std::string& text) const noexcept
    {
        return std::ranges::any_of(m_messages, [&text](const std::string& message) { return message.find(text) != std::string::npos; });
    }

    std::vector<std::string> m_messages;
    Engine::Logger m_logger;
    Engine::Scene m_scene;
};

TEST_CASE_METHOD(EditorEntityFixture, "An EditorEntity wraps an entity of a scene", "[EditorEntity]")
{
    const entt::entity handle = m_scene.instantiate(Engine::Components::Transform{});

    const EditorEntity entity{m_scene, handle};

    CHECK(entity.handle() == handle);
    CHECK(&entity.scene() == &m_scene);
    CHECK(entity.isValid());
    CHECK(entity.uuid() == m_scene.getComponent<const Engine::Components::EntityUUID>(handle)->value());
    CHECK(m_scene.resolve(entity.uuid()) == handle);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(EditorEntityFixture, "The UUID of an entity that no longer exists is nil and reported", "[EditorEntity]")
{
    const EditorEntity entity = create();
    entity.destroy();

    CHECK_FALSE(entity.isValid());
    CHECK(entity.uuid().isEmpty());
    CHECK(wasLogged("Cannot read the UUID of an entity that no longer exists"));
}

TEST_CASE_METHOD(EditorEntityFixture, "EditorEntities are equal only for the same entity of the same scene", "[EditorEntity]")
{
    Engine::Scene otherScene{};
    const EditorEntity entity = create();
    const EditorEntity other = create();
    const EditorEntity foreign{otherScene, otherScene.instantiate(Engine::Components::Transform{})};
    REQUIRE(foreign.handle() == entity.handle());

    CHECK(entity == EditorEntity{m_scene, entity.handle()});
    CHECK(entity != other);
    CHECK(entity != foreign);
}

TEST_CASE_METHOD(EditorEntityFixture, "Component access goes to the entity in its scene", "[EditorEntity]")
{
    const EditorEntity entity = create();
    CHECK_FALSE(entity.hasComponent<Health>());

    entity.addComponent<Health>(7);
    CHECK(entity.hasComponent<Health>());
    CHECK(entity.getComponent<Health>()->value() == 7);
    CHECK(m_scene.getComponent<Health>(entity.handle())->value() == 7);

    entity.getComponent<Engine::Components::Transform>()->setPosition(glm::dvec3{3.0});
    CHECK(m_scene.getComponent<const Engine::Components::Transform>(entity.handle())->position() == glm::dvec3{3.0});

    entity.removeComponent<Health>();
    CHECK_FALSE(entity.hasComponent<Health>());
    CHECK(entity.getComponent<Health>() == nullptr);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(EditorEntityFixture, "firstRoot and nextSibling walk the roots in creation order", "[EditorEntity]")
{
    const EditorEntity first = create();
    const EditorEntity second = create();
    const EditorEntity third = create();
    std::vector<EditorEntity> walked;

    for (EditorEntity root = EditorEntity::firstRoot(m_scene); root.isValid(); root = root.nextSibling())
    {
        walked.push_back(root);
    }

    CHECK(walked == std::vector<EditorEntity>{first, second, third});
}

TEST_CASE("firstRoot of an empty scene ends the walk at once", "[EditorEntity]")
{
    Engine::Scene scene{};

    CHECK_FALSE(EditorEntity::firstRoot(scene).isValid());
}

TEST_CASE_METHOD(EditorEntityFixture, "The hierarchy relations walk parents, children and siblings in both directions", "[EditorEntity]")
{
    const EditorEntity parent = create();
    const EditorEntity first = create();
    const EditorEntity second = create();
    const EditorEntity third = create();
    first.attach(parent, Engine::AttachRule::KEEP_LOCAL);
    second.attach(parent, Engine::AttachRule::KEEP_LOCAL);
    third.attach(parent, Engine::AttachRule::KEEP_LOCAL);

    CHECK(parent.childCount() == 3u);
    CHECK(parent.firstChild() == first);
    CHECK(parent.lastChild() == third);
    CHECK(first.nextSibling() == second);
    CHECK(second.nextSibling() == third);
    CHECK(third.previousSibling() == second);
    CHECK(second.parent() == parent);
    CHECK_FALSE(parent.parent().isValid());
    CHECK_FALSE(first.previousSibling().isValid());
    CHECK_FALSE(third.nextSibling().isValid());
    CHECK_FALSE(first.firstChild().isValid());
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(EditorEntityFixture, "Walking the hierarchy of an entity that no longer exists reports it and ends the walk", "[EditorEntity]")
{
    const EditorEntity entity = create();
    entity.destroy();

    CHECK_FALSE(entity.parent().isValid());
    CHECK_FALSE(entity.nextSibling().isValid());
    CHECK(entity.childCount() == 0u);
    CHECK(m_messages.size() == 3u);
    CHECK(wasLogged("Cannot walk the hierarchy of an entity that no longer exists"));
    CHECK(wasLogged("Cannot count the children of an entity that no longer exists"));
}

TEST_CASE_METHOD(EditorEntityFixture, "attach and detach move the entity in the hierarchy", "[EditorEntity]")
{
    const EditorEntity parent = create();
    const EditorEntity child = create();

    child.attach(parent, Engine::AttachRule::KEEP_LOCAL);
    CHECK(child.parent() == parent);

    child.detach(Engine::AttachRule::KEEP_WORLD);
    CHECK_FALSE(child.parent().isValid());
    CHECK(parent.childCount() == 0u);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(EditorEntityFixture, "attach refuses a parent from another scene", "[EditorEntity]")
{
    Engine::Scene otherScene{};
    const EditorEntity child = create();
    const EditorEntity foreignParent{otherScene, otherScene.instantiate(Engine::Components::Transform{})};

    child.attach(foreignParent, Engine::AttachRule::KEEP_LOCAL);

    CHECK_FALSE(child.parent().isValid());
    CHECK(foreignParent.childCount() == 0u);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot attach an entity to a parent from another scene"));
}

TEST_CASE_METHOD(EditorEntityFixture, "Soft removal marks the subtree and restores it, and destroy removes the entity", "[EditorEntity]")
{
    const EditorEntity parent = create();
    const EditorEntity child = create();
    child.attach(parent, Engine::AttachRule::KEEP_LOCAL);

    parent.markAsRemoved();
    CHECK(parent.isMarkedAsRemoved());
    CHECK(child.isMarkedAsRemoved());

    parent.restoreRemoved();
    CHECK_FALSE(parent.isMarkedAsRemoved());
    CHECK_FALSE(child.isMarkedAsRemoved());

    parent.destroy();
    CHECK_FALSE(parent.isValid());
    CHECK_FALSE(child.isValid());
    CHECK(m_messages.empty());
}
} // namespace Hellfire::Editor::EditorEntityTests
