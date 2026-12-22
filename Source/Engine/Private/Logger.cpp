#include "Logger.hpp"
#include "Assertion.hpp"

#include "beman/cstring_view/cstring_view.hpp"
#include "fmt/base.h"
#include "fmt/chrono.h"
#include "fmt/format.h"
#include "fmt/std.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <thread>

namespace Hellfire::Engine
{
namespace
{
constinit std::atomic<Logger*> g_defaultLogger{nullptr};
} // namespace

std::string LogMessage::line() const
{
    static const std::chrono::time_zone* const localZone = []() noexcept -> const std::chrono::time_zone* {
        try
        {
            return std::chrono::current_zone();
        }
        catch (...)
        {
            return nullptr;
        }
    }();

    const auto time = std::chrono::floor<std::chrono::milliseconds>(m_time);
    std::chrono::local_time<std::chrono::milliseconds> localTime{time.time_since_epoch()};
    if (localZone != nullptr)
    {
        localTime = localZone->to_local(time);
    }

    const auto threadId = std::this_thread::get_id();

    return fmt::format("[thread:{}][{:%H:%M:%S}][{}][{}]: {}", threadId, localTime, m_level, m_category.name().c_str(), m_text);
}

void LogConsoleOutput::write(const LogMessage& message) noexcept
{
    try
    {
        const auto logLevel = message.level();
        if (logLevel == LogLevel::ERR || logLevel == LogLevel::FATAL)
        {
            fmt::println(stderr, "{}", message.line());
            return;
        }

        fmt::println(stdout, "{}", message.line());
        std::fflush(stdout);
    }
    catch (...)
    {
    }
}

LogFileOutput::LogFileOutput(fmt::buffered_file file) noexcept
    : m_file(std::move(file))
{
}

void LogFileOutput::write(const LogMessage& message) noexcept
{
    try
    {
        m_file.print("{}\n", message.line());
        std::fflush(m_file.get());
    }
    catch (...)
    {
    }
}

Logger::Logger()
    : m_mutex()
    , m_outputs()
{
}

Logger::~Logger()
{
    Logger* expected = this;
    g_defaultLogger.compare_exchange_strong(expected, nullptr);
}

void Logger::addOutput(std::unique_ptr<LogOutput> output)
{
    HELLFIRE_VERIFY_RETURN_VOID(output != nullptr, "Cannot add a null log output");

    const std::scoped_lock lock{m_mutex};
    m_outputs.push_back(std::move(output));
}

void Logger::makeDefault() noexcept
{
    g_defaultLogger.store(this);
}

Logger* Logger::defaultLogger() noexcept
{
    return g_defaultLogger.load();
}

void Logger::write(const LogCategory& category, LogLevel level, fmt::string_view format, fmt::format_args arguments) noexcept
{
    if (level < category.minimumLevel())
    {
        return;
    }

    try
    {
        const std::string text = fmt::vformat(format, arguments);
        const LogMessage message{category, level, std::chrono::system_clock::now(), text};

        const std::scoped_lock lock{m_mutex};
        for (auto&& output : m_outputs)
        {
            output->write(message);
        }
    }
    catch (...)
    {
    }
}
} // namespace Hellfire::Engine
