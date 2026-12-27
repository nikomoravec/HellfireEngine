#include "GlobalTransform.hpp"
#include "Rotator.hpp"
#include "Transform.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/quaternion_double.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_double4.hpp"
#include "glm/geometric.hpp"

#include <cmath>
#include <utility>

namespace Hellfire::Engine::GlobalTransformTests
{
constexpr double TOLERANCE = 1e-9;
constexpr glm::dvec3 POSITION{10.0, -20.0, 30.0};
constexpr glm::dvec3 SCALE{0.5, 2.0, 3.0};
constexpr Math::Rotator ROTATOR{30.0, 40.0, 50.0};
constexpr glm::dmat4 MATRIX{
    2.0, 0.0, 0.0, 0.0,
    0.0, 0.5, 0.0, 0.0,
    0.0, 0.0, 3.0, 0.0,
    10.0, -20.0, 30.0, 1.0};

TEST_CASE("A GlobalTransform built from a matrix works in constant evaluation", "[GlobalTransform]")
{
    constexpr GlobalTransform transform{MATRIX};

    STATIC_CHECK(transform.matrix() == MATRIX);
    STATIC_CHECK(transform.position() == POSITION);
    STATIC_CHECK(transform.modelRelativeTo(POSITION)[3] == glm::dvec4{0.0, 0.0, 0.0, 1.0});
    STATIC_CHECK(transform == GlobalTransform{MATRIX});
    STATIC_CHECK(transform != GlobalTransform{glm::dmat4{1.0}});
}

TEST_CASE("position, rotation and forward match the Transform the matrix was built from", "[GlobalTransform]")
{
    const Math::Rotator rotator = GENERATE(Math::Rotator{}, Math::Rotator{30.0, 40.0, 50.0}, Math::Rotator{-60.0, 170.0, -120.0}, Math::Rotator{90.0, 45.0, 0.0});
    const glm::dvec3 scale = GENERATE(glm::dvec3{1.0}, SCALE, glm::dvec3{100.0, 0.01, 1.0});
    const Transform transform{POSITION, rotator, scale};
    const GlobalTransform globalTransform{transform.model()};

    const glm::dquat rotation = globalTransform.rotation();

    CHECK(globalTransform.position() == POSITION);
    CHECK(glm::distance(rotation * Transform::WORLD_FORWARD, transform.forward()) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_RIGHT, transform.right()) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_UP, transform.up()) < TOLERANCE);
    CHECK(glm::distance(globalTransform.forward(), transform.forward()) < TOLERANCE);
}

TEST_CASE("Under shear forward follows the X column and up stays orthogonal to it", "[GlobalTransform]")
{
    const auto [parentScale, childRotator] = GENERATE(table<glm::dvec3, Math::Rotator>({
        {glm::dvec3{1.0, 1.0, 3.0}, Math::Rotator{45.0, 0.0, 0.0}},
        {glm::dvec3{1.0, 3.0, 1.0}, Math::Rotator{0.0, 45.0, 0.0}},
        {glm::dvec3{2.0, 1.0, 3.0}, Math::Rotator{30.0, 40.0, 50.0}},
    }));
    const glm::dmat4 matrix = Transform{glm::dvec3{0.0}, Math::Rotator{}, parentScale}.model() * Transform{POSITION, childRotator, glm::dvec3{1.0}}.model();
    const GlobalTransform globalTransform{matrix};
    const glm::dvec3 expectedForward = glm::normalize(glm::dvec3{matrix[0]});

    const glm::dquat rotation = globalTransform.rotation();
    const glm::dvec3 up = rotation * Transform::WORLD_UP;

    CHECK(glm::distance(globalTransform.forward(), expectedForward) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_FORWARD, expectedForward) < TOLERANCE);
    CHECK(std::abs(glm::dot(up, expectedForward)) < TOLERANCE);
    CHECK(glm::dot(up, glm::dvec3{matrix[2]}) > 0.0);
}

TEST_CASE("A reflection keeps forward along the X column and up along the Z column", "[GlobalTransform]")
{
    const Math::Rotator rotator = GENERATE(Math::Rotator{}, Math::Rotator{30.0, 40.0, 50.0}, Math::Rotator{-60.0, 170.0, -120.0}, Math::Rotator{90.0, 45.0, 0.0});
    const auto [scale, forwardSign, rightSign, upSign] = GENERATE(table<glm::dvec3, double, double, double>({
        {glm::dvec3{-1.0, 1.0, 1.0}, -1.0, -1.0, 1.0},
        {glm::dvec3{1.0, -1.0, 1.0}, 1.0, 1.0, 1.0},
        {glm::dvec3{1.0, 1.0, -1.0}, 1.0, -1.0, -1.0},
        {glm::dvec3{-1.0, -1.0, -1.0}, -1.0, 1.0, -1.0},
        {glm::dvec3{2.0, -3.0, 4.0}, 1.0, 1.0, 1.0},
    }));
    const Transform transform{POSITION, rotator, scale};
    const GlobalTransform globalTransform{transform.model()};

    const glm::dquat rotation = globalTransform.rotation();

    CHECK(glm::distance(rotation * Transform::WORLD_FORWARD, transform.forward() * forwardSign) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_RIGHT, transform.right() * rightSign) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_UP, transform.up() * upSign) < TOLERANCE);
    CHECK(glm::distance(globalTransform.forward(), rotation * Transform::WORLD_FORWARD) < TOLERANCE);
}

TEST_CASE("rotation falls back to no rotation for a degenerate X or Z axis", "[GlobalTransform]")
{
    const glm::dvec3 scale = GENERATE(glm::dvec3{0.0, 1.0, 1.0}, glm::dvec3{1e-9, 2.0, 3.0}, glm::dvec3{1.0, 1.0, 0.0}, glm::dvec3{0.0});
    const GlobalTransform globalTransform{Transform{POSITION, ROTATOR, scale}.model()};

    const glm::dquat rotation = globalTransform.rotation();

    CHECK(rotation == glm::dquat::wxyz(1.0, 0.0, 0.0, 0.0));
}

TEST_CASE("rotation falls back to no rotation for a Z axis parallel to the X axis", "[GlobalTransform]")
{
    constexpr glm::dmat4 matrix{
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        2.0, 0.0, 0.0, 0.0,
        10.0, -20.0, 30.0, 1.0};

    const glm::dquat rotation = GlobalTransform{matrix}.rotation();

    CHECK(rotation == glm::dquat::wxyz(1.0, 0.0, 0.0, 0.0));
}

TEST_CASE("forward falls back to world forward for a degenerate X axis", "[GlobalTransform]")
{
    const GlobalTransform globalTransform{Transform{POSITION, ROTATOR, glm::dvec3{0.0, 1.0, 1.0}}.model()};

    CHECK(globalTransform.forward() == Transform::WORLD_FORWARD);
}

TEST_CASE("forward accepts a collapsed Y or Z axis", "[GlobalTransform]")
{
    const glm::dvec3 scale = GENERATE(glm::dvec3{1.0, 1.0, 0.0}, glm::dvec3{2.0, 3.0, 0.0}, glm::dvec3{1.0, 0.0, 1.0}, glm::dvec3{1.0, 0.0, 0.0});
    const Transform transform{POSITION, ROTATOR, scale};

    const glm::dvec3 forward = GlobalTransform{transform.model()}.forward();

    CHECK(glm::distance(forward, transform.forward()) < TOLERANCE);
}

TEST_CASE("rotation accepts a collapsed Y axis and a tiny scale above the degenerate limit", "[GlobalTransform]")
{
    const glm::dvec3 scale = GENERATE(glm::dvec3{1.0, 0.0, 1.0}, glm::dvec3{1e-6, 2.0, 3.0}, glm::dvec3{1.0, 2.0, 1e-6});
    const Transform transform{POSITION, ROTATOR, scale};

    const glm::dquat rotation = GlobalTransform{transform.model()}.rotation();

    CHECK(glm::distance(rotation * Transform::WORLD_FORWARD, transform.forward()) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_RIGHT, transform.right()) < TOLERANCE);
    CHECK(glm::distance(rotation * Transform::WORLD_UP, transform.up()) < TOLERANCE);
}

TEST_CASE("modelRelativeTo moves only the translation", "[GlobalTransform]")
{
    const glm::dvec3 origin = GENERATE(glm::dvec3{0.0}, POSITION, glm::dvec3{1e6, -2e6, 3e6});
    const GlobalTransform globalTransform{Transform{POSITION, ROTATOR, SCALE}.model()};

    const glm::dmat4 result = globalTransform.modelRelativeTo(origin);

    CHECK(result[0] == globalTransform.matrix()[0]);
    CHECK(result[1] == globalTransform.matrix()[1]);
    CHECK(result[2] == globalTransform.matrix()[2]);
    CHECK(result[3] == glm::dvec4{POSITION - origin, 1.0});
}

TEST_CASE("A default GlobalTransform is the identity at version zero", "[GlobalTransform]")
{
    STATIC_CHECK(VersionedComponent<GlobalTransform>);
    STATIC_CHECK(GlobalTransform{}.matrix() == glm::dmat4{1.0});
    STATIC_CHECK(GlobalTransform{}.version() == 0u);
    STATIC_CHECK(GlobalTransform{MATRIX}.version() == 0u);
}

TEST_CASE("Copy and move construction of a GlobalTransform keep the version", "[GlobalTransform]")
{
    GlobalTransform source{};
    source = GlobalTransform{MATRIX};
    GlobalTransform movable{source};

    const GlobalTransform copied{source};
    const GlobalTransform moved{std::move(movable)};

    CHECK(copied.version() == 1u);
    CHECK(moved.version() == 1u);
    CHECK(copied.matrix() == MATRIX);
    CHECK(moved.matrix() == MATRIX);
}

TEST_CASE("Assigning a GlobalTransform copies the matrix and moves the version past both versions", "[GlobalTransform]")
{
    GlobalTransform first{};
    GlobalTransform second{MATRIX};

    first = second;
    CHECK(first.matrix() == MATRIX);
    CHECK(first.version() == 1u);

    second = first;
    CHECK(second.version() == 2u);

    first = std::move(second);
    CHECK(first.matrix() == MATRIX);
    CHECK(first.version() == 3u);
}

TEST_CASE("GlobalTransform operator== compares only the matrix", "[GlobalTransform]")
{
    GlobalTransform assigned{};
    assigned = GlobalTransform{MATRIX};

    CHECK(assigned.version() != GlobalTransform{MATRIX}.version());
    CHECK(assigned == GlobalTransform{MATRIX});
    CHECK(assigned != GlobalTransform{});
}
} // namespace Hellfire::Engine::GlobalTransformTests
