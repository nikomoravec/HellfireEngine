#pragma once

#include "NoCopyNoMove.hpp"
#include "Window.hpp"
#include "WindowId.hpp"

#include "beman/cstring_view/cstring_view.hpp"
#include "glm/ext/vector_int2.hpp"

#include <memory>
#include <type_traits>
#include <vector>

namespace Hellfire::Engine
{
class WindowManager final : NoCopyNoMove
{
public:
    WindowManager() noexcept;
    ~WindowManager();

    [[nodiscard]] Window& createWindow(beman::cstring_view title, glm::ivec2 size) noexcept;
    [[nodiscard]] Window* findWindow(WindowId id) noexcept;
    void destroyWindow(WindowId id) noexcept;

    void tick() noexcept;

private:
    std::vector<std::unique_ptr<Window>> m_windows;
    std::underlying_type_t<WindowId> m_lastWindowId;
};
} // namespace Hellfire::Engine
