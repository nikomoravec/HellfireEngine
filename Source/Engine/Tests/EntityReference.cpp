#include "EntityReference.hpp"
#include "Logger.hpp"
#include "UUIDv4.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "entt/entity/entity.hpp"

#include <algorithm>
#include <concepts>
#include <memory>
#include <string>
#include <vector>

namespace Hellfire::Engine::EntityReferenceTests
{
constexpr UUIDv4 SAMPLE_UUID = *UUIDv4::fromString("919108f7-52d1-4320-9bac-f847db4148a8");
constexpr entt::entity SAMPLE_ENTITY{42};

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

class DefaultLoggerFixture
{
public:
    DefaultLoggerFixture()
        : m_messages()
        , m_logger()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    [[nodiscard]] bool wasLogged(const std::string& text) const noexcept
    {
        return std::ranges::any_of(m_messages, [&text](const std::string& message) { return message.find(text) != std::string::npos; });
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
};

TEST_CASE("A default EntityReference is empty and not valid", "[EntityReference]")
{
    constexpr EntityReference reference{};

    STATIC_CHECK(reference.kind() == EntityReference::Kind::EMPTY);
    STATIC_CHECK_FALSE(reference.isValid());
    STATIC_CHECK_FALSE(reference.holdsUUID());
    STATIC_CHECK_FALSE(reference.holdsEntity());
}

TEST_CASE("An EntityReference built from the nil UUID or from a null entity is empty", "[EntityReference]")
{
    constexpr EntityReference fromNilUUID{UUIDv4{}};
    constexpr EntityReference fromNullEntity{entt::null};

    STATIC_CHECK(fromNilUUID.kind() == EntityReference::Kind::EMPTY);
    STATIC_CHECK_FALSE(fromNilUUID.isValid());
    STATIC_CHECK_FALSE(fromNilUUID.holdsUUID());
    STATIC_CHECK(fromNullEntity.kind() == EntityReference::Kind::EMPTY);
    STATIC_CHECK_FALSE(fromNullEntity.isValid());
    STATIC_CHECK_FALSE(fromNullEntity.holdsEntity());
}

TEST_CASE("An EntityReference built from a UUID is valid and holds that UUID", "[EntityReference]")
{
    constexpr EntityReference reference{SAMPLE_UUID};

    STATIC_CHECK(reference.kind() == EntityReference::Kind::UUID);
    STATIC_CHECK(reference.isValid());
    STATIC_CHECK(reference.holdsUUID());
    STATIC_CHECK_FALSE(reference.holdsEntity());
    STATIC_CHECK(reference.uuid() == SAMPLE_UUID);
}

TEST_CASE("An EntityReference built from an entt::entity is valid and holds that entity", "[EntityReference]")
{
    constexpr EntityReference reference{SAMPLE_ENTITY};

    STATIC_CHECK(reference.kind() == EntityReference::Kind::ENTITY);
    STATIC_CHECK(reference.isValid());
    STATIC_CHECK(reference.holdsEntity());
    STATIC_CHECK_FALSE(reference.holdsUUID());
    STATIC_CHECK(reference.entity() == SAMPLE_ENTITY);
}

TEST_CASE("A UUID and an entt::entity convert to an EntityReference implicitly", "[EntityReference]")
{
    STATIC_CHECK(std::convertible_to<UUIDv4, EntityReference>);
    STATIC_CHECK(std::convertible_to<entt::entity, EntityReference>);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "uuid reports a reference that does not hold a UUID and returns the nil UUID", "[EntityReference]")
{
    const auto [reference, kindName] = GENERATE(table<EntityReference, std::string>({
        {EntityReference{}, "EMPTY"},
        {EntityReference{SAMPLE_ENTITY}, "ENTITY"},
    }));

    CHECK(reference.uuid().isEmpty());
    CHECK(wasLogged("Cannot take the UUID of an EntityReference of kind " + kindName));
}

TEST_CASE_METHOD(DefaultLoggerFixture, "entity reports a reference that does not hold an entity and returns null", "[EntityReference]")
{
    const auto [reference, kindName] = GENERATE(table<EntityReference, std::string>({
        {EntityReference{}, "EMPTY"},
        {EntityReference{SAMPLE_UUID}, "UUID"},
    }));

    CHECK(reference.entity() == entt::null);
    CHECK(wasLogged("Cannot take the entity of an EntityReference of kind " + kindName));
}
} // namespace Hellfire::Engine::EntityReferenceTests
