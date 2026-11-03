#include "UUIDv4.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <random>

namespace Hellfire::Engine
{
UUIDv4 UUIDv4::generate()
{
    std::random_device device{};
    std::uniform_int_distribution<uint32_t> distribution{};

    std::array<uint32_t, BYTE_LENGTH / sizeof(uint32_t)> words{};
    std::ranges::generate(words, [&device, &distribution] { return distribution(device); });

    std::array<std::byte, BYTE_LENGTH> bytes = std::bit_cast<std::array<std::byte, BYTE_LENGTH>>(words);
    bytes[VERSION_BYTE_INDEX] = (bytes[VERSION_BYTE_INDEX] & ~VERSION_MASK) | VERSION_4;
    bytes[VARIANT_BYTE_INDEX] = (bytes[VARIANT_BYTE_INDEX] & ~VARIANT_MASK) | VARIANT_RFC_9562;

    return UUIDv4{bytes};
}
} // namespace Hellfire::Engine
