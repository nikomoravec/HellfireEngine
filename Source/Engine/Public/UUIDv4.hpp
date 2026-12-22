#pragma once

#include "Assertion.hpp"

#include "fmt/format.h"

#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <functional>
#include <random>
#include <span>
#include <string_view>
#include <system_error>

namespace Hellfire::Engine
{
class UUIDv4 final
{
    static_assert(CHAR_BIT == 8, "UUIDv4 text and byte layout assume 8-bit bytes");

private:
    static constexpr std::string_view HEX_DIGITS = "0123456789abcdef";
    static constexpr std::array<size_t, 4> GROUP_BOUNDARY_BYTE_INDICES{4, 6, 8, 10};

    static constexpr size_t VERSION_BYTE_INDEX = 6;
    static constexpr size_t VARIANT_BYTE_INDEX = 8;

    static constexpr std::byte VERSION_MASK{0xF0};
    static constexpr std::byte VERSION_4{0x40};
    static constexpr std::byte VARIANT_MASK{0xC0};
    static constexpr std::byte VARIANT_RFC_9562{0x80};

public:
    static constexpr size_t BYTE_LENGTH = 16;
    static constexpr size_t STRING_LENGTH = BYTE_LENGTH * 2 + GROUP_BOUNDARY_BYTE_INDICES.size();

    using Generator = std::mt19937_64;

    enum class Error : uint32_t
    {
        INVALID_LENGTH,
        MISSING_HYPHEN,
        INVALID_HEX_DIGIT,
        NOT_VERSION_4
    };

    constexpr UUIDv4() noexcept
        : m_data{}
    {
    }

    [[nodiscard]] constexpr std::array<std::byte, BYTE_LENGTH> bytes() const noexcept
    {
        return m_data;
    }

    [[nodiscard]] constexpr bool isEmpty() const noexcept
    {
        return m_data == std::array<std::byte, BYTE_LENGTH>{};
    }

    [[nodiscard]] static constexpr std::expected<UUIDv4, Error> fromBytes(std::span<const std::byte, BYTE_LENGTH> bytes) noexcept
    {
        const UUIDv4 uuid{bytes};
        HELLFIRE_VERIFY_RETURN_UNEXPECTED(uuid.isEmpty() || uuid.hasVersion4Layout(), Error::NOT_VERSION_4);

        return uuid;
    }

    [[nodiscard]] static constexpr std::expected<UUIDv4, Error> fromString(std::string_view str) noexcept
    {
        HELLFIRE_VERIFY_RETURN_UNEXPECTED(str.size() == STRING_LENGTH, Error::INVALID_LENGTH);

        const bool hasHyphens = std::ranges::all_of(GROUP_BOUNDARY_BYTE_INDICES, [str](size_t boundary) { return str[textIndexOf(boundary) - 1] == '-'; });
        HELLFIRE_VERIFY_RETURN_UNEXPECTED(hasHyphens, Error::MISSING_HYPHEN);

        std::array<std::byte, BYTE_LENGTH> bytes{};
        for (size_t index = 0; index < BYTE_LENGTH; index++)
        {
            const char* const first = str.data() + textIndexOf(index);
            const char* const last = first + 2;

            uint8_t value{};
            const std::from_chars_result result = std::from_chars(first, last, value, 16);
            HELLFIRE_VERIFY_RETURN_UNEXPECTED(result.ec == std::errc{} && result.ptr == last, Error::INVALID_HEX_DIGIT);

            bytes[index] = std::byte{value};
        }

        return fromBytes(bytes);
    }

    [[nodiscard]] static UUIDv4 generate();
    [[nodiscard]] static UUIDv4 generate(Generator& generator) noexcept;
    [[nodiscard]] static Generator createGenerator();

    [[nodiscard]] constexpr std::array<char, STRING_LENGTH> toChars() const noexcept
    {
        std::array<char, STRING_LENGTH> text{};
        text.fill('-');

        for (size_t index = 0; index < BYTE_LENGTH; index++)
        {
            const size_t position = textIndexOf(index);
            text[position] = HEX_DIGITS[std::to_integer<size_t>(m_data[index] >> 4)];
            text[position + 1] = HEX_DIGITS[std::to_integer<size_t>(m_data[index] & std::byte{0x0F})];
        }

        return text;
    }

    constexpr auto operator<=>(const UUIDv4& other) const noexcept = default;

private:
    constexpr explicit UUIDv4(std::span<const std::byte, BYTE_LENGTH> data) noexcept
        : m_data{}
    {
        std::ranges::copy(data, m_data.begin());
    }

    [[nodiscard]] static constexpr UUIDv4 fromRandomBytes(std::array<std::byte, BYTE_LENGTH> bytes) noexcept
    {
        bytes[VERSION_BYTE_INDEX] = (bytes[VERSION_BYTE_INDEX] & ~VERSION_MASK) | VERSION_4;
        bytes[VARIANT_BYTE_INDEX] = (bytes[VARIANT_BYTE_INDEX] & ~VARIANT_MASK) | VARIANT_RFC_9562;

        return UUIDv4{bytes};
    }

    [[nodiscard]] constexpr bool hasVersion4Layout() const noexcept
    {
        return (m_data[VERSION_BYTE_INDEX] & VERSION_MASK) == VERSION_4 && (m_data[VARIANT_BYTE_INDEX] & VARIANT_MASK) == VARIANT_RFC_9562;
    }

    [[nodiscard]] static constexpr size_t textIndexOf(size_t byteIndex) noexcept
    {
        const auto hyphenCount = std::ranges::count_if(GROUP_BOUNDARY_BYTE_INDICES, [byteIndex](size_t boundary) { return boundary <= byteIndex; });
        return byteIndex * 2 + static_cast<size_t>(hyphenCount);
    }

private:
    std::array<std::byte, BYTE_LENGTH> m_data;
};
} // namespace Hellfire::Engine

template<>
struct std::hash<Hellfire::Engine::UUIDv4>
{
    size_t operator()(const Hellfire::Engine::UUIDv4& uuid) const noexcept
    {
        const auto [first, second] = std::bit_cast<std::array<uint64_t, 2>>(uuid);
        return static_cast<size_t>(first ^ second);
    }
};

template<>
struct fmt::formatter<Hellfire::Engine::UUIDv4> : fmt::formatter<fmt::string_view>
{
    template<typename FormatContext>
    auto format(const Hellfire::Engine::UUIDv4& id, FormatContext& context) const
    {
        const std::array<char, Hellfire::Engine::UUIDv4::STRING_LENGTH> text = id.toChars();
        return fmt::formatter<fmt::string_view>::format(fmt::string_view{text.data(), text.size()}, context);
    }
};
