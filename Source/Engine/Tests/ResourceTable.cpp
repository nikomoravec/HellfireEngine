#include "ResourceTable.hpp"
#include "ResourceHandle.hpp"

#include "catch2/catch_test_macros.hpp"

#include <concepts>
#include <cstdint>
#include <memory>
#include <optional>
#include <vector>

namespace Hellfire::Engine::ResourceTableTests
{
class TextureTag;
class BufferTag;

using TextureHandle = ResourceHandle<TextureTag>;
using BufferHandle = ResourceHandle<BufferTag>;

class Texture final
{
public:
    explicit Texture(uint32_t id) noexcept
        : m_id(id)
    {
    }

    [[nodiscard]] uint32_t id() const noexcept
    {
        return m_id;
    }

private:
    uint32_t m_id;
};

using TextureTable = ResourceTable<TextureHandle, Texture>;

template<typename HandleType, typename ResourceType>
concept ValidResourceTable = requires { typename ResourceTable<HandleType, ResourceType>; };

TEST_CASE("Only a ResourceHandle can be the handle type of a table", "[ResourceTable]")
{
    STATIC_CHECK(ValidResourceTable<TextureHandle, Texture>);
    STATIC_CHECK(ValidResourceTable<BufferHandle, uint32_t>);
    STATIC_CHECK_FALSE(ValidResourceTable<uint32_t, Texture>);
    STATIC_CHECK_FALSE(ValidResourceTable<Texture, TextureHandle>);
}

TEST_CASE("add gives every resource its own valid handle", "[ResourceTable]")
{
    TextureTable table{};

    const TextureHandle first = table.add(Texture{1});
    const TextureHandle second = table.add(Texture{2});

    CHECK(first != second);
    CHECK(table.isValid(first));
    CHECK(table.isValid(second));
}

TEST_CASE("get finds the resource of every handle after the table grows", "[ResourceTable]")
{
    constexpr uint32_t TEXTURE_COUNT = 1'000;
    TextureTable table{};
    std::vector<TextureHandle> handles;
    for (uint32_t id = 0; id < TEXTURE_COUNT; ++id)
    {
        handles.push_back(table.add(Texture{id}));
    }

    for (uint32_t id = 0; id < TEXTURE_COUNT; ++id)
    {
        const Texture* const texture = table.get(handles[id]);

        REQUIRE(texture != nullptr);
        CHECK(texture->id() == id);
    }
}

TEST_CASE("get leaves the resource in the table and lets it be changed", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle handle = table.add(Texture{1});

    Texture* const texture = table.get(handle);
    REQUIRE(texture != nullptr);
    *texture = Texture{2};

    CHECK(table.isValid(handle));
    CHECK(table.get(handle) == texture);
    const std::optional<Texture> extracted = table.extract(handle);
    REQUIRE(extracted.has_value());
    CHECK(extracted->id() == 2u);
}

TEST_CASE("get on a const table gives read-only access to the same resource", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle handle = table.add(Texture{1});
    const TextureTable& constTable = table;

    STATIC_CHECK(std::same_as<decltype(constTable.get(handle)), const Texture*>);
    CHECK(constTable.get(handle) == table.get(handle));
    CHECK(constTable.get(TextureHandle{}) == nullptr);
}

TEST_CASE("get returns nullptr for a handle that is not valid", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle oldHandle = table.add(Texture{1});
    static_cast<void>(table.extract(oldHandle));

    CHECK(table.get(oldHandle) == nullptr);
    CHECK(table.get(TextureHandle{}) == nullptr);
    CHECK(table.get(TextureHandle{1, 1}) == nullptr);

    const TextureHandle newHandle = table.add(Texture{2});

    CHECK(table.get(oldHandle) == nullptr);
    CHECK(table.get(newHandle) != nullptr);
}

TEST_CASE("extract returns the resource its handle was given for", "[ResourceTable]")
{
    constexpr uint32_t TEXTURE_COUNT = 1'000;
    TextureTable table{};
    std::vector<TextureHandle> handles;
    for (uint32_t id = 0; id < TEXTURE_COUNT; ++id)
    {
        handles.push_back(table.add(Texture{id}));
    }

    for (uint32_t id = 0; id < TEXTURE_COUNT; ++id)
    {
        const std::optional<Texture> texture = table.extract(handles[id]);

        REQUIRE(texture.has_value());
        CHECK(texture->id() == id);
    }
}

TEST_CASE("extract invalidates only the requested handle", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle first = table.add(Texture{1});
    const TextureHandle extracted = table.add(Texture{2});
    const TextureHandle third = table.add(Texture{3});

    static_cast<void>(table.extract(extracted));

    CHECK_FALSE(table.isValid(extracted));
    CHECK(table.isValid(first));
    CHECK(table.isValid(third));
}

TEST_CASE("A new resource reuses a free slot but the old handle does not reach it", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle oldHandle = table.add(Texture{1});
    static_cast<void>(table.extract(oldHandle));

    const TextureHandle newHandle = table.add(Texture{2});

    CHECK(newHandle.index() == oldHandle.index());
    CHECK(newHandle != oldHandle);
    CHECK_FALSE(table.isValid(oldHandle));
    CHECK_FALSE(table.extract(oldHandle).has_value());

    const std::optional<Texture> texture = table.extract(newHandle);
    REQUIRE(texture.has_value());
    CHECK(texture->id() == 2u);
}

TEST_CASE("Extracting the same handle twice returns nothing and frees the slot once", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle handle = table.add(Texture{1});

    CHECK(table.extract(handle).has_value());
    CHECK_FALSE(table.extract(handle).has_value());

    const TextureHandle first = table.add(Texture{2});
    const TextureHandle second = table.add(Texture{3});
    CHECK(first.index() != second.index());
}

TEST_CASE("Handles that the table never gave out are not valid", "[ResourceTable]")
{
    TextureTable table{};
    const TextureHandle emptyHandle{};
    const TextureHandle outsideHandle{1, 1};

    CHECK_FALSE(table.isValid(emptyHandle));
    CHECK_FALSE(table.isValid(outsideHandle));

    const TextureHandle handle = table.add(Texture{1});

    CHECK_FALSE(table.isValid(emptyHandle));
    CHECK_FALSE(table.isValid(outsideHandle));
    CHECK_FALSE(table.extract(emptyHandle).has_value());
    CHECK_FALSE(table.extract(outsideHandle).has_value());
    CHECK(table.isValid(handle));
}

TEST_CASE("A handle from another table does not match a free slot", "[ResourceTable]")
{
    TextureTable otherTable{};
    static_cast<void>(otherTable.extract(otherTable.add(Texture{1})));
    const TextureHandle otherHandle = otherTable.add(Texture{2});

    TextureTable table{};
    static_cast<void>(table.extract(table.add(Texture{3})));

    CHECK_FALSE(table.isValid(otherHandle));
    CHECK(table.get(otherHandle) == nullptr);
    CHECK_FALSE(table.extract(otherHandle).has_value());

    const TextureHandle first = table.add(Texture{4});
    const TextureHandle second = table.add(Texture{5});
    CHECK(first.index() != second.index());
}

TEST_CASE("A table can hold resources that can only be moved", "[ResourceTable]")
{
    ResourceTable<BufferHandle, std::unique_ptr<uint32_t>> table{};
    static_cast<void>(table.extract(table.add(std::make_unique<uint32_t>(1u))));

    const BufferHandle handle = table.add(std::make_unique<uint32_t>(2u));
    const std::optional<std::unique_ptr<uint32_t>> buffer = table.extract(handle);

    REQUIRE(buffer.has_value());
    REQUIRE(*buffer != nullptr);
    CHECK(**buffer == 2u);
}

TEST_CASE("The table keeps nothing of an extracted resource", "[ResourceTable]")
{
    const auto buffer = std::make_shared<uint32_t>(1u);
    ResourceTable<BufferHandle, std::shared_ptr<uint32_t>> table{};
    const BufferHandle handle = table.add(buffer);
    REQUIRE(buffer.use_count() == 2);

    {
        const std::optional<std::shared_ptr<uint32_t>> extracted = table.extract(handle);

        REQUIRE(extracted.has_value());
        CHECK(*extracted == buffer);
        CHECK(buffer.use_count() == 2);
    }

    CHECK(buffer.use_count() == 1);
}

TEST_CASE("Resources left in a table are destroyed together with it", "[ResourceTable]")
{
    const auto buffer = std::make_shared<uint32_t>(1u);

    {
        ResourceTable<BufferHandle, std::shared_ptr<uint32_t>> table{};
        static_cast<void>(table.add(buffer));
        CHECK(buffer.use_count() == 2);
    }

    CHECK(buffer.use_count() == 1);
}
} // namespace Hellfire::Engine::ResourceTableTests
