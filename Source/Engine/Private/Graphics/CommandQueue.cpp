#include "Graphics/CommandQueue.hpp"
#include "Assertion.hpp"

#include <algorithm>
#include <array>

namespace Hellfire::Engine::Graphics
{
CommandQueue::~CommandQueue() = default;

SubmissionId CommandQueue::submit(std::span<const CommandList* const> lists) noexcept
{
    HELLFIRE_VERIFY_RETURN_VALUE(!std::ranges::contains(lists, nullptr), INVALID_SUBMISSION_ID, "Cannot submit a null command list");
    HELLFIRE_VERIFY_RETURN_VALUE(std::ranges::all_of(lists, &CommandList::isComplete), INVALID_SUBMISSION_ID, "Cannot submit a command list with an open rendering or debug group");

    return execute(lists);
}

SubmissionId CommandQueue::submit(const CommandList& list) noexcept
{
    return submit(std::array<const CommandList*, 1>{&list});
}
} // namespace Hellfire::Engine::Graphics
