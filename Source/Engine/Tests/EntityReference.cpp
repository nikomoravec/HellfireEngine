#include "EntityReference.hpp"
#include "UUIDv4.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "entt/entity/entity.hpp"

#include <concepts>

namespace Hellfire::Engine::EntityReferenceTests
{
constexpr UUIDv4 SAMPLE_UUID = *UUIDv4::fromString("919108f7-52d1-4320-9bac-f847db4148a8");
constexpr entt::entity SAMPLE_ENTITY{42};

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

TEST_CASE("uuid returns the nil UUID for a reference that does not hold a UUID", "[EntityReference]")
{
    const EntityReference reference = GENERATE(EntityReference{}, EntityReference{SAMPLE_ENTITY});

    CHECK(reference.uuid().isEmpty());
}

TEST_CASE("entity returns null for a reference that does not hold an entity", "[EntityReference]")
{
    const EntityReference reference = GENERATE(EntityReference{}, EntityReference{SAMPLE_UUID});

    CHECK(reference.entity() == entt::null);
}
} // namespace Hellfire::Engine::EntityReferenceTests
