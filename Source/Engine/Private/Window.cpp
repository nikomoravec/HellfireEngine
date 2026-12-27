#include "Window.hpp"

#include "Assertion.hpp"
#include "Input.hpp"
#include "StaticOnly.hpp"

#include "GLFW/glfw3.h"

#include <optional>

namespace Hellfire::Engine
{
namespace
{
class GlfwInput final : public StaticOnly
{
public:
    [[nodiscard]] static std::optional<Input::Key> getKey(int key) noexcept;
    [[nodiscard]] static std::optional<Input::MouseButton> getMouseButton(int button) noexcept;
};

std::optional<Input::Key> GlfwInput::getKey(int key) noexcept
{
    switch (key)
    {
    case GLFW_KEY_SPACE:
        return Input::Key::SPACE;
    case GLFW_KEY_APOSTROPHE:
        return Input::Key::APOSTROPHE;
    case GLFW_KEY_COMMA:
        return Input::Key::COMMA;
    case GLFW_KEY_MINUS:
        return Input::Key::MINUS;
    case GLFW_KEY_PERIOD:
        return Input::Key::PERIOD;
    case GLFW_KEY_SLASH:
        return Input::Key::SLASH;
    case GLFW_KEY_0:
        return Input::Key::KEY_0;
    case GLFW_KEY_1:
        return Input::Key::KEY_1;
    case GLFW_KEY_2:
        return Input::Key::KEY_2;
    case GLFW_KEY_3:
        return Input::Key::KEY_3;
    case GLFW_KEY_4:
        return Input::Key::KEY_4;
    case GLFW_KEY_5:
        return Input::Key::KEY_5;
    case GLFW_KEY_6:
        return Input::Key::KEY_6;
    case GLFW_KEY_7:
        return Input::Key::KEY_7;
    case GLFW_KEY_8:
        return Input::Key::KEY_8;
    case GLFW_KEY_9:
        return Input::Key::KEY_9;
    case GLFW_KEY_SEMICOLON:
        return Input::Key::SEMICOLON;
    case GLFW_KEY_EQUAL:
        return Input::Key::EQUAL;
    case GLFW_KEY_A:
        return Input::Key::A;
    case GLFW_KEY_B:
        return Input::Key::B;
    case GLFW_KEY_C:
        return Input::Key::C;
    case GLFW_KEY_D:
        return Input::Key::D;
    case GLFW_KEY_E:
        return Input::Key::E;
    case GLFW_KEY_F:
        return Input::Key::F;
    case GLFW_KEY_G:
        return Input::Key::G;
    case GLFW_KEY_H:
        return Input::Key::H;
    case GLFW_KEY_I:
        return Input::Key::I;
    case GLFW_KEY_J:
        return Input::Key::J;
    case GLFW_KEY_K:
        return Input::Key::K;
    case GLFW_KEY_L:
        return Input::Key::L;
    case GLFW_KEY_M:
        return Input::Key::M;
    case GLFW_KEY_N:
        return Input::Key::N;
    case GLFW_KEY_O:
        return Input::Key::O;
    case GLFW_KEY_P:
        return Input::Key::P;
    case GLFW_KEY_Q:
        return Input::Key::Q;
    case GLFW_KEY_R:
        return Input::Key::R;
    case GLFW_KEY_S:
        return Input::Key::S;
    case GLFW_KEY_T:
        return Input::Key::T;
    case GLFW_KEY_U:
        return Input::Key::U;
    case GLFW_KEY_V:
        return Input::Key::V;
    case GLFW_KEY_W:
        return Input::Key::W;
    case GLFW_KEY_X:
        return Input::Key::X;
    case GLFW_KEY_Y:
        return Input::Key::Y;
    case GLFW_KEY_Z:
        return Input::Key::Z;
    case GLFW_KEY_LEFT_BRACKET:
        return Input::Key::LEFT_BRACKET;
    case GLFW_KEY_BACKSLASH:
        return Input::Key::BACKSLASH;
    case GLFW_KEY_RIGHT_BRACKET:
        return Input::Key::RIGHT_BRACKET;
    case GLFW_KEY_GRAVE_ACCENT:
        return Input::Key::GRAVE_ACCENT;
    case GLFW_KEY_WORLD_1:
        return Input::Key::WORLD_1;
    case GLFW_KEY_WORLD_2:
        return Input::Key::WORLD_2;
    case GLFW_KEY_ESCAPE:
        return Input::Key::ESCAPE;
    case GLFW_KEY_ENTER:
        return Input::Key::ENTER;
    case GLFW_KEY_TAB:
        return Input::Key::TAB;
    case GLFW_KEY_BACKSPACE:
        return Input::Key::BACKSPACE;
    case GLFW_KEY_INSERT:
        return Input::Key::INSERT;
    case GLFW_KEY_DELETE:
        return Input::Key::DEL;
    case GLFW_KEY_RIGHT:
        return Input::Key::RIGHT;
    case GLFW_KEY_LEFT:
        return Input::Key::LEFT;
    case GLFW_KEY_DOWN:
        return Input::Key::DOWN;
    case GLFW_KEY_UP:
        return Input::Key::UP;
    case GLFW_KEY_PAGE_UP:
        return Input::Key::PAGE_UP;
    case GLFW_KEY_PAGE_DOWN:
        return Input::Key::PAGE_DOWN;
    case GLFW_KEY_HOME:
        return Input::Key::HOME;
    case GLFW_KEY_END:
        return Input::Key::END;
    case GLFW_KEY_CAPS_LOCK:
        return Input::Key::CAPS_LOCK;
    case GLFW_KEY_SCROLL_LOCK:
        return Input::Key::SCROLL_LOCK;
    case GLFW_KEY_NUM_LOCK:
        return Input::Key::NUM_LOCK;
    case GLFW_KEY_PRINT_SCREEN:
        return Input::Key::PRINT_SCREEN;
    case GLFW_KEY_PAUSE:
        return Input::Key::PAUSE;
    case GLFW_KEY_F1:
        return Input::Key::F1;
    case GLFW_KEY_F2:
        return Input::Key::F2;
    case GLFW_KEY_F3:
        return Input::Key::F3;
    case GLFW_KEY_F4:
        return Input::Key::F4;
    case GLFW_KEY_F5:
        return Input::Key::F5;
    case GLFW_KEY_F6:
        return Input::Key::F6;
    case GLFW_KEY_F7:
        return Input::Key::F7;
    case GLFW_KEY_F8:
        return Input::Key::F8;
    case GLFW_KEY_F9:
        return Input::Key::F9;
    case GLFW_KEY_F10:
        return Input::Key::F10;
    case GLFW_KEY_F11:
        return Input::Key::F11;
    case GLFW_KEY_F12:
        return Input::Key::F12;
    case GLFW_KEY_F13:
        return Input::Key::F13;
    case GLFW_KEY_F14:
        return Input::Key::F14;
    case GLFW_KEY_F15:
        return Input::Key::F15;
    case GLFW_KEY_F16:
        return Input::Key::F16;
    case GLFW_KEY_F17:
        return Input::Key::F17;
    case GLFW_KEY_F18:
        return Input::Key::F18;
    case GLFW_KEY_F19:
        return Input::Key::F19;
    case GLFW_KEY_F20:
        return Input::Key::F20;
    case GLFW_KEY_F21:
        return Input::Key::F21;
    case GLFW_KEY_F22:
        return Input::Key::F22;
    case GLFW_KEY_F23:
        return Input::Key::F23;
    case GLFW_KEY_F24:
        return Input::Key::F24;
    case GLFW_KEY_F25:
        return Input::Key::F25;
    case GLFW_KEY_KP_0:
        return Input::Key::KP_0;
    case GLFW_KEY_KP_1:
        return Input::Key::KP_1;
    case GLFW_KEY_KP_2:
        return Input::Key::KP_2;
    case GLFW_KEY_KP_3:
        return Input::Key::KP_3;
    case GLFW_KEY_KP_4:
        return Input::Key::KP_4;
    case GLFW_KEY_KP_5:
        return Input::Key::KP_5;
    case GLFW_KEY_KP_6:
        return Input::Key::KP_6;
    case GLFW_KEY_KP_7:
        return Input::Key::KP_7;
    case GLFW_KEY_KP_8:
        return Input::Key::KP_8;
    case GLFW_KEY_KP_9:
        return Input::Key::KP_9;
    case GLFW_KEY_KP_DECIMAL:
        return Input::Key::KP_DECIMAL;
    case GLFW_KEY_KP_DIVIDE:
        return Input::Key::KP_DIVIDE;
    case GLFW_KEY_KP_MULTIPLY:
        return Input::Key::KP_MULTIPLY;
    case GLFW_KEY_KP_SUBTRACT:
        return Input::Key::KP_SUBTRACT;
    case GLFW_KEY_KP_ADD:
        return Input::Key::KP_ADD;
    case GLFW_KEY_KP_ENTER:
        return Input::Key::KP_ENTER;
    case GLFW_KEY_KP_EQUAL:
        return Input::Key::KP_EQUAL;
    case GLFW_KEY_LEFT_SHIFT:
        return Input::Key::LEFT_SHIFT;
    case GLFW_KEY_LEFT_CONTROL:
        return Input::Key::LEFT_CONTROL;
    case GLFW_KEY_LEFT_ALT:
        return Input::Key::LEFT_ALT;
    case GLFW_KEY_LEFT_SUPER:
        return Input::Key::LEFT_SUPER;
    case GLFW_KEY_RIGHT_SHIFT:
        return Input::Key::RIGHT_SHIFT;
    case GLFW_KEY_RIGHT_CONTROL:
        return Input::Key::RIGHT_CONTROL;
    case GLFW_KEY_RIGHT_ALT:
        return Input::Key::RIGHT_ALT;
    case GLFW_KEY_RIGHT_SUPER:
        return Input::Key::RIGHT_SUPER;
    case GLFW_KEY_MENU:
        return Input::Key::MENU;
    default:
        return std::nullopt;
    }
}

std::optional<Input::MouseButton> GlfwInput::getMouseButton(int button) noexcept
{
    switch (button)
    {
    case GLFW_MOUSE_BUTTON_LEFT:
        return Input::MouseButton::LEFT;
    case GLFW_MOUSE_BUTTON_RIGHT:
        return Input::MouseButton::RIGHT;
    case GLFW_MOUSE_BUTTON_MIDDLE:
        return Input::MouseButton::MIDDLE;
    case GLFW_MOUSE_BUTTON_4:
        return Input::MouseButton::X1;
    case GLFW_MOUSE_BUTTON_5:
        return Input::MouseButton::X2;
    default:
        return std::nullopt;
    }
}
} // namespace

Window::Window(WindowId id, beman::cstring_view title, glm::ivec2 size) noexcept
    : m_id(id)
    , m_handle(nullptr)
    , m_size(0)
    , m_framebufferSize(0)
    , m_input()
    , m_pendingInput()
    , m_lastCursorPosition()
{
    HELLFIRE_VERIFY_TERMINATE(size.x > 0 && size.y > 0, "Window size must be positive, got {}x{}", size.x, size.y);

    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    m_handle = glfwCreateWindow(size.x, size.y, title.c_str(), nullptr, nullptr);
    HELLFIRE_VERIFY_TERMINATE(m_handle != nullptr, "Cannot create window {}", title.c_str());

    glfwSetWindowUserPointer(m_handle, this);

    glfwSetKeyCallback(m_handle, [](GLFWwindow* handle, int glfwKey, int, int action, int) noexcept {
        const auto key = GlfwInput::getKey(glfwKey);
        if (!key.has_value())
        {
            return;
        }

        Input& input = static_cast<Window*>(glfwGetWindowUserPointer(handle))->m_pendingInput;
        if (action == GLFW_PRESS)
        {
            input.pressKey(*key);
        }
        else if (action == GLFW_RELEASE)
        {
            input.releaseKey(*key);
        }
    });

    glfwSetMouseButtonCallback(m_handle, [](GLFWwindow* handle, int glfwButton, int action, int) noexcept {
        const auto button = GlfwInput::getMouseButton(glfwButton);
        if (!button.has_value())
        {
            return;
        }

        Input& input = static_cast<Window*>(glfwGetWindowUserPointer(handle))->m_pendingInput;
        if (action == GLFW_PRESS)
        {
            input.pressMouseButton(*button);
        }
        else if (action == GLFW_RELEASE)
        {
            input.releaseMouseButton(*button);
        }
    });

    glfwSetCursorPosCallback(m_handle, [](GLFWwindow* handle, double x, double y) noexcept {
        auto& window = *static_cast<Window*>(glfwGetWindowUserPointer(handle));
        const glm::dvec2 position{x, y};
        window.m_pendingInput.moveMouse(position, position - window.m_lastCursorPosition.value_or(position));
        window.m_lastCursorPosition = position;
    });

    glfwSetCursorEnterCallback(m_handle, [](GLFWwindow* handle, int entered) noexcept {
        if (entered == GLFW_FALSE)
        {
            static_cast<Window*>(glfwGetWindowUserPointer(handle))->m_lastCursorPosition.reset();
        }
    });

    glfwSetScrollCallback(m_handle, [](GLFWwindow* handle, double x, double y) noexcept {
        static_cast<Window*>(glfwGetWindowUserPointer(handle))->m_pendingInput.scrollMouse(glm::dvec2(x, y));
    });

    tick();
}

Window::~Window()
{
    glfwDestroyWindow(m_handle);
}

void Window::tick() noexcept
{
    m_input = m_pendingInput;
    m_pendingInput.beginFrame();

    glfwGetWindowSize(m_handle, &m_size.x, &m_size.y);
    glfwGetFramebufferSize(m_handle, &m_framebufferSize.x, &m_framebufferSize.y);
}

WindowId Window::id() const noexcept
{
    return m_id;
}

bool Window::shouldClose() const noexcept
{
    return glfwWindowShouldClose(m_handle) == GLFW_TRUE;
}

glm::ivec2 Window::size() const noexcept
{
    return m_size;
}

glm::ivec2 Window::framebufferSize() const noexcept
{
    return m_framebufferSize;
}

const Input& Window::input() const noexcept
{
    return m_input;
}

GLFWwindow* Window::handle() const noexcept
{
    return m_handle;
}

void Window::setCursorLocked(bool locked) noexcept
{
    int mode = GLFW_CURSOR_NORMAL;
    if (locked)
    {
        mode = GLFW_CURSOR_DISABLED;
    }

    glfwSetInputMode(m_handle, GLFW_CURSOR, mode);
    m_lastCursorPosition.reset();
}

} // namespace Hellfire::Engine
