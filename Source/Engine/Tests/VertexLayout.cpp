#include "Graphics/VertexLayout.hpp"
#include "Graphics/VertexAttribute.hpp"
#include "Graphics/VertexFormat.hpp"
#include "Graphics/VertexType.hpp"
#include "StaticOnly.hpp"

#include "catch2/catch_test_macros.hpp"
#include "fmt/format.h"
#include "glm/ext/vector_float2.hpp"
#include "glm/ext/vector_float3.hpp"

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <limits>
#include <span>

namespace Hellfire::Engine::Graphics::VertexLayoutTests
{
using Semantic = VertexAttribute::Semantic;

constexpr int TERMINATE_EXIT_CODE = 46;
constexpr auto REPEATED_SEMANTIC_PROCESS_TAG = "[.vertexLayoutRepeatedSemanticProcess]";
constexpr auto EXCEEDED_STRIDE_PROCESS_TAG = "[.vertexLayoutExceededStrideProcess]";
constexpr auto OVERFLOWING_OFFSET_PROCESS_TAG = "[.vertexLayoutOverflowingOffsetProcess]";

constexpr VertexAttribute POSITION{Semantic::POSITION, VertexFormat::FLOAT3, 0};
constexpr VertexAttribute TEXTURE_COORDINATES{Semantic::TEXCOORD_0, VertexFormat::FLOAT2, 12};

class ArrayVertex final
{
public:
    [[nodiscard]] static constexpr std::array<VertexAttribute, 2> layout() noexcept
    {
        return {
            VertexAttribute{Semantic::POSITION, VertexFormat::FLOAT3, offsetof(ArrayVertex, m_position)},
            VertexAttribute{Semantic::TEXCOORD_0, VertexFormat::FLOAT2, offsetof(ArrayVertex, m_textureCoordinates)}};
    }

private:
    [[maybe_unused]] glm::vec3 m_position;
    [[maybe_unused]] glm::vec2 m_textureCoordinates;
};

class SpanVertex final
{
public:
    [[nodiscard]] static constexpr std::span<const VertexAttribute> layout() noexcept
    {
        static constexpr std::array ATTRIBUTES{POSITION, TEXTURE_COORDINATES};
        return ATTRIBUTES;
    }

private:
    [[maybe_unused]] glm::vec3 m_position;
    [[maybe_unused]] glm::vec2 m_textureCoordinates;
};

class VertexWithoutLayout final
{
};

class VertexWithWrongLayout final
{
public:
    [[nodiscard]] static constexpr uint32_t layout() noexcept
    {
        return 0;
    }
};

class NonStandardLayoutVertex final
{
public:
    [[nodiscard]] static constexpr std::array<VertexAttribute, 1> layout() noexcept
    {
        return {POSITION};
    }

    glm::vec3 m_position;

private:
    [[maybe_unused]] glm::vec2 m_textureCoordinates;
};

class NonTriviallyCopyableVertex final
{
public:
    ~NonTriviallyCopyableVertex()
    {
    }

    [[nodiscard]] static constexpr std::array<VertexAttribute, 1> layout() noexcept
    {
        return {POSITION};
    }

private:
    [[maybe_unused]] glm::vec3 m_position;
};

class TerminatingVertexLayout final : public StaticOnly
{
public:
    static void repeatSemantic()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(VertexLayout{24, {POSITION, VertexAttribute{Semantic::POSITION, VertexFormat::FLOAT3, 12}}});
    }

    static void exceedStride()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(VertexLayout{19, {POSITION, TEXTURE_COORDINATES}});
    }

    static void overflowOffset()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        static_cast<void>(VertexLayout{20, {VertexAttribute{Semantic::POSITION, VertexFormat::FLOAT3, std::numeric_limits<uint32_t>::max() - 4}}});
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

TEST_CASE("A vertex type is trivially copyable, has a standard layout and describes its attributes", "[VertexLayout]")
{
    STATIC_CHECK(VertexType<ArrayVertex>);
    STATIC_CHECK(VertexType<SpanVertex>);
    STATIC_CHECK_FALSE(VertexType<VertexWithoutLayout>);
    STATIC_CHECK_FALSE(VertexType<VertexWithWrongLayout>);
    STATIC_CHECK_FALSE(VertexType<NonStandardLayoutVertex>);
    STATIC_CHECK_FALSE(VertexType<NonTriviallyCopyableVertex>);
}

TEST_CASE("of takes the stride and the attributes from a vertex that returns an array", "[VertexLayout]")
{
    const VertexLayout layout = VertexLayout::of<ArrayVertex>();

    CHECK(layout.stride() == sizeof(ArrayVertex));
    CHECK(std::ranges::equal(layout.attributes(), std::array{POSITION, TEXTURE_COORDINATES}));
}

TEST_CASE("of takes the stride and the attributes from a vertex that returns a span", "[VertexLayout]")
{
    const VertexLayout layout = VertexLayout::of<SpanVertex>();

    CHECK(layout.stride() == sizeof(SpanVertex));
    CHECK(std::ranges::equal(layout.attributes(), std::array{POSITION, TEXTURE_COORDINATES}));
}

TEST_CASE("The order of the attributes does not matter", "[VertexLayout]")
{
    const VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};
    const VertexLayout reversedLayout{20, {TEXTURE_COORDINATES, POSITION}};

    CHECK(layout == reversedLayout);
    CHECK(std::ranges::equal(reversedLayout.attributes(), std::array{POSITION, TEXTURE_COORDINATES}));
}

TEST_CASE("Layouts with another stride or other attributes are not equal", "[VertexLayout]")
{
    const VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};

    CHECK(layout != VertexLayout{24, {POSITION, TEXTURE_COORDINATES}});
    CHECK(layout != VertexLayout{20, {POSITION}});
    CHECK(layout != VertexLayout{20, {POSITION, VertexAttribute{Semantic::TEXCOORD_1, VertexFormat::FLOAT2, 12}}});
    CHECK(layout != VertexLayout{20, {POSITION, VertexAttribute{Semantic::TEXCOORD_0, VertexFormat::USHORT4, 12}}});
}

TEST_CASE("contains finds only the semantics of the layout", "[VertexLayout]")
{
    const VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};

    CHECK(layout.contains(Semantic::POSITION));
    CHECK(layout.contains(Semantic::TEXCOORD_0));
    CHECK_FALSE(layout.contains(Semantic::NORMAL));
    CHECK_FALSE(layout.contains(Semantic::TEXCOORD_1));
}

TEST_CASE("A layout without attributes is allowed", "[VertexLayout]")
{
    const VertexLayout layout{0, {}};

    CHECK(layout.stride() == 0u);
    CHECK(layout.attributes().empty());
    CHECK_FALSE(layout.contains(Semantic::POSITION));
}

TEST_CASE("Two attributes with the same semantic terminate", "[VertexLayout]")
{
    CHECK(TerminatingVertexLayout::run(REPEATED_SEMANTIC_PROCESS_TAG, &TerminatingVertexLayout::repeatSemantic) == TERMINATE_EXIT_CODE);
}

TEST_CASE("An attribute that ends beyond the stride terminates", "[VertexLayout]")
{
    CHECK(TerminatingVertexLayout::run(EXCEEDED_STRIDE_PROCESS_TAG, &TerminatingVertexLayout::exceedStride) == TERMINATE_EXIT_CODE);
}

TEST_CASE("An attribute whose end overflows terminates", "[VertexLayout]")
{
    CHECK(TerminatingVertexLayout::run(OVERFLOWING_OFFSET_PROCESS_TAG, &TerminatingVertexLayout::overflowOffset) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Vertex layout with a repeated semantic child process", REPEATED_SEMANTIC_PROCESS_TAG)
{
    TerminatingVertexLayout::repeatSemantic();
}

TEST_CASE("Vertex layout with an exceeded stride child process", EXCEEDED_STRIDE_PROCESS_TAG)
{
    TerminatingVertexLayout::exceedStride();
}

TEST_CASE("Vertex layout with an overflowing offset child process", OVERFLOWING_OFFSET_PROCESS_TAG)
{
    TerminatingVertexLayout::overflowOffset();
}
} // namespace Hellfire::Engine::Graphics::VertexLayoutTests
