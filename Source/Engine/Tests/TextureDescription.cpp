#include "Graphics/TextureDescription.hpp"
#include "Graphics/TextureFilter.hpp"
#include "Graphics/TextureFormat.hpp"
#include "Graphics/TextureWrap.hpp"
#include "StaticOnly.hpp"

#include "catch2/catch_test_macros.hpp"
#include "fmt/format.h"
#include "glm/ext/vector_int2.hpp"

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <cstdlib>
#include <exception>

namespace Hellfire::Engine::Graphics::TextureDescriptionTests
{
constexpr int TERMINATE_EXIT_CODE = 47;
constexpr auto ZERO_SIZE_PROCESS_TAG = "[.textureDescriptionZeroSizeProcess]";
constexpr auto NEGATIVE_SIZE_PROCESS_TAG = "[.textureDescriptionNegativeSizeProcess]";
constexpr auto ZERO_LEVELS_PROCESS_TAG = "[.textureDescriptionZeroLevelsProcess]";
constexpr auto EXCEEDED_LEVELS_PROCESS_TAG = "[.textureDescriptionExceededLevelsProcess]";
constexpr auto FILTERED_INTEGER_PROCESS_TAG = "[.textureDescriptionFilteredIntegerProcess]";

class TerminatingTextureDescription final : public StaticOnly
{
public:
    static void zeroSize()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(TextureDescription{TextureFormat::RGBA8, glm::ivec2{4, 0}, 1, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    }

    static void negativeSize()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(TextureDescription{TextureFormat::RGBA8, glm::ivec2{-4, 4}, 1, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    }

    static void zeroLevels()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(TextureDescription{TextureFormat::RGBA8, glm::ivec2{4, 4}, 0, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    }

    static void exceedLevels()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(TextureDescription{TextureFormat::RGBA8, glm::ivec2{4, 4}, 4, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    }

    static void filterInteger()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(TextureDescription{TextureFormat::R32UI, glm::ivec2{4, 4}, 1, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    }

    static int run([[maybe_unused]] const char* tag, [[maybe_unused]] void (*scenario)())
    {
#ifdef _WIN32
        const auto quotedProgramPath = fmt::format("\"{}\"", _pgmptr);
        return static_cast<int>(_spawnl(_P_WAIT, _pgmptr, quotedProgramPath.c_str(), tag, nullptr));
#else
        const pid_t processId = fork();
        if (processId == 0)
        {
            scenario();
            _exit(EXIT_SUCCESS);
        }

        int status = 0;
        waitpid(processId, &status, 0);
        return WEXITSTATUS(status);
#endif
    }
};

TEST_CASE("A texture description keeps the values it was created with", "[TextureDescription]")
{
    const TextureDescription description{TextureFormat::RGBA8_SRGB, glm::ivec2{1024, 512}, 5, TextureFilter::TRILINEAR, TextureWrap::CLAMP_TO_EDGE, true};

    CHECK(description.format() == TextureFormat::RGBA8_SRGB);
    CHECK(description.size() == glm::ivec2{1024, 512});
    CHECK(description.levelCount() == 5u);
    CHECK(description.filter() == TextureFilter::TRILINEAR);
    CHECK(description.wrap() == TextureWrap::CLAMP_TO_EDGE);
    CHECK(description.isRenderTarget());
}

TEST_CASE("The maximum level count halves the larger side down to one texel", "[TextureDescription]")
{
    CHECK(TextureDescription::maximumLevelCount(glm::ivec2{1, 1}) == 1u);
    CHECK(TextureDescription::maximumLevelCount(glm::ivec2{2, 2}) == 2u);
    CHECK(TextureDescription::maximumLevelCount(glm::ivec2{1023, 5}) == 10u);
    CHECK(TextureDescription::maximumLevelCount(glm::ivec2{1024, 512}) == 11u);
    CHECK(TextureDescription::maximumLevelCount(glm::ivec2{1, 4096}) == 13u);
}

TEST_CASE("A texture can have the maximum number of levels", "[TextureDescription]")
{
    constexpr glm::ivec2 SIZE{1024, 512};
    const TextureDescription description{TextureFormat::RGBA8, SIZE, TextureDescription::maximumLevelCount(SIZE), TextureFilter::TRILINEAR, TextureWrap::REPEAT, false};

    CHECK(description.levelCount() == 11u);
}

TEST_CASE("An integer texture can use the nearest filter", "[TextureDescription]")
{
    const TextureDescription description{TextureFormat::R32UI, glm::ivec2{1920, 1080}, 1, TextureFilter::NEAREST, TextureWrap::CLAMP_TO_EDGE, true};

    CHECK(description.format() == TextureFormat::R32UI);
    CHECK(description.filter() == TextureFilter::NEAREST);
}

TEST_CASE("Texture descriptions are equal only when every value is the same", "[TextureDescription]")
{
    const TextureDescription description{TextureFormat::RGBA8, glm::ivec2{64, 32}, 3, TextureFilter::LINEAR, TextureWrap::REPEAT, false};

    CHECK(description == TextureDescription{TextureFormat::RGBA8, glm::ivec2{64, 32}, 3, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8_SRGB, glm::ivec2{64, 32}, 3, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8, glm::ivec2{32, 64}, 3, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8, glm::ivec2{64, 32}, 2, TextureFilter::LINEAR, TextureWrap::REPEAT, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8, glm::ivec2{64, 32}, 3, TextureFilter::NEAREST, TextureWrap::REPEAT, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8, glm::ivec2{64, 32}, 3, TextureFilter::LINEAR, TextureWrap::CLAMP_TO_EDGE, false});
    CHECK(description != TextureDescription{TextureFormat::RGBA8, glm::ivec2{64, 32}, 3, TextureFilter::LINEAR, TextureWrap::REPEAT, true});
}

TEST_CASE("A texture with a zero side terminates", "[TextureDescription]")
{
    CHECK(TerminatingTextureDescription::run(ZERO_SIZE_PROCESS_TAG, &TerminatingTextureDescription::zeroSize) == TERMINATE_EXIT_CODE);
}

TEST_CASE("A texture with a negative side terminates", "[TextureDescription]")
{
    CHECK(TerminatingTextureDescription::run(NEGATIVE_SIZE_PROCESS_TAG, &TerminatingTextureDescription::negativeSize) == TERMINATE_EXIT_CODE);
}

TEST_CASE("A texture without levels terminates", "[TextureDescription]")
{
    CHECK(TerminatingTextureDescription::run(ZERO_LEVELS_PROCESS_TAG, &TerminatingTextureDescription::zeroLevels) == TERMINATE_EXIT_CODE);
}

TEST_CASE("A texture with more levels than its size allows terminates", "[TextureDescription]")
{
    CHECK(TerminatingTextureDescription::run(EXCEEDED_LEVELS_PROCESS_TAG, &TerminatingTextureDescription::exceedLevels) == TERMINATE_EXIT_CODE);
}

TEST_CASE("An integer texture with a linear filter terminates", "[TextureDescription]")
{
    CHECK(TerminatingTextureDescription::run(FILTERED_INTEGER_PROCESS_TAG, &TerminatingTextureDescription::filterInteger) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Texture description with a zero side child process", ZERO_SIZE_PROCESS_TAG)
{
    TerminatingTextureDescription::zeroSize();
}

TEST_CASE("Texture description with a negative side child process", NEGATIVE_SIZE_PROCESS_TAG)
{
    TerminatingTextureDescription::negativeSize();
}

TEST_CASE("Texture description without levels child process", ZERO_LEVELS_PROCESS_TAG)
{
    TerminatingTextureDescription::zeroLevels();
}

TEST_CASE("Texture description with too many levels child process", EXCEEDED_LEVELS_PROCESS_TAG)
{
    TerminatingTextureDescription::exceedLevels();
}

TEST_CASE("Texture description with a filtered integer format child process", FILTERED_INTEGER_PROCESS_TAG)
{
    TerminatingTextureDescription::filterInteger();
}
} // namespace Hellfire::Engine::Graphics::TextureDescriptionTests
