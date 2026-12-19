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

    return fromRandomBytes(std::bit_cast<std::array<std::byte, BYTE_LENGTH>>(words));
}

UUIDv4 UUIDv4::generate(Generator& generator) noexcept
{
    const std::array<uint64_t, BYTE_LENGTH / sizeof(uint64_t)> words{generator(), generator()};

    return fromRandomBytes(std::bit_cast<std::array<std::byte, BYTE_LENGTH>>(words));
}

UUIDv4::Generator UUIDv4::createGenerator()
{
    // 256 bits of seed: a single 32-bit seed would let separate scenes, threads and editor sessions repeat each other's UUIDs
    std::random_device device{};
    std::seed_seq seed{device(), device(), device(), device(), device(), device(), device(), device()};

    return Generator{seed};
}
} // namespace Hellfire::Engine
