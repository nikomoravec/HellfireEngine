#include "Graphics/Std140.hpp"
#include "StaticOnly.hpp"

#include "catch2/catch_test_macros.hpp"
#include "glm/ext/matrix_float3x3.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>

namespace Hellfire::Engine::Graphics::Std140Tests
{
template<typename... Ts>
concept Packable = requires(const Ts&... values) { Std140::pack(values...); };

class Block final : public StaticOnly
{
public:
    template<Std140Type T>
    [[nodiscard]] static T read(std::span<const std::byte> bytes, std::size_t offset)
    {
        T value{};
        std::memcpy(&value, bytes.subspan(offset, sizeof(T)).data(), sizeof(T));

        return value;
    }

    [[nodiscard]] static bool isZero(std::span<const std::byte> bytes, std::size_t offset, std::size_t size)
    {
        return std::ranges::all_of(bytes.subspan(offset, size), [](std::byte byte) { return byte == std::byte{0}; });
    }
};

TEST_CASE("Only the types with a known std140 layout are accepted", "[Std140]")
{
    STATIC_CHECK(Std140Type<float>);
    STATIC_CHECK(Std140Type<int32_t>);
    STATIC_CHECK(Std140Type<uint32_t>);
    STATIC_CHECK(Std140Type<glm::vec2>);
    STATIC_CHECK(Std140Type<glm::vec3>);
    STATIC_CHECK(Std140Type<glm::vec4>);
    STATIC_CHECK(Std140Type<glm::mat4>);

    STATIC_CHECK_FALSE(Std140Type<bool>);
    STATIC_CHECK_FALSE(Std140Type<double>);
    STATIC_CHECK_FALSE(Std140Type<glm::dvec3>);
    STATIC_CHECK_FALSE(Std140Type<glm::mat3>);
}

TEST_CASE("pack needs at least one value and only accepted types", "[Std140]")
{
    STATIC_CHECK(Packable<float>);
    STATIC_CHECK(Packable<glm::mat4, glm::vec3, float>);

    STATIC_CHECK_FALSE(Packable<>);
    STATIC_CHECK_FALSE(Packable<double>);
    STATIC_CHECK_FALSE(Packable<glm::vec4, bool>);
}

TEST_CASE("align rounds an offset up to the alignment", "[Std140]")
{
    STATIC_CHECK(Std140::align(0, 16) == 0);
    STATIC_CHECK(Std140::align(1, 16) == 16);
    STATIC_CHECK(Std140::align(15, 16) == 16);
    STATIC_CHECK(Std140::align(16, 16) == 16);
    STATIC_CHECK(Std140::align(17, 16) == 32);
    STATIC_CHECK(Std140::align(12, 4) == 12);
    STATIC_CHECK(Std140::align(12, 8) == 16);
}

TEST_CASE("The size of a block is a multiple of 16 bytes", "[Std140]")
{
    STATIC_CHECK(Std140::size<float>() == 16);
    STATIC_CHECK(Std140::size<glm::vec2>() == 16);
    STATIC_CHECK(Std140::size<glm::vec3>() == 16);
    STATIC_CHECK(Std140::size<glm::vec4>() == 16);
    STATIC_CHECK(Std140::size<glm::mat4>() == 64);
    STATIC_CHECK(Std140::size<glm::vec4, float>() == 32);
    STATIC_CHECK(Std140::size<float, float, float, float, float>() == 32);
}

TEST_CASE("The size of a block depends on the order of the values", "[Std140]")
{
    STATIC_CHECK(Std140::size<glm::vec3, float>() == 16);
    STATIC_CHECK(Std140::size<float, glm::vec3>() == 32);
    STATIC_CHECK(Std140::size<float, float, glm::vec2>() == 16);
    STATIC_CHECK(Std140::size<float, glm::vec2, float>() == 32);
}

TEST_CASE("Scalars follow each other without gaps", "[Std140]")
{
    const auto bytes = Std140::pack(1.5f, int32_t{-2}, uint32_t{3'000'000'000}, 4.5f);

    REQUIRE(bytes.size() == 16);
    CHECK(Block::read<float>(bytes, 0) == 1.5f);
    CHECK(Block::read<int32_t>(bytes, 4) == -2);
    CHECK(Block::read<uint32_t>(bytes, 8) == 3'000'000'000);
    CHECK(Block::read<float>(bytes, 12) == 4.5f);
}

TEST_CASE("A two-component vector starts at a multiple of 8 bytes", "[Std140]")
{
    const auto bytes = Std140::pack(1.0f, glm::vec2(2.0f, 3.0f), 4.0f);

    REQUIRE(bytes.size() == 32);
    CHECK(Block::read<float>(bytes, 0) == 1.0f);
    CHECK(Block::read<glm::vec2>(bytes, 8) == glm::vec2(2.0f, 3.0f));
    CHECK(Block::read<float>(bytes, 16) == 4.0f);
}

TEST_CASE("A scalar takes the last four bytes after a three-component vector", "[Std140]")
{
    const auto bytes = Std140::pack(glm::vec3(1.0f, 2.0f, 3.0f), 4.0f);

    REQUIRE(bytes.size() == 16);
    CHECK(Block::read<glm::vec3>(bytes, 0) == glm::vec3(1.0f, 2.0f, 3.0f));
    CHECK(Block::read<float>(bytes, 12) == 4.0f);
}

TEST_CASE("Three- and four-component vectors start at a multiple of 16 bytes", "[Std140]")
{
    const auto bytes = Std140::pack(1.0f, glm::vec3(2.0f, 3.0f, 4.0f), glm::vec4(5.0f, 6.0f, 7.0f, 8.0f));

    REQUIRE(bytes.size() == 48);
    CHECK(Block::read<float>(bytes, 0) == 1.0f);
    CHECK(Block::read<glm::vec3>(bytes, 16) == glm::vec3(2.0f, 3.0f, 4.0f));
    CHECK(Block::read<glm::vec4>(bytes, 32) == glm::vec4(5.0f, 6.0f, 7.0f, 8.0f));
}

TEST_CASE("A matrix is stored by columns from a multiple of 16 bytes", "[Std140]")
{
    const glm::vec4 firstColumn(1.0f, 2.0f, 3.0f, 4.0f);
    const glm::vec4 secondColumn(5.0f, 6.0f, 7.0f, 8.0f);
    const glm::vec4 thirdColumn(9.0f, 10.0f, 11.0f, 12.0f);
    const glm::vec4 fourthColumn(13.0f, 14.0f, 15.0f, 16.0f);

    const auto bytes = Std140::pack(17.0f, glm::mat4(firstColumn, secondColumn, thirdColumn, fourthColumn), 18.0f);

    REQUIRE(bytes.size() == 96);
    CHECK(Block::read<float>(bytes, 0) == 17.0f);
    CHECK(Block::read<glm::vec4>(bytes, 16) == firstColumn);
    CHECK(Block::read<glm::vec4>(bytes, 32) == secondColumn);
    CHECK(Block::read<glm::vec4>(bytes, 48) == thirdColumn);
    CHECK(Block::read<glm::vec4>(bytes, 64) == fourthColumn);
    CHECK(Block::read<float>(bytes, 80) == 18.0f);
}

TEST_CASE("The bytes between and after the values are zero", "[Std140]")
{
    const auto bytes = Std140::pack(1.0f, glm::vec4(2.0f), 3.0f);

    REQUIRE(bytes.size() == 48);
    CHECK(Block::isZero(bytes, 4, 12));
    CHECK(Block::isZero(bytes, 36, 12));
}
} // namespace Hellfire::Engine::Graphics::Std140Tests
