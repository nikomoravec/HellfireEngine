#include "Input.hpp"
#include "Logger.hpp"
#include "StaticOnly.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "catch2/generators/catch_generators_range.hpp"
#include "glm/ext/vector_double2.hpp"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <memory>
#include <type_traits>

namespace Hellfire::Engine::InputTests
{
class Count final : public StaticOnly
{
public:
    template<typename Enum> requires std::is_scoped_enum_v<Enum>
    [[nodiscard]] static constexpr std::ptrdiff_t matching(const Input& input, bool (Input::*query)(Enum) const noexcept)
    {
        return std::ranges::count_if(magic_enum::enum_values<Enum>(), [&input, query](Enum value) { return (input.*query)(value); });
    }
};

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

TEST_CASE("A default Input has nothing held, Down or Up and no mouse motion", "[Input]")
{
    constexpr Input input{};

    STATIC_CHECK(Count::matching(input, &Input::getKey) == 0);
    STATIC_CHECK(Count::matching(input, &Input::getKeyDown) == 0);
    STATIC_CHECK(Count::matching(input, &Input::getKeyUp) == 0);
    STATIC_CHECK(Count::matching(input, &Input::getMouseButton) == 0);
    STATIC_CHECK(Count::matching(input, &Input::getMouseButtonDown) == 0);
    STATIC_CHECK(Count::matching(input, &Input::getMouseButtonUp) == 0);
    STATIC_CHECK(input.mousePosition() == glm::dvec2{0.0});
    STATIC_CHECK(input.mouseDelta() == glm::dvec2{0.0});
    STATIC_CHECK(input.mouseScrollDelta() == glm::dvec2{0.0});
}

TEST_CASE("A pressed key is Down for one frame and held until released", "[Input]")
{
    Input input{};

    input.pressKey(Input::Key::W);

    CHECK(input.getKey(Input::Key::W));
    CHECK(input.getKeyDown(Input::Key::W));
    CHECK_FALSE(input.getKeyUp(Input::Key::W));

    input.beginFrame();

    CHECK(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyDown(Input::Key::W));
    CHECK_FALSE(input.getKeyUp(Input::Key::W));
}

TEST_CASE("A released key is Up for one frame and no longer held", "[Input]")
{
    Input input{};
    input.pressKey(Input::Key::W);
    input.beginFrame();

    input.releaseKey(Input::Key::W);

    CHECK_FALSE(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyDown(Input::Key::W));
    CHECK(input.getKeyUp(Input::Key::W));

    input.beginFrame();

    CHECK_FALSE(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyUp(Input::Key::W));
}

TEST_CASE("Repeated presses of a held key are not Down again", "[Input]")
{
    Input input{};
    input.pressKey(Input::Key::W);
    input.beginFrame();

    input.pressKey(Input::Key::W);

    CHECK(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyDown(Input::Key::W));
}

TEST_CASE("A key pressed and released within one frame is Down and Up but not held", "[Input]")
{
    Input input{};

    input.pressKey(Input::Key::W);
    input.releaseKey(Input::Key::W);

    CHECK_FALSE(input.getKey(Input::Key::W));
    CHECK(input.getKeyDown(Input::Key::W));
    CHECK(input.getKeyUp(Input::Key::W));
}

TEST_CASE_METHOD(DefaultLoggerFixture, "Releasing a key that is not held is not Up", "[Input]")
{
    Input input{};

    input.releaseKey(Input::Key::W);

    CHECK(m_messageCount == 0u);
    CHECK(Count::matching(input, &Input::getKeyUp) == 0);
}

TEST_CASE("Every key is tracked separately from the other keys and the mouse buttons", "[Input]")
{
    const Input::Key key = GENERATE(from_range(magic_enum::enum_values<Input::Key>()));
    Input input{};

    input.pressKey(key);

    CHECK(input.getKey(key));
    CHECK(input.getKeyDown(key));
    CHECK(Count::matching(input, &Input::getKey) == 1);
    CHECK(Count::matching(input, &Input::getKeyDown) == 1);
    CHECK(Count::matching(input, &Input::getMouseButton) == 0);
    CHECK(Count::matching(input, &Input::getMouseButtonDown) == 0);
}

TEST_CASE("Every mouse button is tracked separately from the other mouse buttons and the keys", "[Input]")
{
    const Input::MouseButton button = GENERATE(from_range(magic_enum::enum_values<Input::MouseButton>()));
    Input input{};

    input.pressMouseButton(button);

    CHECK(input.getMouseButton(button));
    CHECK(input.getMouseButtonDown(button));
    CHECK(Count::matching(input, &Input::getMouseButton) == 1);
    CHECK(Count::matching(input, &Input::getMouseButtonDown) == 1);
    CHECK(Count::matching(input, &Input::getKey) == 0);
    CHECK(Count::matching(input, &Input::getKeyDown) == 0);
}

TEST_CASE("A mouse button goes through Down, held and Up like a key", "[Input]")
{
    const Input::MouseButton button = GENERATE(from_range(magic_enum::enum_values<Input::MouseButton>()));
    Input input{};

    input.pressMouseButton(button);

    CHECK(input.getMouseButton(button));
    CHECK(input.getMouseButtonDown(button));
    CHECK_FALSE(input.getMouseButtonUp(button));

    input.beginFrame();
    input.pressMouseButton(button);

    CHECK(input.getMouseButton(button));
    CHECK_FALSE(input.getMouseButtonDown(button));

    input.releaseMouseButton(button);

    CHECK_FALSE(input.getMouseButton(button));
    CHECK(input.getMouseButtonUp(button));

    input.beginFrame();

    CHECK_FALSE(input.getMouseButtonUp(button));
}

TEST_CASE("releaseAll makes every held key and mouse button Up and nothing else", "[Input]")
{
    Input input{};
    input.pressKey(Input::Key::W);
    input.pressKey(Input::Key::LEFT_SHIFT);
    input.pressKey(Input::Key::Q);
    input.pressMouseButton(Input::MouseButton::RIGHT);
    input.pressMouseButton(Input::MouseButton::LEFT);
    input.beginFrame();
    input.releaseKey(Input::Key::Q);
    input.releaseMouseButton(Input::MouseButton::LEFT);

    input.releaseAll();

    CHECK(Count::matching(input, &Input::getKey) == 0);
    CHECK(Count::matching(input, &Input::getMouseButton) == 0);
    CHECK(input.getKeyUp(Input::Key::W));
    CHECK(input.getKeyUp(Input::Key::LEFT_SHIFT));
    CHECK(input.getKeyUp(Input::Key::Q));
    CHECK(Count::matching(input, &Input::getKeyUp) == 3);
    CHECK(input.getMouseButtonUp(Input::MouseButton::RIGHT));
    CHECK(input.getMouseButtonUp(Input::MouseButton::LEFT));
    CHECK(Count::matching(input, &Input::getMouseButtonUp) == 2);
}

TEST_CASE("moveMouse keeps the latest position and accumulates the delta over a frame", "[Input]")
{
    Input input{};

    input.moveMouse(glm::dvec2{10.0, 20.0}, glm::dvec2{1.0, 2.0});
    input.moveMouse(glm::dvec2{13.0, 24.0}, glm::dvec2{3.0, 4.0});

    CHECK(input.mousePosition() == glm::dvec2{13.0, 24.0});
    CHECK(input.mouseDelta() == glm::dvec2{4.0, 6.0});
}

TEST_CASE("scrollMouse accumulates the scroll delta over a frame", "[Input]")
{
    Input input{};

    input.scrollMouse(glm::dvec2{0.0, 1.0});
    input.scrollMouse(glm::dvec2{0.5, -3.0});

    CHECK(input.mouseScrollDelta() == glm::dvec2{0.5, -2.0});
}

TEST_CASE("beginFrame clears the mouse and scroll deltas but keeps the mouse position", "[Input]")
{
    Input input{};
    input.moveMouse(glm::dvec2{10.0, 20.0}, glm::dvec2{1.0, 2.0});
    input.scrollMouse(glm::dvec2{0.0, 1.0});

    input.beginFrame();

    CHECK(input.mousePosition() == glm::dvec2{10.0, 20.0});
    CHECK(input.mouseDelta() == glm::dvec2{0.0});
    CHECK(input.mouseScrollDelta() == glm::dvec2{0.0});
}

TEST_CASE_METHOD(DefaultLoggerFixture, "Key functions report and ignore an unknown key", "[Input]")
{
    const Input::Key key = GENERATE(static_cast<Input::Key>(magic_enum::enum_count<Input::Key>()), static_cast<Input::Key>(std::numeric_limits<std::underlying_type_t<Input::Key>>::max()));
    Input input{};

    input.pressKey(key);
    input.releaseKey(key);

    CHECK_FALSE(input.getKey(key));
    CHECK_FALSE(input.getKeyDown(key));
    CHECK_FALSE(input.getKeyUp(key));
    CHECK(m_messageCount == 5u);
    CHECK(Count::matching(input, &Input::getKey) == 0);
    CHECK(Count::matching(input, &Input::getKeyDown) == 0);
    CHECK(Count::matching(input, &Input::getKeyUp) == 0);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "Mouse button functions report and ignore an unknown mouse button", "[Input]")
{
    const Input::MouseButton button = GENERATE(static_cast<Input::MouseButton>(magic_enum::enum_count<Input::MouseButton>()), static_cast<Input::MouseButton>(std::numeric_limits<std::underlying_type_t<Input::MouseButton>>::max()));
    Input input{};

    input.pressMouseButton(button);
    input.releaseMouseButton(button);

    CHECK_FALSE(input.getMouseButton(button));
    CHECK_FALSE(input.getMouseButtonDown(button));
    CHECK_FALSE(input.getMouseButtonUp(button));
    CHECK(m_messageCount == 5u);
    CHECK(Count::matching(input, &Input::getMouseButton) == 0);
    CHECK(Count::matching(input, &Input::getMouseButtonDown) == 0);
    CHECK(Count::matching(input, &Input::getMouseButtonUp) == 0);
}

TEST_CASE("accumulate takes the held state and the mouse position from the frame", "[Input]")
{
    Input accumulated{};
    accumulated.pressKey(Input::Key::A);
    accumulated.pressMouseButton(Input::MouseButton::LEFT);
    Input frame{};
    frame.pressKey(Input::Key::B);
    frame.pressMouseButton(Input::MouseButton::RIGHT);
    frame.moveMouse(glm::dvec2{10.0, 20.0}, glm::dvec2{0.0});

    accumulated.accumulate(frame);

    CHECK_FALSE(accumulated.getKey(Input::Key::A));
    CHECK(accumulated.getKey(Input::Key::B));
    CHECK_FALSE(accumulated.getMouseButton(Input::MouseButton::LEFT));
    CHECK(accumulated.getMouseButton(Input::MouseButton::RIGHT));
    CHECK(accumulated.mousePosition() == glm::dvec2{10.0, 20.0});
}

TEST_CASE("accumulate keeps every press and release of several frames until the events are cleared", "[Input]")
{
    Input accumulated{};
    Input frame{};
    frame.pressKey(Input::Key::SPACE);
    frame.pressMouseButton(Input::MouseButton::RIGHT);
    accumulated.accumulate(frame);
    frame.beginFrame();
    frame.releaseKey(Input::Key::SPACE);
    frame.releaseMouseButton(Input::MouseButton::RIGHT);
    accumulated.accumulate(frame);
    frame.beginFrame();

    accumulated.accumulate(frame);

    CHECK_FALSE(accumulated.getKey(Input::Key::SPACE));
    CHECK(accumulated.getKeyDown(Input::Key::SPACE));
    CHECK(accumulated.getKeyUp(Input::Key::SPACE));
    CHECK_FALSE(accumulated.getMouseButton(Input::MouseButton::RIGHT));
    CHECK(accumulated.getMouseButtonDown(Input::MouseButton::RIGHT));
    CHECK(accumulated.getMouseButtonUp(Input::MouseButton::RIGHT));
    CHECK(Count::matching(accumulated, &Input::getKeyDown) == 1);
    CHECK(Count::matching(accumulated, &Input::getKeyUp) == 1);

    accumulated.beginFrame();

    CHECK(Count::matching(accumulated, &Input::getKeyDown) == 0);
    CHECK(Count::matching(accumulated, &Input::getKeyUp) == 0);
    CHECK(Count::matching(accumulated, &Input::getMouseButtonDown) == 0);
    CHECK(Count::matching(accumulated, &Input::getMouseButtonUp) == 0);
}

TEST_CASE("accumulate sums the mouse and scroll deltas of several frames until the events are cleared", "[Input]")
{
    Input accumulated{};
    Input frame{};
    frame.moveMouse(glm::dvec2{1.0, 2.0}, glm::dvec2{1.0, 2.0});
    frame.scrollMouse(glm::dvec2{0.0, 1.0});
    accumulated.accumulate(frame);
    frame.beginFrame();
    frame.moveMouse(glm::dvec2{4.0, 5.0}, glm::dvec2{3.0, 3.0});
    frame.scrollMouse(glm::dvec2{0.5, 2.0});

    accumulated.accumulate(frame);

    CHECK(accumulated.mouseDelta() == glm::dvec2{4.0, 5.0});
    CHECK(accumulated.mouseScrollDelta() == glm::dvec2{0.5, 3.0});
    CHECK(accumulated.mousePosition() == glm::dvec2{4.0, 5.0});

    accumulated.beginFrame();

    CHECK(accumulated.mouseDelta() == glm::dvec2{0.0});
    CHECK(accumulated.mouseScrollDelta() == glm::dvec2{0.0});
    CHECK(accumulated.mousePosition() == glm::dvec2{4.0, 5.0});
}

TEST_CASE("accumulate keeps a key that stays held without repeating its press", "[Input]")
{
    Input accumulated{};
    Input frame{};
    frame.pressKey(Input::Key::W);
    accumulated.accumulate(frame);
    accumulated.beginFrame();
    frame.beginFrame();

    accumulated.accumulate(frame);

    CHECK(accumulated.getKey(Input::Key::W));
    CHECK_FALSE(accumulated.getKeyDown(Input::Key::W));
}
} // namespace Hellfire::Engine::InputTests
