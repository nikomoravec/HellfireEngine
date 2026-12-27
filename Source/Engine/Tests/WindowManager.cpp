#include "WindowManager.hpp"
#include "Input.hpp"
#include "StaticOnly.hpp"
#include "Window.hpp"
#include "WindowId.hpp"

#include "GLFW/glfw3.h"
#include "catch2/catch_test_macros.hpp"
#include "fmt/format.h"
#include "glm/ext/vector_int2.hpp"

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

#include <cstdlib>
#include <exception>
#include <utility>

namespace Hellfire::Engine::WindowManagerTests
{
constexpr glm::ivec2 WINDOW_SIZE{640, 480};
constexpr int TERMINATE_EXIT_CODE = 45;
constexpr auto SECOND_MANAGER_PROCESS_TAG = "[.windowManagerSecondManagerProcess]";
constexpr auto EMPTY_WINDOW_PROCESS_TAG = "[.windowManagerEmptyWindowProcess]";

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
};

class HeadlessPlatform final
{
public:
    HeadlessPlatform() noexcept
    {
        glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_NULL);
    }
};

class WindowManagerFixture
{
public:
    WindowManagerFixture()
        : m_platform()
        , m_windowManager()
    {
    }

protected:
    HeadlessPlatform m_platform;
    WindowManager m_windowManager;
};

class TerminatingWindowManager final : public StaticOnly
{
public:
    static void createSecondManager()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        const HeadlessPlatform platform{};
        const WindowManager windowManager{};
        const WindowManager secondWindowManager{};
    }

    static void createEmptyWindow()
    {
        std::set_terminate([] { std::exit(TERMINATE_EXIT_CODE); });
        const HeadlessPlatform platform{};
        WindowManager windowManager{};
        static_cast<void>(windowManager.createWindow("Empty window", glm::ivec2{WINDOW_SIZE.x, 0}));
    }

    static int run([[maybe_unused]] const char* tag, [[maybe_unused]] void (*scenario)())
    {
#ifdef _WIN32
        const auto quotedProgramPath = fmt::format("\"{}\"", _pgmptr);
        return static_cast<int>(_spawnl(_P_WAIT, _pgmptr, quotedProgramPath.c_str(), tag, nullptr));
#else
        const pid_t processId = fork();
        if (processId == 0)
        {
            scenario();
            _exit(EXIT_SUCCESS);
        }

        int status = 0;
        waitpid(processId, &status, 0);
        return WEXITSTATUS(status);
#endif
    }
};

TEST_CASE("GLFW is initialized exactly while a WindowManager exists", "[WindowManager]")
{
    const HeadlessPlatform platform{};
    REQUIRE(glfwGetPlatform() == 0);

    for (int cycle = 0; cycle < 2; ++cycle)
    {
        {
            WindowManager windowManager{};
            static_cast<void>(windowManager.createWindow("Window", WINDOW_SIZE));

            CHECK(glfwGetPlatform() == GLFW_PLATFORM_NULL);
        }

        CHECK(glfwGetPlatform() == 0);
    }
}

TEST_CASE_METHOD(WindowManagerFixture, "Every window gets its own valid id and is found by it", "[WindowManager]")
{
    const Window& first = m_windowManager.createWindow("First", WINDOW_SIZE);
    const Window& second = m_windowManager.createWindow("Second", WINDOW_SIZE);

    CHECK(first.id() != INVALID_WINDOW_ID);
    CHECK(second.id() != INVALID_WINDOW_ID);
    CHECK(first.id() != second.id());
    CHECK(first.handle() != second.handle());
    CHECK(m_windowManager.findWindow(first.id()) == &first);
    CHECK(m_windowManager.findWindow(second.id()) == &second);
}

TEST_CASE_METHOD(WindowManagerFixture, "findWindow returns nullptr for an id that no window has", "[WindowManager]")
{
    const Window& window = m_windowManager.createWindow("Window", WINDOW_SIZE);
    const WindowId unknownId{std::to_underlying(window.id()) + 1};

    CHECK(m_windowManager.findWindow(unknownId) == nullptr);
    CHECK(m_windowManager.findWindow(INVALID_WINDOW_ID) == nullptr);
}

TEST_CASE_METHOD(WindowManagerFixture, "A window stays at its address and receives events after many others are created", "[WindowManager]")
{
    constexpr int OTHER_WINDOW_COUNT = 32;
    const Window& window = m_windowManager.createWindow("Window", WINDOW_SIZE);

    for (int index = 0; index < OTHER_WINDOW_COUNT; ++index)
    {
        static_cast<void>(m_windowManager.createWindow("Other window", WINDOW_SIZE));
    }
    WindowEvents::key(window, GLFW_KEY_W, GLFW_PRESS);
    m_windowManager.tick();

    REQUIRE(m_windowManager.findWindow(window.id()) == &window);
    CHECK(window.input().getKey(Input::Key::W));
}

TEST_CASE_METHOD(WindowManagerFixture, "destroyWindow removes only the requested window", "[WindowManager]")
{
    const Window& first = m_windowManager.createWindow("First", WINDOW_SIZE);
    const WindowId destroyedId = m_windowManager.createWindow("Second", WINDOW_SIZE).id();
    const Window& third = m_windowManager.createWindow("Third", WINDOW_SIZE);

    m_windowManager.destroyWindow(destroyedId);

    CHECK(m_windowManager.findWindow(destroyedId) == nullptr);
    CHECK(m_windowManager.findWindow(first.id()) == &first);
    CHECK(m_windowManager.findWindow(third.id()) == &third);
}

TEST_CASE_METHOD(WindowManagerFixture, "The id of a destroyed window is not given to a new one", "[WindowManager]")
{
    const WindowId destroyedId = m_windowManager.createWindow("Destroyed window", WINDOW_SIZE).id();
    m_windowManager.destroyWindow(destroyedId);

    const Window& window = m_windowManager.createWindow("Window", WINDOW_SIZE);

    CHECK(window.id() != destroyedId);
    CHECK(m_windowManager.findWindow(destroyedId) == nullptr);
}

TEST_CASE_METHOD(WindowManagerFixture, "destroyWindow with an unknown id leaves the existing windows alone", "[WindowManager]")
{
    const Window& window = m_windowManager.createWindow("Window", WINDOW_SIZE);

    m_windowManager.destroyWindow(INVALID_WINDOW_ID);

    CHECK(m_windowManager.findWindow(window.id()) == &window);
}

TEST_CASE_METHOD(WindowManagerFixture, "tick gives every window its own events", "[WindowManager]")
{
    const Window& first = m_windowManager.createWindow("First", WINDOW_SIZE);
    const Window& second = m_windowManager.createWindow("Second", WINDOW_SIZE);

    WindowEvents::key(first, GLFW_KEY_A, GLFW_PRESS);
    WindowEvents::key(second, GLFW_KEY_B, GLFW_PRESS);
    m_windowManager.tick();

    CHECK(first.input().getKey(Input::Key::A));
    CHECK_FALSE(first.input().getKey(Input::Key::B));
    CHECK_FALSE(second.input().getKey(Input::Key::A));
    CHECK(second.input().getKey(Input::Key::B));
}

TEST_CASE("Creating a second WindowManager terminates", "[WindowManager]")
{
    CHECK(TerminatingWindowManager::run(SECOND_MANAGER_PROCESS_TAG, &TerminatingWindowManager::createSecondManager) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Creating a window without an area terminates", "[WindowManager]")
{
    CHECK(TerminatingWindowManager::run(EMPTY_WINDOW_PROCESS_TAG, &TerminatingWindowManager::createEmptyWindow) == TERMINATE_EXIT_CODE);
}

TEST_CASE("Second WindowManager child process", SECOND_MANAGER_PROCESS_TAG)
{
    TerminatingWindowManager::createSecondManager();
}

TEST_CASE("Window without an area child process", EMPTY_WINDOW_PROCESS_TAG)
{
    TerminatingWindowManager::createEmptyWindow();
}
} // namespace Hellfire::Engine::WindowManagerTests
