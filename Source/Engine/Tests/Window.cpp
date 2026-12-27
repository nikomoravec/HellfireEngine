#include "Window.hpp"
#include "Input.hpp"
#include "StaticOnly.hpp"
#include "WindowManager.hpp"

#include "GLFW/glfw3.h"
#include "catch2/catch_test_macros.hpp"
#include "glm/ext/vector_double2.hpp"
#include "glm/ext/vector_int2.hpp"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <iterator>
#include <string_view>
#include <vector>

namespace Hellfire::Engine::WindowTests
{
constexpr glm::ivec2 WINDOW_SIZE{640, 480};

class WindowEvents final : public StaticOnly
{
public:
    static void key(const Window& window, int key, int action)
    {
        const GLFWkeyfun callback = glfwSetKeyCallback(window.handle(), nullptr);
        REQUIRE(callback != nullptr);
        glfwSetKeyCallback(window.handle(), callback);
        callback(window.handle(), key, 0, action, 0);
    }

    static void mouseButton(const Window& window, int button, int action)
    {
        const GLFWmousebuttonfun callback = glfwSetMouseButtonCallback(window.handle(), nullptr);
        REQUIRE(callback != nullptr);
        glfwSetMouseButtonCallback(window.handle(), callback);
        callback(window.handle(), button, action, 0);
    }

    static void cursorPosition(const Window& window, double x, double y)
    {
        const GLFWcursorposfun callback = glfwSetCursorPosCallback(window.handle(), nullptr);
        REQUIRE(callback != nullptr);
        glfwSetCursorPosCallback(window.handle(), callback);
        callback(window.handle(), x, y);
    }

    static void cursorEnter(const Window& window, int entered)
    {
        const GLFWcursorenterfun callback = glfwSetCursorEnterCallback(window.handle(), nullptr);
        REQUIRE(callback != nullptr);
        glfwSetCursorEnterCallback(window.handle(), callback);
        callback(window.handle(), entered);
    }

    static void scroll(const Window& window, double x, double y)
    {
        const GLFWscrollfun callback = glfwSetScrollCallback(window.handle(), nullptr);
        REQUIRE(callback != nullptr);
        glfwSetScrollCallback(window.handle(), callback);
        callback(window.handle(), x, y);
    }
};

class HeadlessPlatform final
{
public:
    HeadlessPlatform() noexcept
    {
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
    }
};

class WindowFixture
{
public:
    WindowFixture()
        : m_platform()
        , m_windowManager()
        , m_window(m_windowManager.createWindow("Test window", WINDOW_SIZE))
    {
    }

protected:
    HeadlessPlatform m_platform;
    WindowManager m_windowManager;
    Window& m_window;
};

TEST_CASE_METHOD(WindowFixture, "A new window has the requested title and size before the first tick", "[Window]")
{
    CHECK(std::string_view{glfwGetWindowTitle(m_window.handle())} == "Test window");
    CHECK(m_window.size() == WINDOW_SIZE);
    CHECK(m_window.framebufferSize() == WINDOW_SIZE);
}

TEST_CASE_METHOD(WindowFixture, "A new window has no client API and ignores window hints set earlier", "[Window]")
{
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    const Window& window = m_windowManager.createWindow("Other window", WINDOW_SIZE);

    CHECK(glfwGetWindowAttrib(window.handle(), GLFW_CLIENT_API) == GLFW_NO_API);
    CHECK(glfwGetWindowAttrib(window.handle(), GLFW_RESIZABLE) == GLFW_TRUE);
}

TEST_CASE_METHOD(WindowFixture, "A window should close only after it was asked to", "[Window]")
{
    CHECK_FALSE(m_window.shouldClose());

    glfwSetWindowShouldClose(m_window.handle(), GLFW_TRUE);

    CHECK(m_window.shouldClose());
}

TEST_CASE_METHOD(WindowFixture, "A resized window keeps its previous size until the next tick", "[Window]")
{
    constexpr glm::ivec2 NEW_SIZE{800, 600};

    glfwSetWindowSize(m_window.handle(), NEW_SIZE.x, NEW_SIZE.y);

    CHECK(m_window.size() == WINDOW_SIZE);
    CHECK(m_window.framebufferSize() == WINDOW_SIZE);

    m_windowManager.tick();

    CHECK(m_window.size() == NEW_SIZE);
    CHECK(m_window.framebufferSize() == NEW_SIZE);
}

TEST_CASE_METHOD(WindowFixture, "Every Input key is pressed by exactly one GLFW key and the other GLFW keys are ignored", "[Window]")
{
    constexpr auto KEYS = magic_enum::enum_values<Input::Key>();
    std::vector<Input::Key> pressedKeys;

    for (int glfwKey = GLFW_KEY_UNKNOWN; glfwKey <= GLFW_KEY_LAST; ++glfwKey)
    {
        WindowEvents::key(m_window, glfwKey, GLFW_PRESS);
        m_windowManager.tick();
        std::ranges::copy_if(KEYS, std::back_inserter(pressedKeys), [this](Input::Key key) { return m_window.input().getKeyDown(key); });
    }

    CHECK(pressedKeys == std::vector<Input::Key>(KEYS.begin(), KEYS.end()));
}

TEST_CASE_METHOD(WindowFixture, "Every Input mouse button is pressed by exactly one GLFW button and the other GLFW buttons are ignored", "[Window]")
{
    constexpr auto BUTTONS = magic_enum::enum_values<Input::MouseButton>();
    std::vector<Input::MouseButton> pressedButtons;

    for (int glfwButton = GLFW_MOUSE_BUTTON_1; glfwButton <= GLFW_MOUSE_BUTTON_LAST; ++glfwButton)
    {
        WindowEvents::mouseButton(m_window, glfwButton, GLFW_PRESS);
        m_windowManager.tick();
        std::ranges::copy_if(BUTTONS, std::back_inserter(pressedButtons), [this](Input::MouseButton button) { return m_window.input().getMouseButtonDown(button); });
    }

    CHECK(pressedButtons == std::vector<Input::MouseButton>(BUTTONS.begin(), BUTTONS.end()));
}

TEST_CASE_METHOD(WindowFixture, "Key events that arrive between ticks appear in the input for exactly one frame", "[Window]")
{
    const Input& input = m_window.input();

    WindowEvents::key(m_window, GLFW_KEY_W, GLFW_PRESS);

    CHECK_FALSE(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyDown(Input::Key::W));

    m_windowManager.tick();

    CHECK(input.getKey(Input::Key::W));
    CHECK(input.getKeyDown(Input::Key::W));

    m_windowManager.tick();

    CHECK(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyDown(Input::Key::W));

    WindowEvents::key(m_window, GLFW_KEY_W, GLFW_RELEASE);

    CHECK(input.getKey(Input::Key::W));
    CHECK_FALSE(input.getKeyUp(Input::Key::W));

    m_windowManager.tick();

    CHECK_FALSE(input.getKey(Input::Key::W));
    CHECK(input.getKeyUp(Input::Key::W));

    m_windowManager.tick();

    CHECK_FALSE(input.getKeyUp(Input::Key::W));
}

TEST_CASE_METHOD(WindowFixture, "Mouse button events that arrive between ticks appear in the input for exactly one frame", "[Window]")
{
    const Input& input = m_window.input();

    WindowEvents::mouseButton(m_window, GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS);

    CHECK_FALSE(input.getMouseButton(Input::MouseButton::RIGHT));

    m_windowManager.tick();

    CHECK(input.getMouseButton(Input::MouseButton::RIGHT));
    CHECK(input.getMouseButtonDown(Input::MouseButton::RIGHT));

    WindowEvents::mouseButton(m_window, GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE);

    CHECK(input.getMouseButton(Input::MouseButton::RIGHT));

    m_windowManager.tick();

    CHECK_FALSE(input.getMouseButton(Input::MouseButton::RIGHT));
    CHECK_FALSE(input.getMouseButtonDown(Input::MouseButton::RIGHT));
    CHECK(input.getMouseButtonUp(Input::MouseButton::RIGHT));

    m_windowManager.tick();

    CHECK_FALSE(input.getMouseButtonUp(Input::MouseButton::RIGHT));
}

TEST_CASE_METHOD(WindowFixture, "A repeating key stays held without being Down or Up again", "[Window]")
{
    WindowEvents::key(m_window, GLFW_KEY_W, GLFW_PRESS);
    m_windowManager.tick();

    WindowEvents::key(m_window, GLFW_KEY_W, GLFW_REPEAT);
    m_windowManager.tick();

    CHECK(m_window.input().getKey(Input::Key::W));
    CHECK_FALSE(m_window.input().getKeyDown(Input::Key::W));
    CHECK_FALSE(m_window.input().getKeyUp(Input::Key::W));
}

TEST_CASE_METHOD(WindowFixture, "The first cursor position has no delta and the following ones add up over a frame", "[Window]")
{
    const Input& input = m_window.input();

    WindowEvents::cursorPosition(m_window, 100.0, 50.0);
    m_windowManager.tick();

    CHECK(input.mousePosition() == glm::dvec2{100.0, 50.0});
    CHECK(input.mouseDelta() == glm::dvec2{0.0});

    WindowEvents::cursorPosition(m_window, 110.0, 45.0);
    WindowEvents::cursorPosition(m_window, 130.0, 60.0);
    m_windowManager.tick();

    CHECK(input.mousePosition() == glm::dvec2{130.0, 60.0});
    CHECK(input.mouseDelta() == glm::dvec2{30.0, 10.0});

    m_windowManager.tick();

    CHECK(input.mousePosition() == glm::dvec2{130.0, 60.0});
    CHECK(input.mouseDelta() == glm::dvec2{0.0});
}

TEST_CASE_METHOD(WindowFixture, "A cursor that leaves the window and comes back elsewhere has no delta", "[Window]")
{
    WindowEvents::cursorEnter(m_window, GLFW_TRUE);
    WindowEvents::cursorPosition(m_window, 10.0, 10.0);
    WindowEvents::cursorEnter(m_window, GLFW_FALSE);
    WindowEvents::cursorEnter(m_window, GLFW_TRUE);
    WindowEvents::cursorPosition(m_window, 600.0, 400.0);
    m_windowManager.tick();

    CHECK(m_window.input().mousePosition() == glm::dvec2{600.0, 400.0});
    CHECK(m_window.input().mouseDelta() == glm::dvec2{0.0});
}

TEST_CASE_METHOD(WindowFixture, "Scroll offsets add up over a frame and are gone in the next one", "[Window]")
{
    WindowEvents::scroll(m_window, 0.0, 1.0);
    WindowEvents::scroll(m_window, 0.5, 2.0);
    m_windowManager.tick();

    CHECK(m_window.input().mouseScrollDelta() == glm::dvec2{0.5, 3.0});

    m_windowManager.tick();

    CHECK(m_window.input().mouseScrollDelta() == glm::dvec2{0.0});
}

TEST_CASE_METHOD(WindowFixture, "setCursorLocked disables the cursor and brings it back", "[Window]")
{
    m_window.setCursorLocked(true);

    CHECK(glfwGetInputMode(m_window.handle(), GLFW_CURSOR) == GLFW_CURSOR_DISABLED);

    m_window.setCursorLocked(false);

    CHECK(glfwGetInputMode(m_window.handle(), GLFW_CURSOR) == GLFW_CURSOR_NORMAL);
}

TEST_CASE_METHOD(WindowFixture, "A cursor returned to its old position by unlocking has no delta", "[Window]")
{
    WindowEvents::cursorPosition(m_window, 100.0, 100.0);
    m_window.setCursorLocked(true);
    WindowEvents::cursorPosition(m_window, 4000.0, 100.0);
    WindowEvents::cursorPosition(m_window, 5000.0, 100.0);
    m_windowManager.tick();

    CHECK(m_window.input().mouseDelta() == glm::dvec2{1000.0, 0.0});

    m_window.setCursorLocked(false);
    WindowEvents::cursorPosition(m_window, 100.0, 100.0);
    m_windowManager.tick();

    CHECK(m_window.input().mousePosition() == glm::dvec2{100.0, 100.0});
    CHECK(m_window.input().mouseDelta() == glm::dvec2{0.0});
}
} // namespace Hellfire::Engine::WindowTests
