#include "ConstructibleFromInitializerList.hpp"
#include "Components/Camera.hpp"
#include "Components/Transform.hpp"

#include "catch2/catch_test_macros.hpp"

#include <any>
#include <cstdint>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Hellfire::Engine::ConstructibleFromInitializerListTests
{
class ListConstructor final
{
public:
    ListConstructor(std::initializer_list<int32_t> values)
        : m_values(values)
    {
    }

private:
    std::vector<int32_t> m_values;
};

class ExplicitListConstructor final
{
public:
    explicit ExplicitListConstructor(std::initializer_list<int32_t> values)
        : m_values(values)
    {
    }

private:
    std::vector<int32_t> m_values;
};

class WrappedContainer final
{
public:
    explicit WrappedContainer(std::vector<int32_t> values) noexcept
        : m_values(std::move(values))
    {
    }

private:
    std::vector<int32_t> m_values;
};

class Value final
{
public:
    explicit Value(int32_t value) noexcept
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

class Tag final
{
};

TEST_CASE("A standard container is constructible from an initializer list", "[ConstructibleFromInitializerList]")
{
    STATIC_CHECK(ConstructibleFromInitializerList<std::vector<int32_t>>);
    STATIC_CHECK(ConstructibleFromInitializerList<std::vector<std::any>>);
    STATIC_CHECK(ConstructibleFromInitializerList<std::map<int32_t, int32_t>>);
    STATIC_CHECK(ConstructibleFromInitializerList<std::string>);
}

TEST_CASE("A class with an implicit or explicit initializer list constructor is detected", "[ConstructibleFromInitializerList]")
{
    STATIC_CHECK(ConstructibleFromInitializerList<ListConstructor>);
    STATIC_CHECK(ConstructibleFromInitializerList<ExplicitListConstructor>);
}

TEST_CASE("A class that only wraps a container is not constructible from an initializer list", "[ConstructibleFromInitializerList]")
{
    STATIC_CHECK_FALSE(ConstructibleFromInitializerList<WrappedContainer>);
}

TEST_CASE("Ordinary components and tags are not constructible from an initializer list", "[ConstructibleFromInitializerList]")
{
    STATIC_CHECK_FALSE(ConstructibleFromInitializerList<Value>);
    STATIC_CHECK_FALSE(ConstructibleFromInitializerList<Tag>);
    STATIC_CHECK_FALSE(ConstructibleFromInitializerList<Components::Transform>);
    STATIC_CHECK_FALSE(ConstructibleFromInitializerList<Components::Camera>);
}
} // namespace Hellfire::Engine::ConstructibleFromInitializerListTests
