#pragma once

#include "Input.hpp"
#include "NoCopyNoMove.hpp"
#include "WindowId.hpp"

#include "beman/cstring_view/cstring_view.hpp"
#include "glm/ext/vector_double2.hpp"
#include "glm/ext/vector_int2.hpp"

#include <optional>

struct GLFWwindow;

namespace Hellfire::Engine
{
class WindowManager;

class Window final : NoCopyNoMove
{
    friend WindowManager;

public:
    ~Window();

    [[nodiscard]] WindowId id() const noexcept;
    [[nodiscard]] bool shouldClose() const noexcept;
    [[nodiscard]] glm::ivec2 size() const noexcept;
    [[nodiscard]] glm::ivec2 framebufferSize() const noexcept;
    [[nodiscard]] const Input& input() const noexcept;
    [[nodiscard]] GLFWwindow* handle() const noexcept;

    void setCursorLocked(bool locked) noexcept;

private:
    Window(WindowId id, beman::cstring_view title, glm::ivec2 size) noexcept;

    void tick() noexcept;

private:
    WindowId m_id;
    GLFWwindow* m_handle;
    glm::ivec2 m_size;
    glm::ivec2 m_framebufferSize;
    Input m_input;
    Input m_pendingInput;
    std::optional<glm::dvec2> m_lastCursorPosition;
};
} // namespace Hellfire::Engine
