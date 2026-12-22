#pragma once

#include "Assertion.hpp"

#include "glm/ext/vector_double2.hpp"
#include "magic_enum/magic_enum.hpp"

#include <bitset>
#include <cstdint>
#include <type_traits>

namespace Hellfire::Engine
{
class Input final
{
public:
    enum class Key : uint32_t
    {
        SPACE,
        APOSTROPHE,
        COMMA,
        MINUS,
        PERIOD,
        SLASH,
        KEY_0,
        KEY_1,
        KEY_2,
        KEY_3,
        KEY_4,
        KEY_5,
        KEY_6,
        KEY_7,
        KEY_8,
        KEY_9,
        SEMICOLON,
        EQUAL,
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,
        LEFT_BRACKET,
        BACKSLASH,
        RIGHT_BRACKET,
        GRAVE_ACCENT,
        WORLD_1,
        WORLD_2,
        ESCAPE,
        ENTER,
        TAB,
        BACKSPACE,
        INSERT,
        DEL,
        RIGHT,
        LEFT,
        DOWN,
        UP,
        PAGE_UP,
        PAGE_DOWN,
        HOME,
        END,
        CAPS_LOCK,
        SCROLL_LOCK,
        NUM_LOCK,
        PRINT_SCREEN,
        PAUSE,
        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,
        F13,
        F14,
        F15,
        F16,
        F17,
        F18,
        F19,
        F20,
        F21,
        F22,
        F23,
        F24,
        F25,
        KP_0,
        KP_1,
        KP_2,
        KP_3,
        KP_4,
        KP_5,
        KP_6,
        KP_7,
        KP_8,
        KP_9,
        KP_DECIMAL,
        KP_DIVIDE,
        KP_MULTIPLY,
        KP_SUBTRACT,
        KP_ADD,
        KP_ENTER,
        KP_EQUAL,
        LEFT_SHIFT,
        LEFT_CONTROL,
        LEFT_ALT,
        LEFT_SUPER,
        RIGHT_SHIFT,
        RIGHT_CONTROL,
        RIGHT_ALT,
        RIGHT_SUPER,
        MENU,
    };

    enum class MouseButton : uint8_t
    {
        LEFT,
        RIGHT,
        MIDDLE,
        X1,
        X2
    };

    static_assert(magic_enum::enum_count<Key>() == static_cast<size_t>(Key::MENU) + 1, "Key is a bitset index: it must be contiguous from 0, end with MENU and fit MAGIC_ENUM_RANGE_MAX");
    static_assert(magic_enum::enum_count<MouseButton>() == static_cast<size_t>(MouseButton::X2) + 1, "MouseButton is a bitset index: it must be contiguous from 0, end with X2 and fit MAGIC_ENUM_RANGE_MAX");

    using KeySet = std::bitset<magic_enum::enum_count<Key>()>;
    using MouseButtonSet = std::bitset<magic_enum::enum_count<MouseButton>()>;

private:
    template<typename Enum, size_t Count> requires std::is_scoped_enum_v<Enum>
    [[nodiscard]] static constexpr bool test(const std::bitset<Count>& set, Enum value) noexcept
    {
        HELLFIRE_VERIFY_RETURN_VALUE(magic_enum::enum_contains(value), false, "Unknown {} {}", magic_enum::enum_type_name<Enum>(), magic_enum::enum_integer(value));
        return set[magic_enum::enum_integer(value)];
    }

    template<typename Enum, size_t Count> requires std::is_scoped_enum_v<Enum>
    static void press(std::bitset<Count>& held, std::bitset<Count>& down, Enum value) noexcept
    {
        HELLFIRE_VERIFY_RETURN_VOID(magic_enum::enum_contains(value), "Unknown {} {}", magic_enum::enum_type_name<Enum>(), magic_enum::enum_integer(value));
        const auto index = magic_enum::enum_integer(value);
        if (!held.test(index))
        {
            down.set(index);
        }
        held.set(index);
    }

    template<typename Enum, size_t Count> requires std::is_scoped_enum_v<Enum>
    static void release(std::bitset<Count>& held, std::bitset<Count>& up, Enum value) noexcept
    {
        HELLFIRE_VERIFY_RETURN_VOID(magic_enum::enum_contains(value), "Unknown {} {}", magic_enum::enum_type_name<Enum>(), magic_enum::enum_integer(value));
        const auto index = magic_enum::enum_integer(value);
        if (held.test(index))
        {
            up.set(index);
        }
        held.reset(index);
    }

public:
    constexpr Input() noexcept
        : m_keys()
        , m_keysDown()
        , m_keysUp()
        , m_mouseButtons()
        , m_mouseButtonsDown()
        , m_mouseButtonsUp()
        , m_mousePosition(0.0)
        , m_mouseDelta(0.0)
        , m_mouseScrollDelta(0.0)
    {
    }

    void beginFrame() noexcept
    {
        m_keysDown.reset();
        m_keysUp.reset();
        m_mouseButtonsDown.reset();
        m_mouseButtonsUp.reset();
        m_mouseDelta = glm::dvec2(0.0);
        m_mouseScrollDelta = glm::dvec2(0.0);
    }

    void pressKey(Key key) noexcept
    {
        press(m_keys, m_keysDown, key);
    }

    void releaseKey(Key key) noexcept
    {
        release(m_keys, m_keysUp, key);
    }

    void pressMouseButton(MouseButton button) noexcept
    {
        press(m_mouseButtons, m_mouseButtonsDown, button);
    }

    void releaseMouseButton(MouseButton button) noexcept
    {
        release(m_mouseButtons, m_mouseButtonsUp, button);
    }

    void releaseAll() noexcept
    {
        m_keysUp |= m_keys;
        m_mouseButtonsUp |= m_mouseButtons;
        m_keys.reset();
        m_mouseButtons.reset();
    }

    void accumulate(const Input& frame) noexcept
    {
        m_keys = frame.m_keys;
        m_keysDown |= frame.m_keysDown;
        m_keysUp |= frame.m_keysUp;
        m_mouseButtons = frame.m_mouseButtons;
        m_mouseButtonsDown |= frame.m_mouseButtonsDown;
        m_mouseButtonsUp |= frame.m_mouseButtonsUp;
        m_mousePosition = frame.m_mousePosition;
        m_mouseDelta += frame.m_mouseDelta;
        m_mouseScrollDelta += frame.m_mouseScrollDelta;
    }

    void moveMouse(glm::dvec2 position, glm::dvec2 delta) noexcept
    {
        m_mousePosition = position;
        m_mouseDelta += delta;
    }

    void scrollMouse(glm::dvec2 delta) noexcept
    {
        m_mouseScrollDelta += delta;
    }

    [[nodiscard]] constexpr bool getKey(Key key) const noexcept
    {
        return test(m_keys, key);
    }

    [[nodiscard]] constexpr bool getKeyDown(Key key) const noexcept
    {
        return test(m_keysDown, key);
    }

    [[nodiscard]] constexpr bool getKeyUp(Key key) const noexcept
    {
        return test(m_keysUp, key);
    }

    [[nodiscard]] constexpr bool getMouseButton(MouseButton button) const noexcept
    {
        return test(m_mouseButtons, button);
    }

    [[nodiscard]] constexpr bool getMouseButtonDown(MouseButton button) const noexcept
    {
        return test(m_mouseButtonsDown, button);
    }

    [[nodiscard]] constexpr bool getMouseButtonUp(MouseButton button) const noexcept
    {
        return test(m_mouseButtonsUp, button);
    }

    [[nodiscard]] constexpr glm::dvec2 mousePosition() const noexcept
    {
        return m_mousePosition;
    }

    [[nodiscard]] constexpr glm::dvec2 mouseDelta() const noexcept
    {
        return m_mouseDelta;
    }

    [[nodiscard]] constexpr glm::dvec2 mouseScrollDelta() const noexcept
    {
        return m_mouseScrollDelta;
    }

private:
    KeySet m_keys;
    KeySet m_keysDown;
    KeySet m_keysUp;
    MouseButtonSet m_mouseButtons;
    MouseButtonSet m_mouseButtonsDown;
    MouseButtonSet m_mouseButtonsUp;
    glm::dvec2 m_mousePosition;
    glm::dvec2 m_mouseDelta;
    glm::dvec2 m_mouseScrollDelta;
};
} // namespace Hellfire::Engine
