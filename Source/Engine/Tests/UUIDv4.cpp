#include "UUIDv4.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "catch2/generators/catch_generators_range.hpp"

#include "fmt/format.h"

#include <array>
#include <compare>
#include <cstddef>
#include <expected>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

namespace Hellfire::Engine::UUIDv4Tests
{
using UUIDv4Result = std::expected<UUIDv4, UUIDv4::Error>;

constexpr std::string_view SAMPLE_TEXT = "919108f7-52d1-4320-9bac-f847db4148a8";
constexpr std::string_view SAMPLE_UPPERCASE_TEXT = "919108F7-52D1-4320-9BAC-F847DB4148A8";
constexpr std::string_view NIL_TEXT = "00000000-0000-0000-0000-000000000000";

constexpr std::array<std::byte, UUIDv4::BYTE_LENGTH> SAMPLE_BYTES{
    std::byte{0x91},
    std::byte{0x91},
    std::byte{0x08},
    std::byte{0xF7},
    std::byte{0x52},
    std::byte{0xD1},
    std::byte{0x43},
    std::byte{0x20},
    std::byte{0x9B},
    std::byte{0xAC},
    std::byte{0xF8},
    std::byte{0x47},
    std::byte{0xDB},
    std::byte{0x41},
    std::byte{0x48},
    std::byte{0xA8},
};

constexpr std::size_t VERSION_BYTE_INDEX = 6;
constexpr std::size_t VARIANT_BYTE_INDEX = 8;
constexpr std::size_t VERSION_TEXT_INDEX = 14;
constexpr std::size_t VARIANT_TEXT_INDEX = 19;

TEST_CASE("Default UUIDv4 is the nil UUID", "[UUIDv4]")
{
    const UUIDv4 uuid{};
    const std::array<char, UUIDv4::STRING_LENGTH> text = uuid.toChars();

    CHECK(uuid.isEmpty());
    CHECK(uuid.bytes() == std::array<std::byte, UUIDv4::BYTE_LENGTH>{});
    CHECK(std::string_view{text.data(), text.size()} == NIL_TEXT);
}

TEST_CASE("UUIDv4::fromString reads the bytes of a version 4 UUID in order", "[UUIDv4]")
{
    const UUIDv4Result uuid = UUIDv4::fromString(SAMPLE_TEXT);

    REQUIRE(uuid.has_value());
    CHECK(uuid->bytes() == SAMPLE_BYTES);
    CHECK_FALSE(uuid->isEmpty());
}

TEST_CASE("UUIDv4::fromString accepts uppercase and mixed-case hex digits", "[UUIDv4]")
{
    const UUIDv4Result lowercase = UUIDv4::fromString(SAMPLE_TEXT);

    REQUIRE(lowercase.has_value());
    CHECK(UUIDv4::fromString(SAMPLE_UPPERCASE_TEXT) == *lowercase);
    CHECK(UUIDv4::fromString("919108f7-52D1-4320-9bAc-F847db4148A8") == *lowercase);
}

TEST_CASE("UUIDv4::fromString accepts the nil UUID", "[UUIDv4]")
{
    const UUIDv4Result uuid = UUIDv4::fromString(NIL_TEXT);

    REQUIRE(uuid.has_value());
    CHECK(uuid->isEmpty());
    CHECK(*uuid == UUIDv4{});
}

TEST_CASE("UUIDv4::fromString parses exactly the characters inside the view", "[UUIDv4]")
{
    constexpr std::string_view longer{"919108f7-52d1-4320-9bac-f847db4148a8ff"};

    CHECK(UUIDv4::fromString(longer.substr(0, UUIDv4::STRING_LENGTH)) == UUIDv4::fromString(SAMPLE_TEXT));
    CHECK(UUIDv4::fromString(longer) == std::unexpected{UUIDv4::Error::INVALID_LENGTH});
}

TEST_CASE("UUIDv4::fromString rejects text of the wrong length", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "",
                                           "919108f7-52d1-4320-9bac-f847db4148a",
                                           "919108f7-52d1-4320-9bac-f847db4148a80",
                                           "919108f752d143209bacf847db4148a8",
                                           "{919108f7-52d1-4320-9bac-f847db4148a8}",
                                           "urn:uuid:919108f7-52d1-4320-9bac-f847db4148a8",
                                           std::string_view{"919108f7-52d1-4320-9bac-f847db4148a8\0", 37});
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text) == std::unexpected{UUIDv4::Error::INVALID_LENGTH});
}

TEST_CASE("UUIDv4::fromString requires a hyphen at every group boundary", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "919108f7_52d1-4320-9bac-f847db4148a8",
                                           "919108f7-52d1_4320-9bac-f847db4148a8",
                                           "919108f7-52d1-4320_9bac-f847db4148a8",
                                           "919108f7-52d1-4320-9bac_f847db4148a8",
                                           "919108f-752d1-4320-9bac-f847db4148a8");
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text) == std::unexpected{UUIDv4::Error::MISSING_HYPHEN});
}

TEST_CASE("UUIDv4::fromString rejects characters that are not hex digits", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "g19108f7-52d1-4320-9bac-f847db4148a8",
                                           "919108f7-52d1-4320-9bac-f847db4148aG",
                                           "9-9108f7-52d1-4320-9bac-f847db4148a8",
                                           " 19108f7-52d1-4320-9bac-f847db4148a8",
                                           "+19108f7-52d1-4320-9bac-f847db4148a8",
                                           "-19108f7-52d1-4320-9bac-f847db4148a8",
                                           "0x9108f7-52d1-4320-9bac-f847db4148a8",
                                           "919108f7-52d1-4320-9bac-f847db4148a\xC3");
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text) == std::unexpected{UUIDv4::Error::INVALID_HEX_DIGIT});
}

TEST_CASE("UUIDv4::fromString rejects UUIDs of other versions", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "919108f7-52d1-0320-9bac-f847db4148a8",
                                           "919108f7-52d1-1320-9bac-f847db4148a8",
                                           "919108f7-52d1-7320-9bac-f847db4148a8",
                                           "919108f7-52d1-f320-9bac-f847db4148a8",
                                           "ffffffff-ffff-ffff-ffff-ffffffffffff");
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text) == std::unexpected{UUIDv4::Error::NOT_VERSION_4});
}

TEST_CASE("UUIDv4::fromString accepts every RFC 9562 variant digit", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "919108f7-52d1-4320-8bac-f847db4148a8",
                                           "919108f7-52d1-4320-9bac-f847db4148a8",
                                           "919108f7-52d1-4320-abac-f847db4148a8",
                                           "919108f7-52d1-4320-Bbac-f847db4148a8");
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text).has_value());
}

TEST_CASE("UUIDv4::fromString rejects variants other than RFC 9562", "[UUIDv4]")
{
    const std::string_view text = GENERATE(as<std::string_view>{},
                                           "919108f7-52d1-4320-0bac-f847db4148a8",
                                           "919108f7-52d1-4320-7bac-f847db4148a8",
                                           "919108f7-52d1-4320-cbac-f847db4148a8",
                                           "919108f7-52d1-4320-fbac-f847db4148a8");
    CAPTURE(text);

    CHECK(UUIDv4::fromString(text) == std::unexpected{UUIDv4::Error::NOT_VERSION_4});
}

TEST_CASE("UUIDv4 prints itself as lowercase text that parses back to the same UUID", "[UUIDv4]")
{
    const UUIDv4Result uuid = UUIDv4::fromString(SAMPLE_UPPERCASE_TEXT);
    REQUIRE(uuid.has_value());

    const std::array<char, UUIDv4::STRING_LENGTH> text = uuid->toChars();
    const std::string_view textView{text.data(), text.size()};

    CHECK(textView == SAMPLE_TEXT);
    CHECK(UUIDv4::fromString(textView) == *uuid);
}

TEST_CASE("UUIDv4::fromBytes keeps the bytes of a version 4 or nil UUID", "[UUIDv4]")
{
    const UUIDv4Result uuid = UUIDv4::fromBytes(SAMPLE_BYTES);
    const UUIDv4Result nil = UUIDv4::fromBytes(std::array<std::byte, UUIDv4::BYTE_LENGTH>{});

    REQUIRE(uuid.has_value());
    REQUIRE(nil.has_value());
    CHECK(uuid->bytes() == SAMPLE_BYTES);
    CHECK(*uuid == UUIDv4::fromString(SAMPLE_TEXT));
    CHECK(*nil == UUIDv4{});
}

TEST_CASE("UUIDv4::fromBytes rejects bytes without the version 4 layout", "[UUIDv4]")
{
    std::array<std::byte, UUIDv4::BYTE_LENGTH> wrongVersion = SAMPLE_BYTES;
    wrongVersion[VERSION_BYTE_INDEX] = std::byte{0x13};

    std::array<std::byte, UUIDv4::BYTE_LENGTH> wrongVariant = SAMPLE_BYTES;
    wrongVariant[VARIANT_BYTE_INDEX] = std::byte{0xCB};

    std::array<std::byte, UUIDv4::BYTE_LENGTH> allBitsSet{};
    allBitsSet.fill(std::byte{0xFF});

    CHECK(UUIDv4::fromBytes(wrongVersion) == std::unexpected{UUIDv4::Error::NOT_VERSION_4});
    CHECK(UUIDv4::fromBytes(wrongVariant) == std::unexpected{UUIDv4::Error::NOT_VERSION_4});
    CHECK(UUIDv4::fromBytes(allBitsSet) == std::unexpected{UUIDv4::Error::NOT_VERSION_4});
}

TEST_CASE("UUIDv4 parsing and printing work in constant evaluation", "[UUIDv4]")
{
    constexpr UUIDv4Result uuid = UUIDv4::fromString(SAMPLE_TEXT);
    constexpr std::array<char, UUIDv4::STRING_LENGTH> text = uuid->toChars();

    STATIC_CHECK(uuid.has_value());
    STATIC_CHECK(uuid->bytes() == SAMPLE_BYTES);
    STATIC_CHECK(std::string_view{text.data(), text.size()} == SAMPLE_TEXT);
    STATIC_CHECK(UUIDv4::fromBytes(SAMPLE_BYTES) == uuid);
    STATIC_CHECK(UUIDv4::fromString(NIL_TEXT) == UUIDv4{});
    STATIC_CHECK(UUIDv4::fromString("not a uuid") == std::unexpected{UUIDv4::Error::INVALID_LENGTH});
}

TEST_CASE("UUIDv4::generate makes version 4 UUIDs that survive text and byte round trips", "[UUIDv4]")
{
    for (int iteration = 0; iteration < 256; iteration++)
    {
        const UUIDv4 uuid = UUIDv4::generate();
        const std::array<char, UUIDv4::STRING_LENGTH> text = uuid.toChars();
        const std::string_view textView{text.data(), text.size()};
        CAPTURE(textView);

        CHECK_FALSE(uuid.isEmpty());
        CHECK(text[VERSION_TEXT_INDEX] == '4');
        CHECK(std::string_view{"89ab"}.contains(text[VARIANT_TEXT_INDEX]));
        CHECK(UUIDv4::fromString(textView) == uuid);
        CHECK(UUIDv4::fromBytes(uuid.bytes()) == uuid);
    }
}

TEST_CASE("UUIDv4::generate does not repeat", "[UUIDv4]")
{
    constexpr std::size_t COUNT = 10000;
    std::unordered_set<UUIDv4> generated{};

    for (std::size_t index = 0; index < COUNT; index++)
    {
        generated.insert(UUIDv4::generate());
    }

    CHECK(generated.size() == COUNT);
}

TEST_CASE("Changing any single byte gives a different UUIDv4 and hash", "[UUIDv4]")
{
    const std::size_t index = GENERATE(range(std::size_t{0}, UUIDv4::BYTE_LENGTH));
    CAPTURE(index);

    const UUIDv4Result sample = UUIDv4::fromBytes(SAMPLE_BYTES);
    REQUIRE(sample.has_value());

    std::array<std::byte, UUIDv4::BYTE_LENGTH> changedBytes = SAMPLE_BYTES;
    changedBytes[index] ^= std::byte{0x01};

    const UUIDv4Result changed = UUIDv4::fromBytes(changedBytes);
    REQUIRE(changed.has_value());

    CHECK(*changed != *sample);
    CHECK(std::hash<UUIDv4>{}(*changed) != std::hash<UUIDv4>{}(*sample));
}

TEST_CASE("UUIDv4 orders byte by byte, the same way as its lowercase text", "[UUIDv4]")
{
    const UUIDv4Result lowFirstByte = UUIDv4::fromString("0fffffff-ffff-4fff-bfff-ffffffffffff");
    const UUIDv4Result highFirstByte = UUIDv4::fromString("10000000-0000-4000-8000-000000000000");
    const UUIDv4Result highLastByte = UUIDv4::fromString("10000000-0000-4000-8000-000000000001");

    REQUIRE(lowFirstByte.has_value());
    REQUIRE(highFirstByte.has_value());
    REQUIRE(highLastByte.has_value());

    CHECK(UUIDv4{} < *lowFirstByte);
    CHECK(*lowFirstByte < *highFirstByte);
    CHECK(*highFirstByte < *highLastByte);
    CHECK(std::is_gt(*highLastByte <=> *lowFirstByte));

    for (int iteration = 0; iteration < 256; iteration++)
    {
        const UUIDv4 first = UUIDv4::generate();
        const UUIDv4 second = UUIDv4::generate();
        const std::string firstText = fmt::format("{}", first);
        const std::string secondText = fmt::format("{}", second);
        CAPTURE(firstText, secondText);

        CHECK((first <=> second) == (firstText <=> secondText));
    }
}

TEST_CASE("UUIDv4 works as a key in hashed and ordered containers", "[UUIDv4]")
{
    const UUIDv4Result sample = UUIDv4::fromString(SAMPLE_TEXT);
    const UUIDv4Result uppercase = UUIDv4::fromString(SAMPLE_UPPERCASE_TEXT);

    REQUIRE(sample.has_value());
    REQUIRE(uppercase.has_value());

    const std::unordered_map<UUIDv4, int> hashed{{*sample, 1}};
    const std::map<UUIDv4, int> ordered{{*sample, 1}};

    CHECK(hashed.contains(*uppercase));
    CHECK(ordered.contains(*uppercase));
    CHECK_FALSE(hashed.contains(UUIDv4{}));
    CHECK_FALSE(ordered.contains(UUIDv4{}));
}

TEST_CASE("fmt prints UUIDv4 as lowercase text and honours string format specs", "[UUIDv4]")
{
    const UUIDv4Result uuid = UUIDv4::fromString(SAMPLE_UPPERCASE_TEXT);
    REQUIRE(uuid.has_value());

    CHECK(fmt::format("{}", *uuid) == SAMPLE_TEXT);
    CHECK(fmt::format("{}", UUIDv4{}) == NIL_TEXT);
    CHECK(fmt::format("[{:>38}]", *uuid) == "[  919108f7-52d1-4320-9bac-f847db4148a8]");
    CHECK(fmt::format("{:.8}", *uuid) == "919108f7");
}

TEST_CASE("UUIDv4 can only be built from bytes or text through the validating factories", "[UUIDv4]")
{
    STATIC_CHECK(!std::is_constructible_v<UUIDv4, std::span<const std::byte, UUIDv4::BYTE_LENGTH>>);
    STATIC_CHECK(!std::is_constructible_v<UUIDv4, std::array<std::byte, UUIDv4::BYTE_LENGTH>>);
    STATIC_CHECK(!std::is_constructible_v<UUIDv4, std::string_view>);
}

TEST_CASE("UUIDv4 is a trivially copyable 16-byte value", "[UUIDv4]")
{
    STATIC_CHECK(std::is_trivially_copyable_v<UUIDv4>);
    STATIC_CHECK(sizeof(UUIDv4) == UUIDv4::BYTE_LENGTH);
    STATIC_CHECK(UUIDv4::BYTE_LENGTH == 16);
    STATIC_CHECK(UUIDv4::STRING_LENGTH == 36);
    STATIC_CHECK(std::is_same_v<decltype(UUIDv4{}.bytes()), std::array<std::byte, UUIDv4::BYTE_LENGTH>>);
}
} // namespace Hellfire::Engine::UUIDv4Tests
