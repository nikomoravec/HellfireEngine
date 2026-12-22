#include "Logger.hpp"
#include "Time.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"

#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>

namespace Hellfire::Engine::TimeTests
{
using namespace std::chrono_literals;

constexpr double MAX_DELTA_SECONDS = std::chrono::duration<double>{Time::MAX_DELTA_TIME}.count();

class CountingOutput final : public LogOutput
{
public:
    explicit CountingOutput(std::size_t& messageCount) noexcept
        : m_messageCount(messageCount)
    {
    }

    void write(const LogMessage&) noexcept override
    {
        ++m_messageCount;
    }

private:
    std::size_t& m_messageCount;
};

class DefaultLoggerFixture
{
public:
    DefaultLoggerFixture()
        : m_messageCount(0)
        , m_logger()
    {
        m_logger.addOutput(std::make_unique<CountingOutput>(m_messageCount));
        m_logger.makeDefault();
    }

protected:
    std::size_t m_messageCount;
    Logger m_logger;
};

TEST_CASE("A default Time is at frame zero with no elapsed time, unit scale and not paused", "[Time]")
{
    constexpr Time time{};

    STATIC_CHECK(time.deltaTime() == 0.0);
    STATIC_CHECK(time.unscaledDeltaTime() == 0.0);
    STATIC_CHECK(time.elapsed() == 0.0);
    STATIC_CHECK(time.unscaledElapsed() == 0.0);
    STATIC_CHECK(time.frame() == 0u);
    STATIC_CHECK(time.scale() == 1.0);
    STATIC_CHECK_FALSE(time.isPaused());
}

TEST_CASE("advance takes a steady_clock frame duration but not floating point seconds", "[Time]")
{
    STATIC_CHECK(std::invocable<decltype(&Time::advance), Time&, std::chrono::steady_clock::duration>);
    STATIC_CHECK_FALSE(std::invocable<decltype(&Time::advance), Time&, double>);
    STATIC_CHECK_FALSE(std::invocable<decltype(&Time::advance), Time&, std::chrono::duration<double>>);
}

TEST_CASE("advance accumulates time and counts frames in constant evaluation", "[Time]")
{
    constexpr Time time = []
    {
        Time result{};
        result.advance(125ms);
        result.advance(125ms);
        return result;
    }();

    STATIC_CHECK(time.deltaTime() == 0.125);
    STATIC_CHECK(time.unscaledDeltaTime() == 0.125);
    STATIC_CHECK(time.elapsed() == 0.25);
    STATIC_CHECK(time.unscaledElapsed() == 0.25);
    STATIC_CHECK(time.frame() == 2u);
}

TEST_CASE("A paused Time stops scaled time while unscaled time and the frame count keep running", "[Time]")
{
    constexpr Time time = []
    {
        Time result{};
        result.advance(125ms);
        result.pause();
        result.advance(125ms);
        return result;
    }();

    STATIC_CHECK(time.isPaused());
    STATIC_CHECK(time.deltaTime() == 0.0);
    STATIC_CHECK(time.elapsed() == 0.125);
    STATIC_CHECK(time.unscaledDeltaTime() == 0.125);
    STATIC_CHECK(time.unscaledElapsed() == 0.25);
    STATIC_CHECK(time.frame() == 2u);
}

TEST_CASE("unpause resumes scaled time", "[Time]")
{
    constexpr Time time = []
    {
        Time result{};
        result.pause();
        result.advance(125ms);
        result.unpause();
        result.advance(125ms);
        return result;
    }();

    STATIC_CHECK_FALSE(time.isPaused());
    STATIC_CHECK(time.deltaTime() == 0.125);
    STATIC_CHECK(time.elapsed() == 0.125);
    STATIC_CHECK(time.unscaledElapsed() == 0.25);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "setScale multiplies deltaTime and leaves unscaled time untouched", "[Time]")
{
    const auto [scale, expectedDeltaTime] = GENERATE(table<double, double>({
        {2.0, 0.25},
        {0.5, 0.0625},
        {0.0, 0.0},
    }));
    Time time{};

    time.setScale(scale);
    time.advance(125ms);

    CHECK(m_messageCount == 0u);
    CHECK(time.scale() == scale);
    CHECK(time.deltaTime() == expectedDeltaTime);
    CHECK(time.elapsed() == expectedDeltaTime);
    CHECK(time.unscaledDeltaTime() == 0.125);
    CHECK(time.unscaledElapsed() == 0.125);
}

TEST_CASE("Pausing keeps the scale for when the Time is unpaused", "[Time]")
{
    constexpr Time time = []
    {
        Time result{};
        result.setScale(2.0);
        result.pause();
        result.advance(125ms);
        result.unpause();
        result.advance(125ms);
        return result;
    }();

    STATIC_CHECK(time.scale() == 2.0);
    STATIC_CHECK(time.deltaTime() == 0.25);
    STATIC_CHECK(time.elapsed() == 0.25);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "setScale reports and ignores a negative or non-finite scale", "[Time]")
{
    const double scale = GENERATE(-1.0, -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN());
    Time time{};
    time.setScale(2.0);

    time.setScale(scale);
    time.advance(125ms);

    CHECK(m_messageCount == 1u);
    CHECK(time.scale() == 2.0);
    CHECK(time.deltaTime() == 0.25);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "advance caps the delta at MAX_DELTA_TIME", "[Time]")
{
    const std::chrono::nanoseconds delta = GENERATE(as<std::chrono::nanoseconds>{}, Time::MAX_DELTA_TIME, Time::MAX_DELTA_TIME + 1ns, 1h, std::chrono::nanoseconds::max());
    Time time{};

    time.advance(delta);

    CHECK(m_messageCount == 0u);
    CHECK(time.unscaledDeltaTime() == MAX_DELTA_SECONDS);
    CHECK(time.deltaTime() == MAX_DELTA_SECONDS);
    CHECK(time.elapsed() == MAX_DELTA_SECONDS);
    CHECK(time.unscaledElapsed() == MAX_DELTA_SECONDS);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "advance reports a negative delta and counts it as a zero-length frame", "[Time]")
{
    const std::chrono::nanoseconds delta = GENERATE(as<std::chrono::nanoseconds>{}, -1ns, -1s, std::chrono::nanoseconds::min());
    Time time{};
    time.advance(125ms);

    time.advance(delta);

    CHECK(m_messageCount == 1u);
    CHECK(time.deltaTime() == 0.0);
    CHECK(time.unscaledDeltaTime() == 0.0);
    CHECK(time.elapsed() == 0.125);
    CHECK(time.unscaledElapsed() == 0.125);
    CHECK(time.frame() == 2u);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "advance accepts a zero delta without reporting", "[Time]")
{
    Time time{};

    time.advance(0ns);

    CHECK(m_messageCount == 0u);
    CHECK(time.deltaTime() == 0.0);
    CHECK(time.unscaledDeltaTime() == 0.0);
    CHECK(time.frame() == 1u);
}

TEST_CASE("The fixed step is exactly a sixty-fourth of a second and a frame takes at most eight", "[Time]")
{
    STATIC_CHECK(Time::FIXED_DELTA_TIME == std::chrono::nanoseconds{15'625'000});
    STATIC_CHECK(Time::MAX_FIXED_STEPS_PER_FRAME == 8u);
}

TEST_CASE("A default Time has no fixed steps to take and no interpolation", "[Time]")
{
    Time time{};

    CHECK(time.fixedInterpolation() == 0.0);
    CHECK(time.takeFixedSteps() == 0u);
}

TEST_CASE("A frame takes the whole fixed steps that fit into its scaled delta", "[Time]")
{
    const auto [delta, scale, expectedSteps] = GENERATE(table<std::chrono::nanoseconds, double, uint32_t>({
        {0ns, 1.0, 0u},
        {15'624'999ns, 1.0, 0u},
        {15'625'000ns, 1.0, 1u},
        {16'666'667ns, 1.0, 1u},
        {31'250'000ns, 1.0, 2u},
        {33'333'333ns, 1.0, 2u},
        {100ms, 0.5, 3u},
        {50ms, 2.0, 6u},
        {100ms, 0.0, 0u},
    }));
    Time time{};
    time.setScale(scale);

    time.advance(delta);

    CHECK(time.takeFixedSteps() == expectedSteps);
}

TEST_CASE("The part of a step left over carries into the next frame", "[Time]")
{
    Time time{};

    time.advance(7'812'500ns);
    const uint32_t firstSteps = time.takeFixedSteps();
    time.advance(7'812'500ns);
    const uint32_t secondSteps = time.takeFixedSteps();

    CHECK(firstSteps == 0u);
    CHECK(secondSteps == 1u);
    CHECK(time.fixedInterpolation() == 0.0);
}

TEST_CASE("At sixty frames per second sixty-four seconds take exactly 4096 fixed steps", "[Time]")
{
    Time time{};
    uint32_t totalSteps = 0;
    uint32_t doubleStepFrames = 0;
    bool interpolationStayedInRange = true;

    for (uint32_t frame = 0; frame < 64 * 60; frame++)
    {
        time.advance(16'666'667ns);
        const uint32_t steps = time.takeFixedSteps();
        totalSteps += steps;
        if (steps == 2)
        {
            doubleStepFrames++;
        }
        if (time.fixedInterpolation() < 0.0 || time.fixedInterpolation() >= 1.0)
        {
            interpolationStayedInRange = false;
        }
    }

    CHECK(totalSteps == 4096u);
    CHECK(doubleStepFrames == 256u);
    CHECK(interpolationStayedInRange);
}

TEST_CASE("A paused Time accumulates nothing and resumes where it stopped", "[Time]")
{
    Time time{};
    time.advance(7'812'500ns);
    static_cast<void>(time.takeFixedSteps());

    time.pause();
    time.advance(100ms);
    const uint32_t pausedSteps = time.takeFixedSteps();
    time.unpause();
    time.advance(7'812'500ns);
    const uint32_t resumedSteps = time.takeFixedSteps();

    CHECK(pausedSteps == 0u);
    CHECK(resumedSteps == 1u);
}

TEST_CASE("A frame that needs more than eight steps takes eight, discards the backlog and keeps the earlier partial step", "[Time]")
{
    Time time{};
    time.advance(7'812'500ns);
    static_cast<void>(time.takeFixedSteps());

    time.advance(Time::MAX_DELTA_TIME);
    const uint32_t steps = time.takeFixedSteps();
    const double interpolation = time.fixedInterpolation();
    time.advance(0ns);

    CHECK(steps == Time::MAX_FIXED_STEPS_PER_FRAME);
    CHECK(interpolation == 0.5);
    CHECK(time.takeFixedSteps() == 0u);
}

TEST_CASE("A huge time scale takes eight steps without overflowing", "[Time]")
{
    const double scale = GENERATE(1e10, 1e300, std::numeric_limits<double>::max());
    Time time{};
    time.setScale(scale);

    time.advance(Time::MAX_DELTA_TIME);

    CHECK(time.takeFixedSteps() == Time::MAX_FIXED_STEPS_PER_FRAME);
    CHECK(time.fixedInterpolation() >= 0.0);
    CHECK(time.fixedInterpolation() < 1.0);
}

TEST_CASE("fixedInterpolation is the fraction of a step left after taking the steps", "[Time]")
{
    Time time{};

    time.advance(23'437'500ns);

    CHECK(time.takeFixedSteps() == 1u);
    CHECK(time.fixedInterpolation() == 0.5);
}

TEST_CASE("advanceFixedStep moves scaled time by exactly one step regardless of scale and pause", "[Time]")
{
    const bool paused = GENERATE(false, true);
    Time time{};
    time.setScale(3.0);
    if (paused)
    {
        time.pause();
    }

    time.advanceFixedStep();
    time.advanceFixedStep();

    CHECK(time.deltaTime() == 1.0 / 64.0);
    CHECK(time.elapsed() == 2.0 / 64.0);
    CHECK(time.frame() == 2u);
}

TEST_CASE("advanceFixedStep counts the real time one step takes at the current scale as unscaled time", "[Time]")
{
    const auto [scale, expectedUnscaledDeltaTime] = GENERATE(table<double, double>({
        {1.0, 1.0 / 64.0},
        {0.5, 1.0 / 32.0},
        {4.0, 1.0 / 256.0},
        {3.0, 1.0 / 192.0},
    }));
    Time time{};
    time.setScale(scale);

    time.advanceFixedStep();
    time.advanceFixedStep();

    CHECK(time.unscaledDeltaTime() == expectedUnscaledDeltaTime);
    CHECK(time.unscaledElapsed() == 2.0 * expectedUnscaledDeltaTime);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "advanceFixedStep reports a zero scale and takes no step", "[Time]")
{
    Time time{};
    time.setScale(0.0);

    time.advanceFixedStep();

    CHECK(m_messageCount == 1u);
    CHECK(time.frame() == 0u);
    CHECK(time.elapsed() == 0.0);
    CHECK(time.unscaledElapsed() == 0.0);
}

TEST_CASE("advanceFixedStep never accumulates fixed steps, so its interpolation stays zero", "[Time]")
{
    Time time{};

    for (uint32_t step = 0; step < 100; step++)
    {
        time.advanceFixedStep();
    }

    CHECK(time.fixedInterpolation() == 0.0);
    CHECK(time.takeFixedSteps() == 0u);
}
} // namespace Hellfire::Engine::TimeTests
