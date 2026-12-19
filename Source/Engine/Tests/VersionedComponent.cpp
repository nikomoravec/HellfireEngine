#include "VersionedComponent.hpp"

#include "catch2/catch_test_macros.hpp"
#include "glm/ext/vector_double3.hpp"

#include <algorithm>
#include <cstdint>

namespace Hellfire::Engine::VersionedComponentTests
{
class Versioned final
{
public:
    constexpr Versioned() noexcept
        : m_position(0.0)
        , m_version(0)
    {
    }

    constexpr Versioned(const Versioned& other) noexcept = default;
    constexpr Versioned(Versioned&& other) noexcept = default;

    constexpr Versioned& operator=(const Versioned& other) noexcept
    {
        m_position = other.m_position;
        m_version = std::max(m_version, other.m_version) + 1;

        return *this;
    }

    constexpr Versioned& operator=(Versioned&& other) noexcept
    {
        return *this = other;
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

    constexpr bool operator==(const Versioned& other) const noexcept
    {
        return m_position == other.m_position;
    }

private:
    glm::dvec3 m_position;
    uint32_t m_version;
};

class DefaultedEquality final
{
public:
    constexpr DefaultedEquality() noexcept
        : m_position(0.0)
        , m_version(0)
    {
    }

    constexpr DefaultedEquality(const DefaultedEquality& other) noexcept = default;

    constexpr DefaultedEquality& operator=(const DefaultedEquality& other) noexcept
    {
        m_position = other.m_position;
        m_version = std::max(m_version, other.m_version) + 1;

        return *this;
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

    constexpr bool operator==(const DefaultedEquality& other) const noexcept = default;

private:
    glm::dvec3 m_position;
    uint32_t m_version;
};

class DefaultedAssignment final
{
public:
    constexpr DefaultedAssignment() noexcept
        : m_position(0.0)
        , m_version(0)
    {
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

    constexpr bool operator==(const DefaultedAssignment& other) const noexcept
    {
        return m_position == other.m_position;
    }

private:
    glm::dvec3 m_position;
    uint32_t m_version;
};

class Unversioned final
{
public:
    constexpr bool operator==(const Unversioned& other) const noexcept = default;
};

class ThrowingVersion final
{
public:
    constexpr ThrowingVersion() noexcept
        : m_version(0)
    {
    }

    [[nodiscard]] constexpr uint32_t version() const
    {
        return m_version;
    }

    constexpr bool operator==(const ThrowingVersion&) const noexcept
    {
        return true;
    }

private:
    uint32_t m_version;
};

class WideVersion final
{
public:
    constexpr WideVersion() noexcept
        : m_version(0)
    {
    }

    [[nodiscard]] constexpr uint64_t version() const noexcept
    {
        return m_version;
    }

    constexpr bool operator==(const WideVersion&) const noexcept
    {
        return true;
    }

private:
    uint64_t m_version;
};

class NoDefaultConstructor final
{
public:
    constexpr explicit NoDefaultConstructor(uint32_t version) noexcept
        : m_version(version)
    {
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

    constexpr bool operator==(const NoDefaultConstructor& other) const noexcept = default;

private:
    uint32_t m_version;
};

class NotComparable final
{
public:
    constexpr NotComparable() noexcept
        : m_version(0)
    {
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

private:
    uint32_t m_version;
};

TEST_CASE("A component whose assignment bumps the version and whose equality ignores it is versioned", "[VersionedComponent]")
{
    STATIC_CHECK(VersionedComponent<Versioned>);
}

TEST_CASE("A defaulted operator== compares the version too, so the component is rejected", "[VersionedComponent]")
{
    STATIC_CHECK_FALSE(VersionedComponent<DefaultedEquality>);
}

TEST_CASE("A defaulted assignment copies the version instead of bumping it, so the component is rejected", "[VersionedComponent]")
{
    STATIC_CHECK_FALSE(VersionedComponent<DefaultedAssignment>);
}

TEST_CASE("A component without a noexcept uint32_t version is rejected", "[VersionedComponent]")
{
    STATIC_CHECK_FALSE(VersionedComponent<Unversioned>);
    STATIC_CHECK_FALSE(VersionedComponent<ThrowingVersion>);
    STATIC_CHECK_FALSE(VersionedComponent<WideVersion>);
}

TEST_CASE("A component that cannot be default constructed or compared is rejected", "[VersionedComponent]")
{
    STATIC_CHECK_FALSE(VersionedComponent<NoDefaultConstructor>);
    STATIC_CHECK_FALSE(VersionedComponent<NotComparable>);
}
} // namespace Hellfire::Engine::VersionedComponentTests
