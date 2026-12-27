#include "WindowManager.hpp"

#include "Assertion.hpp"
#include "Logger.hpp"

#include "GLFW/glfw3.h"

#include <algorithm>
#include <utility>

namespace Hellfire::Engine
{
namespace
{
constexpr LogCategory HF_LOG_WINDOWMANAGER{"WindowManager"};
} // namespace

WindowManager::WindowManager() noexcept
    : m_windows()
    , m_lastWindowId(std::to_underlying(INVALID_WINDOW_ID))
{
    HELLFIRE_VERIFY_TERMINATE(glfwGetPlatform() == 0, "Only one WindowManager can exist at a time");

    glfwSetErrorCallback([](int code, const char* description) noexcept {
        if (Hellfire::Engine::Logger* logger = Logger::defaultLogger(); logger != nullptr)
        {
            logger->error(HF_LOG_WINDOWMANAGER, "GLFW error: code: {:#x}, description: {}", code, description);
        }
    });

    HELLFIRE_VERIFY_TERMINATE(glfwInit() == GLFW_TRUE, "Failed to initialize GLFW");
}

WindowManager::~WindowManager()
{
    m_windows.clear();

    glfwTerminate();
    glfwSetErrorCallback(nullptr);
}

Window& WindowManager::createWindow(beman::cstring_view title, glm::ivec2 size) noexcept
{
    auto nextWindowId = ++m_lastWindowId;
    return *m_windows.emplace_back(new Window{WindowId{nextWindowId}, title, size});
}

Window* WindowManager::findWindow(WindowId id) noexcept
{
    const auto it = std::ranges::find(m_windows, id, &Window::id);
    if (it == m_windows.end())
    {
        return nullptr;
    }

    return it->get();
}

void WindowManager::destroyWindow(WindowId id) noexcept
{
    const auto it = std::ranges::find(m_windows, id, &Window::id);
    HELLFIRE_VERIFY_RETURN_VOID(it != m_windows.end(), "Unknown window id {}", std::to_underlying(id));

    m_windows.erase(it);
}

void WindowManager::tick() noexcept
{
    glfwPollEvents();

    for (const auto& window : m_windows)
    {
        window->tick();
    }
}
} // namespace Hellfire::Engine
