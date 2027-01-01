#include "Graphics/UniqueResource.hpp"
#include "Graphics/RenderDevice.hpp"
#include "ResourceHandle.hpp"

#include "catch2/catch_template_test_macros.hpp"
#include "catch2/catch_test_macros.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace Hellfire::Engine::Graphics::UniqueResourceTests
{
class UnusedQueue final : public CommandQueue
{
public:
    [[nodiscard]] bool isFinished(SubmissionId) const noexcept override
    {
        return true;
    }

private:
    SubmissionId execute(std::span<const CommandList* const>) noexcept override
    {
        return INVALID_SUBMISSION_ID;
    }
};

class RecordingDevice final : public RenderDevice
{
public:
    RecordingDevice() noexcept
        : m_queue()
        , m_retired()
        , m_retiredCount(0)
    {
    }

    [[nodiscard]] std::unique_ptr<Swapchain> createSwapchain(const Window&) noexcept override
    {
        return nullptr;
    }

    [[nodiscard]] UniqueTexture createTexture(const TextureDescription&) noexcept override
    {
        return {};
    }

    [[nodiscard]] UniqueBuffer createBuffer(std::size_t) noexcept override
    {
        return {};
    }

    [[nodiscard]] std::expected<UniqueShader, ShaderError> createShader(std::span<const uint32_t>, std::span<const uint32_t>) noexcept override
    {
        return std::unexpected(ShaderError::INVALID_BYTECODE);
    }

    [[nodiscard]] std::expected<UniqueGraphicsPipeline, GraphicsPipelineError> createPipeline(const GraphicsPipelineDescription&) noexcept override
    {
        return std::unexpected(GraphicsPipelineError::CREATION_FAILED);
    }

    void retire(TextureHandle texture) noexcept override
    {
        record(texture);
    }

    void retire(BufferHandle buffer) noexcept override
    {
        record(buffer);
    }

    void retire(ShaderHandle shader) noexcept override
    {
        record(shader);
    }

    void retire(GraphicsPipelineHandle pipeline) noexcept override
    {
        record(pipeline);
    }

    [[nodiscard]] CommandQueue& graphicsQueue() noexcept override
    {
        return m_queue;
    }

    [[nodiscard]] CommandQueue& transferQueue() noexcept override
    {
        return m_queue;
    }

    [[nodiscard]] uint32_t readPixel(TextureHandle, glm::ivec2) noexcept override
    {
        return 0;
    }

    void waitIdle() noexcept override
    {
    }

    template<ResourceHandleType HandleType>
    [[nodiscard]] const std::vector<HandleType>& retired() const noexcept
    {
        return std::get<std::vector<HandleType>>(m_retired);
    }

    [[nodiscard]] std::size_t retiredCount() const noexcept
    {
        return m_retiredCount;
    }

private:
    template<ResourceHandleType HandleType>
    void record(HandleType handle) noexcept
    {
        std::get<std::vector<HandleType>>(m_retired).push_back(handle);
        ++m_retiredCount;
    }

private:
    UnusedQueue m_queue;
    std::tuple<std::vector<TextureHandle>, std::vector<BufferHandle>, std::vector<ShaderHandle>, std::vector<GraphicsPipelineHandle>> m_retired;
    std::size_t m_retiredCount;
};

TEMPLATE_TEST_CASE("A unique resource can be moved but not copied", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    using Resource = UniqueResource<TestType>;

    STATIC_CHECK_FALSE(std::is_copy_constructible_v<Resource>);
    STATIC_CHECK_FALSE(std::is_copy_assignable_v<Resource>);
    STATIC_CHECK(std::is_nothrow_move_constructible_v<Resource>);
    STATIC_CHECK(std::is_nothrow_move_assignable_v<Resource>);
}

TEMPLATE_TEST_CASE("The destructor retires the resource once", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType handle(3, 7);
    RecordingDevice device;

    {
        const UniqueResource<TestType> resource(device, handle);
        CHECK(resource.handle() == handle);
        CHECK(device.retiredCount() == 0);
    }

    CHECK(device.retired<TestType>() == std::vector{handle});
    CHECK(device.retiredCount() == 1);
}

TEMPLATE_TEST_CASE("An explicit retire leaves nothing for the destructor", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType handle(3, 7);
    RecordingDevice device;

    {
        UniqueResource<TestType> resource(device, handle);

        resource.retire();
        CHECK_FALSE(resource.handle().isValid());
        CHECK(device.retired<TestType>() == std::vector{handle});

        resource.retire();
    }

    CHECK(device.retiredCount() == 1);
}

TEMPLATE_TEST_CASE("An empty resource retires nothing", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    RecordingDevice device;

    {
        const UniqueResource<TestType> withoutDevice;
        const UniqueResource<TestType> withDevice(device, TestType{});

        CHECK_FALSE(withoutDevice.handle().isValid());
        CHECK_FALSE(withDevice.handle().isValid());
    }

    CHECK(device.retiredCount() == 0);
}

TEMPLATE_TEST_CASE("Move construction transfers the resource", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType handle(3, 7);
    RecordingDevice device;

    {
        UniqueResource<TestType> source(device, handle);
        const UniqueResource<TestType> target(std::move(source));

        CHECK_FALSE(source.handle().isValid());
        CHECK(target.handle() == handle);
        CHECK(device.retiredCount() == 0);
    }

    CHECK(device.retired<TestType>() == std::vector{handle});
    CHECK(device.retiredCount() == 1);
}

TEMPLATE_TEST_CASE("Move assignment retires the old resource and takes the new one", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType oldHandle(3, 7);
    const TestType newHandle(4, 8);
    RecordingDevice oldDevice;
    RecordingDevice newDevice;

    {
        UniqueResource<TestType> target(oldDevice, oldHandle);
        UniqueResource<TestType> source(newDevice, newHandle);

        target = std::move(source);

        CHECK_FALSE(source.handle().isValid());
        CHECK(target.handle() == newHandle);
        CHECK(oldDevice.retired<TestType>() == std::vector{oldHandle});
        CHECK(newDevice.retiredCount() == 0);
    }

    CHECK(oldDevice.retiredCount() == 1);
    CHECK(newDevice.retired<TestType>() == std::vector{newHandle});
    CHECK(newDevice.retiredCount() == 1);
}

TEMPLATE_TEST_CASE("Assigning an empty resource retires the old one", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType handle(3, 7);
    RecordingDevice device;

    UniqueResource<TestType> resource(device, handle);
    resource = UniqueResource<TestType>{};

    CHECK_FALSE(resource.handle().isValid());
    CHECK(device.retired<TestType>() == std::vector{handle});
}

TEMPLATE_TEST_CASE("Assigning a resource to itself keeps it", "[UniqueResource]", TextureHandle, BufferHandle, ShaderHandle, GraphicsPipelineHandle)
{
    const TestType handle(3, 7);
    RecordingDevice device;

    UniqueResource<TestType> resource(device, handle);
    UniqueResource<TestType>& sameResource = resource;
    resource = std::move(sameResource);

    CHECK(resource.handle() == handle);
    CHECK(device.retiredCount() == 0);
}
} // namespace Hellfire::Engine::Graphics::UniqueResourceTests
