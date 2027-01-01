#pragma once

#include "Graphics/CommandList.hpp"
#include "Graphics/SubmissionId.hpp"

#include "NoCopyNoMove.hpp"

#include <span>

namespace Hellfire::Engine::Graphics
{
class CommandQueue : public NoCopyNoMove
{
public:
    virtual ~CommandQueue();

    SubmissionId submit(std::span<const CommandList* const> lists) noexcept;
    SubmissionId submit(const CommandList& list) noexcept;

    [[nodiscard]] virtual bool isFinished(SubmissionId submission) const noexcept = 0;

private:
    virtual SubmissionId execute(std::span<const CommandList* const> lists) noexcept = 0;
};
} // namespace Hellfire::Engine::Graphics
