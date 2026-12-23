#include "CommandBuffer.hpp"
#include "Logger.hpp"
#include "Scene.hpp"
#include "SceneCommandBuffersExecutor.hpp"
#include "UUIDv4.hpp"

#include "catch2/catch_test_macros.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace Hellfire::Engine::CommandBufferTests
{
class RecordingOutput final : public LogOutput
{
public:
    explicit RecordingOutput(std::vector<std::string>& messages) noexcept
        : m_messages(messages)
    {
    }

    void write(const LogMessage& message) noexcept override
    {
        m_messages.emplace_back(message.text());
    }

private:
    std::vector<std::string>& m_messages;
};

class RecordCommand final
{
public:
    RecordCommand(std::vector<uint32_t>& log, uint32_t value) noexcept
        : m_log(log)
        , m_value(value)
    {
    }

    void apply(Scene&) noexcept
    {
        m_log.push_back(m_value);
    }

private:
    std::vector<uint32_t>& m_log;
    uint32_t m_value;
};

class LifetimeCommand final
{
public:
    LifetimeCommand(uint32_t& appliedCount, uint32_t& destroyedCount) noexcept
        : m_appliedCount(appliedCount)
        , m_destroyedCount(destroyedCount)
    {
    }

    LifetimeCommand(const LifetimeCommand&) = delete;
    LifetimeCommand& operator=(const LifetimeCommand&) = delete;

    ~LifetimeCommand()
    {
        m_destroyedCount++;
    }

    void apply(Scene&) noexcept
    {
        m_appliedCount++;
    }

private:
    uint32_t& m_appliedCount;
    uint32_t& m_destroyedCount;
};

class LargeCommand final
{
public:
    static constexpr std::size_t VALUE_COUNT = 1024;

    LargeCommand(std::vector<uint32_t>& log, uint32_t value) noexcept
        : m_log(log)
        , m_values()
    {
        m_values.fill(value);
    }

    void apply(Scene&) noexcept
    {
        uint32_t recorded = std::numeric_limits<uint32_t>::max();
        if (std::ranges::all_of(m_values, [this](uint32_t value) { return value == m_values.front(); }))
        {
            recorded = m_values.front();
        }

        m_log.push_back(recorded);
    }

private:
    std::vector<uint32_t>& m_log;
    std::array<uint32_t, VALUE_COUNT> m_values;
};

class TinyCommand final
{
public:
    explicit TinyCommand(uint32_t& count) noexcept
        : m_count(count)
    {
    }

    void apply(Scene&) noexcept
    {
        m_count++;
    }

private:
    uint32_t& m_count;
};

class alignas(16) AlignedCommand final
{
public:
    explicit AlignedCommand(std::vector<bool>& aligned) noexcept
        : m_aligned(aligned)
    {
    }

    void apply(Scene&) noexcept
    {
        m_aligned.push_back(reinterpret_cast<std::uintptr_t>(this) % alignof(AlignedCommand) == 0);
    }

private:
    std::vector<bool>& m_aligned;
};

class AddressCommand final
{
public:
    explicit AddressCommand(std::vector<const AddressCommand*>& addresses) noexcept
        : m_addresses(addresses)
    {
    }

    void apply(Scene&) noexcept
    {
        m_addresses.push_back(this);
    }

private:
    std::vector<const AddressCommand*>& m_addresses;
};

class TextCommand final
{
public:
    TextCommand(std::vector<std::string>& log, std::string text) noexcept
        : m_log(log)
        , m_text(std::move(text))
    {
    }

    void apply(Scene&) noexcept
    {
        m_log.push_back(std::move(m_text));
    }

private:
    std::vector<std::string>& m_log;
    std::string m_text;
};

class CommandBufferFixture
{
public:
    CommandBufferFixture()
        : m_messages()
        , m_logger()
        , m_scene()
        , m_executor()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
        m_executor.resize(1);
    }

protected:
    CommandBuffer& commands() noexcept
    {
        return m_executor.buffers()[0];
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
    Scene m_scene;
    SceneCommandBuffersExecutor m_executor;
};

TEST_CASE("generateUUID returns distinct version 4 UUIDs", "[CommandBuffer]")
{
    SceneCommandBuffersExecutor executor{};
    executor.resize(1);
    std::set<UUIDv4> uuids;

    for (uint32_t index = 0; index < 10'000; index++)
    {
        const UUIDv4 uuid = executor.buffers()[0].generateUUID();
        CHECK_FALSE(uuid.isEmpty());
        CHECK(UUIDv4::fromBytes(uuid.bytes()).has_value());
        uuids.insert(uuid);
    }

    CHECK(uuids.size() == 10'000u);
}

TEST_CASE("Each buffer has its own UUID generator seeded independently", "[CommandBuffer]")
{
    SceneCommandBuffersExecutor executor{};
    executor.resize(2);
    std::set<UUIDv4> uuids;

    for (uint32_t index = 0; index < 1'000; index++)
    {
        uuids.insert(executor.buffers()[0].generateUUID());
        uuids.insert(executor.buffers()[1].generateUUID());
    }

    CHECK(uuids.size() == 2'000u);
}

TEST_CASE("A command type must apply to a scene without throwing", "[CommandBuffer]")
{
    STATIC_CHECK(SceneCommand<RecordCommand>);
    STATIC_CHECK(SceneCommand<LifetimeCommand>);
    STATIC_CHECK_FALSE(SceneCommand<int>);
    STATIC_CHECK_FALSE(SceneCommand<std::string>);
}

TEST_CASE_METHOD(CommandBufferFixture, "Commands recorded directly into a buffer are applied in recording order", "[CommandBuffer]")
{
    std::vector<uint32_t> log;
    for (uint32_t value = 0; value < 10; value++)
    {
        commands().emplaceCommand<RecordCommand>(log, value);
    }

    m_executor.apply(m_scene);

    std::vector<uint32_t> expected(10);
    std::iota(expected.begin(), expected.end(), 0u);
    CHECK(log == expected);
    CHECK(m_messages.empty());
}

TEST_CASE_METHOD(CommandBufferFixture, "Applying empties the buffers, so a command runs once and the buffer can be refilled", "[CommandBuffer]")
{
    std::vector<uint32_t> log;
    commands().emplaceCommand<RecordCommand>(log, 1u);
    m_executor.apply(m_scene);

    m_executor.apply(m_scene);
    commands().emplaceCommand<RecordCommand>(log, 2u);
    m_executor.apply(m_scene);

    CHECK(log == std::vector<uint32_t>{1u, 2u});
}

TEST_CASE_METHOD(CommandBufferFixture, "A command with a destructor is destroyed exactly once after it is applied", "[CommandBuffer]")
{
    uint32_t appliedCount = 0;
    uint32_t destroyedCount = 0;
    commands().emplaceCommand<LifetimeCommand>(appliedCount, destroyedCount);

    m_executor.apply(m_scene);
    m_executor.apply(m_scene);

    CHECK(appliedCount == 1u);
    CHECK(destroyedCount == 1u);
}

TEST_CASE("A command that is never applied is destroyed together with its buffer", "[CommandBuffer]")
{
    uint32_t appliedCount = 0;
    uint32_t destroyedCount = 0;

    {
        SceneCommandBuffersExecutor executor{};
        executor.resize(1);
        executor.buffers()[0].emplaceCommand<LifetimeCommand>(appliedCount, destroyedCount);
        executor.buffers()[0].emplaceCommand<LifetimeCommand>(appliedCount, destroyedCount);
    }

    CHECK(appliedCount == 0u);
    CHECK(destroyedCount == 2u);
}

TEST_CASE("Resizing to another thread count destroys the commands of the old buffers", "[CommandBuffer]")
{
    uint32_t appliedCount = 0;
    uint32_t destroyedCount = 0;
    SceneCommandBuffersExecutor executor{};
    executor.resize(1);
    executor.buffers()[0].emplaceCommand<LifetimeCommand>(appliedCount, destroyedCount);

    executor.resize(2);

    CHECK(appliedCount == 0u);
    CHECK(destroyedCount == 1u);
}

TEST_CASE_METHOD(CommandBufferFixture, "Commands that do not fit into the rest of a block go to the next block intact", "[CommandBuffer]")
{
    constexpr uint32_t COMMAND_COUNT = 3 * CommandBuffer::BLOCK_SIZE / sizeof(LargeCommand) + 7;
    std::vector<uint32_t> log;
    for (uint32_t value = 0; value < COMMAND_COUNT; value++)
    {
        commands().emplaceCommand<LargeCommand>(log, value);
    }

    m_executor.apply(m_scene);

    std::vector<uint32_t> expected(COMMAND_COUNT);
    std::iota(expected.begin(), expected.end(), 0u);
    CHECK(log == expected);
}

TEST_CASE_METHOD(CommandBufferFixture, "Blocks are reused after applying without corrupting new commands", "[CommandBuffer]")
{
    constexpr uint32_t COMMAND_COUNT = 2 * CommandBuffer::BLOCK_SIZE / sizeof(LargeCommand);
    std::vector<const AddressCommand*> addresses;
    std::vector<uint32_t> log;

    for (uint32_t round = 0; round < 3; round++)
    {
        commands().emplaceCommand<AddressCommand>(addresses);
        for (uint32_t value = 0; value < COMMAND_COUNT; value++)
        {
            commands().emplaceCommand<LargeCommand>(log, round * COMMAND_COUNT + value);
        }
        m_executor.apply(m_scene);
    }

    std::vector<uint32_t> expected(3 * COMMAND_COUNT);
    std::iota(expected.begin(), expected.end(), 0u);
    CHECK(log == expected);
    REQUIRE(addresses.size() == 3u);
    CHECK(addresses[1] == addresses[0]);
    CHECK(addresses[2] == addresses[0]);
}

TEST_CASE_METHOD(CommandBufferFixture, "Every command is placed at its own alignment even after a smaller command", "[CommandBuffer]")
{
    uint32_t tinyCount = 0;
    std::vector<bool> aligned;
    for (uint32_t index = 0; index < 5'000; index++)
    {
        commands().emplaceCommand<TinyCommand>(tinyCount);
        commands().emplaceCommand<AlignedCommand>(aligned);
    }

    m_executor.apply(m_scene);

    CHECK(tinyCount == 5'000u);
    REQUIRE(aligned.size() == 5'000u);
    CHECK(std::ranges::all_of(aligned, [](bool value) { return value; }));
}

TEST_CASE_METHOD(CommandBufferFixture, "A command can move the heap memory it owns out when it is applied", "[CommandBuffer]")
{
    std::vector<std::string> log;
    const std::string text(1'000, 'x');
    commands().emplaceCommand<TextCommand>(log, text);
    commands().emplaceCommand<TextCommand>(log, "short");

    m_executor.apply(m_scene);

    CHECK(log == std::vector<std::string>{text, "short"});
}

TEST_CASE("A new executor has no buffers and applies nothing", "[CommandBuffer]")
{
    Scene scene{};
    SceneCommandBuffersExecutor executor{};

    executor.apply(scene);

    CHECK(executor.buffers().empty());
}

TEST_CASE("resize creates one buffer per thread and keeps them while the count stays the same", "[CommandBuffer]")
{
    SceneCommandBuffersExecutor executor{};

    executor.resize(4);
    const CommandBuffer* const firstBuffers = executor.buffers().data();
    executor.resize(4);

    CHECK(executor.buffers().size() == 4u);
    CHECK(executor.buffers().data() == firstBuffers);

    executor.resize(2);

    CHECK(executor.buffers().size() == 2u);
}

TEST_CASE_METHOD(CommandBufferFixture, "Commands recorded outside a system graph are applied buffer by buffer", "[CommandBuffer]")
{
    std::vector<uint32_t> log;
    m_executor.resize(3);
    m_executor.buffers()[2].emplaceCommand<RecordCommand>(log, 20u);
    m_executor.buffers()[0].emplaceCommand<RecordCommand>(log, 0u);
    m_executor.buffers()[1].emplaceCommand<RecordCommand>(log, 10u);
    m_executor.buffers()[0].emplaceCommand<RecordCommand>(log, 1u);

    m_executor.apply(m_scene);

    CHECK(log == std::vector<uint32_t>{0u, 1u, 10u, 20u});
}
} // namespace Hellfire::Engine::CommandBufferTests
