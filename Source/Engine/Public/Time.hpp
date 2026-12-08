#pragma once

#include "Assertion.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <limits>

namespace Hellfire::Engine
{
class Time final
{
public:
    static constexpr std::chrono::nanoseconds MAX_DELTA_TIME = std::chrono::milliseconds{250};

    constexpr Time() noexcept
        : m_deltaTime(0.0)
        , m_unscaledDeltaTime(0.0)
        , m_elapsed(0.0)
        , m_unscaledElapsed(0.0)
        , m_frame(0)
        , m_scale(1.0)
        , m_paused(false)
    {
    }

    [[nodiscard]] constexpr double deltaTime() const noexcept
    {
        return m_deltaTime;
    }

    [[nodiscard]] constexpr double unscaledDeltaTime() const noexcept
    {
        return m_unscaledDeltaTime;
    }

    [[nodiscard]] constexpr double elapsed() const noexcept
    {
        return m_elapsed;
    }

    [[nodiscard]] constexpr double unscaledElapsed() const noexcept
    {
        return m_unscaledElapsed;
    }

    [[nodiscard]] constexpr uint64_t frame() const noexcept
    {
        return m_frame;
    }

    constexpr void pause() noexcept
    {
        m_paused = true;
    }

    constexpr void unpause() noexcept
    {
        m_paused = false;
    }

    [[nodiscard]] constexpr bool isPaused() const noexcept
    {
        return m_paused;
    }

    [[nodiscard]] constexpr double scale() const noexcept
    {
        return m_scale;
    }

    constexpr void setScale(double scale) noexcept
    {
        HELLFIRE_VERIFY_RETURN_VOID(scale >= 0.0 && scale <= std::numeric_limits<double>::max(), "Time scale must be finite and non-negative, got {}", scale);
        m_scale = scale;
    }

    constexpr void advance(std::chrono::nanoseconds unscaledDeltaTime) noexcept
    {
        HELLFIRE_VERIFY_LOG(unscaledDeltaTime >= std::chrono::nanoseconds::zero(), "Negative frame delta {} ns", unscaledDeltaTime.count());

        const auto clampedDeltaTime = std::clamp(unscaledDeltaTime, std::chrono::nanoseconds::zero(), MAX_DELTA_TIME);
        m_unscaledDeltaTime = std::chrono::duration<double>{clampedDeltaTime}.count();
        m_deltaTime = 0.0;
        if (!m_paused)
        {
            m_deltaTime = m_unscaledDeltaTime * m_scale;
        }

        m_elapsed += m_deltaTime;
        m_unscaledElapsed += m_unscaledDeltaTime;
        m_frame++;
    }

private:
    double m_deltaTime;
    double m_unscaledDeltaTime;
    double m_elapsed;
    double m_unscaledElapsed;
    uint64_t m_frame;
    double m_scale;
    bool m_paused;
};
} // namespace Hellfire::Engine
