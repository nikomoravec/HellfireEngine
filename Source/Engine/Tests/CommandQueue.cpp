#include "Graphics/CommandQueue.hpp"
#include "Graphics/CommandList.hpp"
#include "Graphics/SubmissionId.hpp"
#include "ResourceHandle.hpp"

#include "catch2/catch_test_macros.hpp"
#include "glm/ext/vector_float4.hpp"

#include <array>
#include <optional>
#include <span>
#include <vector>

namespace Hellfire::Engine::Graphics::CommandQueueTests
{
using Submission = std::vector<const CommandList*>;

constexpr ColorAttachment COLOR{TextureHandle{1, 1}, LoadAction::CLEAR, StoreAction::STORE, glm::vec4(0.0f)};

class RecordingQueue final : public CommandQueue
{
public:
    [[nodiscard]] bool isFinished(SubmissionId) const noexcept override
    {
        return true;
    }

    [[nodiscard]] const std::vector<Submission>& submissions() const noexcept
    {
        return m_submissions;
    }

private:
    SubmissionId execute(std::span<const CommandList* const> lists) noexcept override
    {
        m_submissions.emplace_back(lists.begin(), lists.end());
        return static_cast<SubmissionId>(m_submissions.size());
    }

private:
    std::vector<Submission> m_submissions;
};

TEST_CASE("submit gives the backend all lists in their order", "[CommandQueue]")
{
    const CommandList first;
    const CommandList second;
    const CommandList third;

    RecordingQueue queue;
    queue.submit(std::array{&second, &first, &third});

    REQUIRE(queue.submissions().size() == 1);
    CHECK(queue.submissions().front() == Submission{&second, &first, &third});
}

TEST_CASE("submit accepts a single list", "[CommandQueue]")
{
    const CommandList list;

    RecordingQueue queue;
    queue.submit(list);

    REQUIRE(queue.submissions().size() == 1);
    CHECK(queue.submissions().front() == Submission{&list});
}

TEST_CASE("submit returns the id that the backend gave to the submission", "[CommandQueue]")
{
    const CommandList list;
    RecordingQueue queue;

    CHECK(queue.submit(list) == static_cast<SubmissionId>(1));
    CHECK(queue.submit(std::array{&list}) == static_cast<SubmissionId>(2));
}

TEST_CASE("A null list rejects the whole submission", "[CommandQueue]")
{
    const CommandList list;
    RecordingQueue queue;

    CHECK(queue.submit(std::array<const CommandList*, 2>{&list, nullptr}) == INVALID_SUBMISSION_ID);
    CHECK(queue.submissions().empty());
}

TEST_CASE("A list with an open rendering rejects the whole submission", "[CommandQueue]")
{
    const CommandList complete;
    CommandList open;
    open.beginRendering(std::array{COLOR}, std::nullopt);

    RecordingQueue queue;
    CHECK(queue.submit(open) == INVALID_SUBMISSION_ID);
    CHECK(queue.submit(std::array<const CommandList*, 2>{&complete, &open}) == INVALID_SUBMISSION_ID);
    CHECK(queue.submissions().empty());

    open.endRendering();
    CHECK(queue.submit(open) != INVALID_SUBMISSION_ID);
    CHECK(queue.submissions().size() == 1);
}

TEST_CASE("A list with an open debug group rejects the whole submission", "[CommandQueue]")
{
    CommandList open;
    open.pushDebugGroup("Frame");

    RecordingQueue queue;
    CHECK(queue.submit(open) == INVALID_SUBMISSION_ID);
    CHECK(queue.submissions().empty());

    open.popDebugGroup();
    CHECK(queue.submit(open) != INVALID_SUBMISSION_ID);
    CHECK(queue.submissions().size() == 1);
}
} // namespace Hellfire::Engine::Graphics::CommandQueueTests
