#include "SceneCommands.hpp"
#include "CommandBuffer.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "SceneCommandBuffersExecutor.hpp"

#include "Components/EntityUUID.hpp"
#include "Components/Hierarchy.hpp"
#include "Components/Transform.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "glm/ext/vector_double3.hpp"

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Hellfire::Engine::SceneCommandsTests
{
constexpr Components::Transform TRANSFORM{glm::dvec3{1.0, 2.0, 3.0}, Math::Rotator{10.0, 20.0, 30.0}, glm::dvec3{2.0}};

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

class Label final
{
public:
    Label(const std::string& first, const std::string& second) noexcept
        : m_text(first + " " + second)
    {
    }

    [[nodiscard]] const std::string& text() const noexcept
    {
        return m_text;
    }

private:
    std::string m_text;
};

class SceneCommandsFixture
{
public:
    SceneCommandsFixture()
        : m_messages()
        , m_logger()
        , m_scene()
        , m_executor()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
        m_executor.resize(1);
    }

protected:
    CommandBuffer& commands() noexcept
    {
        return m_executor.buffers()[0];
    }

    void apply() noexcept
    {
        m_executor.apply(m_scene);
    }

    entt::entity create() noexcept
    {
        return m_scene.instantiate(UUIDv4::generate(), TRANSFORM);
    }

    UUIDv4 uuidOf(entt::entity entity) noexcept
    {
        return m_scene.getComponent<const Components::EntityUUID>(entity)->value();
    }

    entt::entity parentOf(entt::entity entity) noexcept
    {
        return m_scene.getComponent<const Components::Hierarchy>(entity)->parent();
    }

    [[nodiscard]] bool wasLogged(const std::string& text) const noexcept
    {
        return std::ranges::any_of(m_messages, [&text](const std::string& message) { return message.find(text) != std::string::npos; });
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
    SceneCommandBuffersExecutor m_executor;
};

TEST_CASE("Every built-in command is a scene command", "[SceneCommands]")
{
    STATIC_CHECK(SceneCommand<InstantiateCommand>);
    STATIC_CHECK(SceneCommand<DestroyCommand>);
    STATIC_CHECK(SceneCommand<AddComponentCommand<Health>>);
    STATIC_CHECK(SceneCommand<RemoveComponentCommand<Health>>);
    STATIC_CHECK(SceneCommand<AttachCommand>);
    STATIC_CHECK(SceneCommand<DetachCommand>);
}

TEST_CASE_METHOD(SceneCommandsFixture, "InstantiateCommand creates a root entity with the given UUID and Transform", "[SceneCommands]")
{
    const UUIDv4 uuid = commands().generateUUID();
    commands().emplaceCommand<InstantiateCommand>(uuid, TRANSFORM);

    apply();

    const entt::entity entity = m_scene.resolve(uuid);
    REQUIRE(entity != entt::null);
    CHECK(*m_scene.getComponent<const Components::Transform>(entity) == TRANSFORM);
    CHECK(uuidOf(entity) == uuid);
    CHECK(parentOf(entity) == entt::null);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneCommandsFixture, "InstantiateCommand with a UUID already in use reports it and keeps the first entity", "[SceneCommands]")
{
    const UUIDv4 uuid = commands().generateUUID();
    commands().emplaceCommand<InstantiateCommand>(uuid, TRANSFORM);
    commands().emplaceCommand<InstantiateCommand>(uuid, Components::Transform{});

    apply();

    CHECK(*m_scene.getComponent<const Components::Transform>(m_scene.resolve(uuid)) == TRANSFORM);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("is already in use"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "InstantiateCommand with a nil UUID reports it and creates nothing", "[SceneCommands]")
{
    commands().emplaceCommand<InstantiateCommand>(UUIDv4{}, TRANSFORM);

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("must not be nil"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "DestroyCommand destroys an entity referenced by UUID or by entt::entity", "[SceneCommands]")
{
    const bool byUUID = GENERATE(true, false);
    const entt::entity entity = create();
    const UUIDv4 uuid = uuidOf(entity);
    if (byUUID)
    {
        commands().emplaceCommand<DestroyCommand>(uuid);
    }
    else
    {
        commands().emplaceCommand<DestroyCommand>(entity);
    }

    apply();

    CHECK(m_messages.empty());
    CHECK(m_scene.resolve(uuid) == entt::null);
}

TEST_CASE_METHOD(SceneCommandsFixture, "DestroyCommand destroys the whole subtree", "[SceneCommands]")
{
    const entt::entity parent = create();
    const entt::entity child = create();
    const entt::entity grandchild = create();
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    m_scene.attach(grandchild, child, AttachRule::KEEP_LOCAL);
    const UUIDv4 childUUID = uuidOf(child);
    const UUIDv4 grandchildUUID = uuidOf(grandchild);
    commands().emplaceCommand<DestroyCommand>(parent);

    apply();

    CHECK(m_scene.resolve(childUUID) == entt::null);
    CHECK(m_scene.resolve(grandchildUUID) == entt::null);
}

TEST_CASE_METHOD(SceneCommandsFixture, "DestroyCommand of an entity that no longer exists reports it", "[SceneCommands]")
{
    const entt::entity entity = create();
    commands().emplaceCommand<DestroyCommand>(entity);
    commands().emplaceCommand<DestroyCommand>(entity);

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot destroy an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "DestroyCommand with a default EntityReference reports it and destroys nothing", "[SceneCommands]")
{
    const entt::entity entity = create();
    commands().emplaceCommand<DestroyCommand>(EntityReference{});

    apply();

    CHECK(m_scene.isValid(entity));
    CHECK(wasLogged("Cannot destroy an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "DestroyCommand with a UUID that matches no entity reports it once", "[SceneCommands]")
{
    commands().emplaceCommand<DestroyCommand>(UUIDv4::generate());

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot destroy an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "AddComponentCommand adds a component to an entity created earlier in the same batch", "[SceneCommands]")
{
    const UUIDv4 uuid = commands().generateUUID();
    commands().emplaceCommand<InstantiateCommand>(uuid, TRANSFORM);
    commands().emplaceCommand<AddComponentCommand<Health>>(uuid, 42);

    apply();

    const Health* health = m_scene.getComponent<const Health>(m_scene.resolve(uuid));
    REQUIRE(health != nullptr);
    CHECK(health->value() == 42);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneCommandsFixture, "AddComponentCommand replaces a component the entity already has", "[SceneCommands]")
{
    const entt::entity entity = create();
    m_scene.addComponent<Health>(entity, 1);
    commands().emplaceCommand<AddComponentCommand<Health>>(entity, 5);

    apply();

    CHECK(m_scene.getComponent<const Health>(entity)->value() == 5);
}

TEST_CASE_METHOD(SceneCommandsFixture, "AddComponentCommand builds a component from its arguments and moves it into the scene", "[SceneCommands]")
{
    const entt::entity entity = create();
    commands().emplaceCommand<AddComponentCommand<Label>>(entity, std::string{"Hot"}, std::string(100, 'x'));

    apply();

    CHECK(m_scene.getComponent<const Label>(entity)->text() == "Hot " + std::string(100, 'x'));
}

TEST_CASE_METHOD(SceneCommandsFixture, "AddComponentCommand to an entity that no longer exists reports it", "[SceneCommands]")
{
    const entt::entity entity = create();
    m_scene.destroy(entity);
    commands().emplaceCommand<AddComponentCommand<Health>>(entity, 1);

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot add"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "RemoveComponentCommand removes a component", "[SceneCommands]")
{
    const entt::entity entity = create();
    m_scene.addComponent<Health>(entity, 1);
    commands().emplaceCommand<RemoveComponentCommand<Health>>(entity);

    apply();

    CHECK(m_scene.getComponent<const Health>(entity) == nullptr);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneCommandsFixture, "RemoveComponentCommand of an entity that no longer exists reports it", "[SceneCommands]")
{
    const entt::entity entity = create();
    m_scene.destroy(entity);
    commands().emplaceCommand<RemoveComponentCommand<Health>>(entity);

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot remove"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "AttachCommand attaches entities created in the same batch by their UUIDs", "[SceneCommands]")
{
    const UUIDv4 parentUUID = commands().generateUUID();
    const UUIDv4 childUUID = commands().generateUUID();
    commands().emplaceCommand<InstantiateCommand>(parentUUID, Components::Transform{});
    commands().emplaceCommand<InstantiateCommand>(childUUID, TRANSFORM);
    commands().emplaceCommand<AttachCommand>(childUUID, parentUUID, AttachRule::KEEP_LOCAL);

    apply();

    const entt::entity child = m_scene.resolve(childUUID);
    CHECK(parentOf(child) == m_scene.resolve(parentUUID));
    CHECK(*m_scene.getComponent<const Components::Transform>(child) == TRANSFORM);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneCommandsFixture, "AttachCommand with a missing parent reports it and leaves the entity under its old parent", "[SceneCommands]")
{
    const entt::entity parent = create();
    const entt::entity child = create();
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    commands().emplaceCommand<AttachCommand>(child, UUIDv4::generate(), AttachRule::KEEP_LOCAL);

    apply();

    CHECK(parentOf(child) == parent);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot attach to a parent that does not exist"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "AttachCommand that would make a cycle reports it and changes nothing", "[SceneCommands]")
{
    const entt::entity parent = create();
    const entt::entity child = create();
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    commands().emplaceCommand<AttachCommand>(parent, child, AttachRule::KEEP_LOCAL);

    apply();

    CHECK(parentOf(parent) == entt::null);
    CHECK(parentOf(child) == parent);
    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("would make it its own ancestor"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "DetachCommand makes the entity a root", "[SceneCommands]")
{
    const entt::entity parent = create();
    const entt::entity child = create();
    m_scene.attach(child, parent, AttachRule::KEEP_LOCAL);
    commands().emplaceCommand<DetachCommand>(child, AttachRule::KEEP_LOCAL);

    apply();

    CHECK(parentOf(child) == entt::null);
    CHECK(m_scene.getComponent<const Components::Hierarchy>(parent)->firstChild() == entt::null);
    CHECK(*m_scene.getComponent<const Components::Transform>(child) == TRANSFORM);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(SceneCommandsFixture, "DetachCommand of an entity that no longer exists reports it", "[SceneCommands]")
{
    const entt::entity entity = create();
    m_scene.destroy(entity);
    commands().emplaceCommand<DetachCommand>(entity, AttachRule::KEEP_WORLD);

    apply();

    CHECK(m_messages.size() == 1u);
    CHECK(wasLogged("Cannot detach an entity that no longer exists"));
}

TEST_CASE_METHOD(SceneCommandsFixture, "The commands of one batch apply in the order they were recorded", "[SceneCommands]")
{
    const UUIDv4 parentUUID = commands().generateUUID();
    const UUIDv4 childUUID = commands().generateUUID();
    commands().emplaceCommand<InstantiateCommand>(parentUUID, Components::Transform{});
    commands().emplaceCommand<InstantiateCommand>(childUUID, Components::Transform{});
    commands().emplaceCommand<AttachCommand>(childUUID, parentUUID, AttachRule::KEEP_LOCAL);
    commands().emplaceCommand<DestroyCommand>(parentUUID);

    apply();

    CHECK(m_scene.resolve(childUUID) == entt::null);
}
} // namespace Hellfire::Engine::SceneCommandsTests
