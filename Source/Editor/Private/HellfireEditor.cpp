#include "Logger.hpp"

#include <memory>

constexpr Hellfire::Engine::LogCategory HF_LOG_EDITOR{"Editor"};

int main()
{
    Hellfire::Engine::Logger l{};
    l.addOutput(std::make_unique<Hellfire::Engine::LogConsoleOutput>());
    l.addOutput(std::make_unique<Hellfire::Engine::LogFileOutput>(fmt::buffered_file{"OutputLog.txt", "w"}));
    l.makeDefault();

    l.info(HF_LOG_EDITOR, "Hello, {}", "Hellfire!");
    return 0;
}
