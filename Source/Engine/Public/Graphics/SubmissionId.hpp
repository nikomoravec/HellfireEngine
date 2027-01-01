#pragma once

#include <cstdint>

namespace Hellfire::Engine::Graphics
{
enum class SubmissionId : uint64_t
{
};

inline constexpr SubmissionId INVALID_SUBMISSION_ID = static_cast<SubmissionId>(0);
} // namespace Hellfire::Engine::Graphics
