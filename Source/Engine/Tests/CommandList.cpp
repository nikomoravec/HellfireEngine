#include "Graphics/CommandList.hpp"
#include "ResourceHandle.hpp"
#include "StaticOnly.hpp"

#include "catch2/catch_test_macros.hpp"
#include "glm/ext/matrix_float4x4.hpp"
#include "glm/ext/vector_float3.hpp"
#include "glm/ext/vector_float4.hpp"
#include "glm/ext/vector_int2.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstring>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace Hellfire::Engine::Graphics::CommandListTests
{
constexpr BufferHandle BUFFER{1, 1};
constexpr BufferHandle OTHER_BUFFER{2, 1};
constexpr TextureHandle TEXTURE{3, 1};
constexpr TextureHandle OTHER_TEXTURE{4, 1};
constexpr TextureHandle DEPTH_TEXTURE{5, 1};
constexpr GraphicsPipelineHandle PIPELINE{6, 1};

constexpr ColorAttachment COLOR{TEXTURE, LoadAction::CLEAR, StoreAction::STORE, glm::vec4(0.0f)};
constexpr ColorAttachment OTHER_COLOR{OTHER_TEXTURE, LoadAction::LOAD, StoreAction::STORE, glm::vec4(0.0f)};
constexpr DepthAttachment DEPTH{DEPTH_TEXTURE, LoadAction::CLEAR, StoreAction::DONT_CARE};

constexpr std::array BYTES{std::byte{1}, std::byte{2}, std::byte{3}, std::byte{4}, std::byte{5}};

class Recording final : public StaticOnly
{
public:
    static void begin(CommandList& list)
    {
        list.beginRendering(std::array{COLOR}, std::nullopt);
    }

    template<typename Command>
    [[nodiscard]] static Command last(const CommandList& list)
    {
        REQUIRE_FALSE(list.commands().empty());
        REQUIRE(std::holds_alternative<Command>(list.commands().back()));

        return std::get<Command>(list.commands().back());
    }

    [[nodiscard]] static bool contains(std::span<const std::byte> bytes, std::size_t firstByte, std::span<const std::byte> expected)
    {
        return firstByte + expected.size() <= bytes.size() && std::ranges::equal(bytes.subspan(firstByte, expected.size()), expected);
    }
};

TEST_CASE("A new command list is empty", "[CommandList]")
{
    const CommandList list;

    CHECK(list.commands().empty());
    CHECK(list.colorAttachments().empty());
    CHECK(list.uniformBytes().empty());
    CHECK(list.uploadBytes().empty());
    CHECK(list.debugNames().empty());
}

TEST_CASE("beginRendering keeps the attachments of every rendering", "[CommandList]")
{
    CommandList list;

    list.beginRendering(std::array{COLOR, OTHER_COLOR}, DEPTH);
    const auto first = Recording::last<Commands::BeginRendering>(list);
    list.endRendering();

    list.beginRendering(std::array{OTHER_COLOR}, std::nullopt);
    const auto second = Recording::last<Commands::BeginRendering>(list);

    REQUIRE(list.colorAttachments().size() == 3);
    CHECK(list.colorAttachments()[0].texture() == TEXTURE);
    CHECK(list.colorAttachments()[1].texture() == OTHER_TEXTURE);
    CHECK(list.colorAttachments()[2].texture() == OTHER_TEXTURE);

    CHECK(first.firstColor() == 0);
    CHECK(first.colorCount() == 2);
    REQUIRE(first.depth().has_value());
    CHECK(first.depth()->texture() == DEPTH_TEXTURE);

    CHECK(second.firstColor() == 2);
    CHECK(second.colorCount() == 1);
    CHECK_FALSE(second.depth().has_value());
}

TEST_CASE("Rendering with only a depth attachment is allowed", "[CommandList]")
{
    CommandList list;
    list.beginRendering({}, DEPTH);

    const auto command = Recording::last<Commands::BeginRendering>(list);
    CHECK(command.colorCount() == 0);
    CHECK(command.depth().has_value());
}

TEST_CASE("Rendering without attachments does not begin", "[CommandList]")
{
    CommandList list;
    list.beginRendering({}, std::nullopt);
    list.endRendering();

    CHECK(list.commands().empty());
}

TEST_CASE("Rendering cannot begin inside another rendering", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.beginRendering(std::array{OTHER_COLOR}, DEPTH);

    CHECK(list.commands().size() == 1);
    CHECK(list.colorAttachments().size() == 1);
}

TEST_CASE("endRendering ends only a rendering that has begun", "[CommandList]")
{
    CommandList list;
    list.endRendering();
    CHECK(list.commands().empty());

    Recording::begin(list);
    list.endRendering();
    CHECK(list.commands().size() == 2);
    static_cast<void>(Recording::last<Commands::EndRendering>(list));

    list.endRendering();
    CHECK(list.commands().size() == 2);
}

TEST_CASE("Barriers keep the resource and both states", "[CommandList]")
{
    CommandList list;

    list.textureBarrier(TEXTURE, TextureState::COPY_TARGET, TextureState::SHADER_READ);
    const auto textureBarrier = Recording::last<Commands::TextureBarrier>(list);
    CHECK(textureBarrier.texture() == TEXTURE);
    CHECK(textureBarrier.before() == TextureState::COPY_TARGET);
    CHECK(textureBarrier.after() == TextureState::SHADER_READ);

    list.bufferBarrier(BUFFER, BufferState::COPY_TARGET, BufferState::VERTEX_READ);
    const auto bufferBarrier = Recording::last<Commands::BufferBarrier>(list);
    CHECK(bufferBarrier.buffer() == BUFFER);
    CHECK(bufferBarrier.before() == BufferState::COPY_TARGET);
    CHECK(bufferBarrier.after() == BufferState::VERTEX_READ);
}

TEST_CASE("The state of a rendering keeps its values", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);

    list.setViewport(glm::ivec2(1, 2), glm::ivec2(3, 4));
    const auto viewport = Recording::last<Commands::SetViewport>(list);
    CHECK(viewport.position() == glm::ivec2(1, 2));
    CHECK(viewport.size() == glm::ivec2(3, 4));

    list.setScissor(glm::ivec2(5, 6), glm::ivec2(7, 8));
    const auto scissor = Recording::last<Commands::SetScissor>(list);
    CHECK(scissor.position() == glm::ivec2(5, 6));
    CHECK(scissor.size() == glm::ivec2(7, 8));

    list.setPipeline(PIPELINE);
    CHECK(Recording::last<Commands::SetPipeline>(list).pipeline() == PIPELINE);

    list.setVertexBuffer(BUFFER);
    CHECK(Recording::last<Commands::SetVertexBuffer>(list).buffer() == BUFFER);

    list.setIndexBuffer(OTHER_BUFFER, IndexFormat::UINT32);
    const auto indexBuffer = Recording::last<Commands::SetIndexBuffer>(list);
    CHECK(indexBuffer.buffer() == OTHER_BUFFER);
    CHECK(indexBuffer.format() == IndexFormat::UINT32);

    list.setTexture(9, TEXTURE);
    const auto texture = Recording::last<Commands::SetTexture>(list);
    CHECK(texture.binding() == 9);
    CHECK(texture.texture() == TEXTURE);
}

TEST_CASE("Nothing can be set or drawn outside of rendering", "[CommandList]")
{
    CommandList list;

    list.setViewport(glm::ivec2(0), glm::ivec2(1));
    list.setScissor(glm::ivec2(0), glm::ivec2(1));
    list.setPipeline(PIPELINE);
    list.setVertexBuffer(BUFFER);
    list.setIndexBuffer(BUFFER, IndexFormat::UINT16);
    list.setTexture(0, TEXTURE);
    list.setUniform(0, 1.0f);
    list.draw(3);
    list.drawIndexed(3, 0, 0);

    CHECK(list.commands().empty());
    CHECK(list.uniformBytes().empty());
}

TEST_CASE("Nothing can be drawn after rendering has ended", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setPipeline(PIPELINE);
    list.setIndexBuffer(BUFFER, IndexFormat::UINT16);
    list.endRendering();

    list.draw(3);
    list.drawIndexed(3, 0, 0);

    CHECK(list.commands().size() == 4);
}

TEST_CASE("Resources cannot be changed during rendering", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);

    list.textureBarrier(TEXTURE, TextureState::COLOR_TARGET, TextureState::SHADER_READ);
    list.bufferBarrier(BUFFER, BufferState::COPY_TARGET, BufferState::VERTEX_READ);
    list.uploadBuffer(BUFFER, 0, BYTES);
    list.uploadTexture(TEXTURE, 0, BYTES);
    list.copyBuffer(BUFFER, OTHER_BUFFER, 4);

    CHECK(list.commands().size() == 1);
    CHECK(list.uploadBytes().empty());
}

TEST_CASE("Every uniform starts at a multiple of the uniform alignment", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);

    list.setUniformFromBytes(1, BYTES);
    const auto first = Recording::last<Commands::SetUniform>(list);
    CHECK(first.binding() == 1);
    CHECK(first.firstByte() == 0);
    CHECK(first.size() == BYTES.size());

    list.setUniformFromBytes(2, std::span{BYTES}.first(3));
    const auto second = Recording::last<Commands::SetUniform>(list);
    CHECK(second.binding() == 2);
    CHECK(second.firstByte() == CommandList::UNIFORM_ALIGNMENT);
    CHECK(second.size() == 3);

    CHECK(Recording::contains(list.uniformBytes(), first.firstByte(), BYTES));
    CHECK(Recording::contains(list.uniformBytes(), second.firstByte(), std::span{BYTES}.first(3)));
}

TEST_CASE("setUniform packs its values by the std140 rules", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setUniform(3, glm::mat4(2.0f), glm::vec3(4.0f, 5.0f, 6.0f), 7.0f);

    const auto command = Recording::last<Commands::SetUniform>(list);
    CHECK(command.binding() == 3);
    CHECK(command.size() == 80);
    CHECK(Recording::contains(list.uniformBytes(), command.firstByte(), Std140::pack(glm::mat4(2.0f), glm::vec3(4.0f, 5.0f, 6.0f), 7.0f)));
}

TEST_CASE("A uniform is neither empty nor larger than the maximum", "[CommandList]")
{
    const std::vector<std::byte> bytes(CommandList::MAXIMUM_UNIFORM_SIZE + 1);

    CommandList list;
    Recording::begin(list);

    list.setUniformFromBytes(0, {});
    list.setUniformFromBytes(0, bytes);
    CHECK(list.commands().size() == 1);
    CHECK(list.uniformBytes().empty());

    list.setUniformFromBytes(0, std::span{bytes}.first(CommandList::MAXIMUM_UNIFORM_SIZE));
    CHECK(Recording::last<Commands::SetUniform>(list).size() == CommandList::MAXIMUM_UNIFORM_SIZE);
}

TEST_CASE("Draws keep their ranges", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setPipeline(PIPELINE);

    list.draw(3);
    CHECK(Recording::last<Commands::Draw>(list).vertexCount() == 3);

    list.setIndexBuffer(BUFFER, IndexFormat::UINT16);
    list.drawIndexed(36, 6, 2);
    const auto command = Recording::last<Commands::DrawIndexed>(list);
    CHECK(command.indexCount() == 36);
    CHECK(command.firstIndex() == 6);
    CHECK(command.firstVertex() == 2);
}

TEST_CASE("A draw needs a pipeline", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setIndexBuffer(BUFFER, IndexFormat::UINT16);

    list.draw(3);
    list.drawIndexed(3, 0, 0);

    CHECK(list.commands().size() == 2);
}

TEST_CASE("An indexed draw needs an index buffer", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setPipeline(PIPELINE);

    list.drawIndexed(3, 0, 0);

    CHECK(list.commands().size() == 2);
}

TEST_CASE("Every rendering starts without a pipeline and an index buffer", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);
    list.setPipeline(PIPELINE);
    list.setIndexBuffer(BUFFER, IndexFormat::UINT16);
    list.endRendering();

    Recording::begin(list);
    const std::size_t commandCount = list.commands().size();

    list.draw(3);
    CHECK(list.commands().size() == commandCount);

    list.setPipeline(PIPELINE);
    list.drawIndexed(3, 0, 0);
    CHECK(list.commands().size() == commandCount + 1);
}

TEST_CASE("Uploads keep their bytes at aligned positions", "[CommandList]")
{
    CommandList list;

    list.uploadBuffer(BUFFER, 7, BYTES);
    const auto first = Recording::last<Commands::UploadBuffer>(list);
    CHECK(first.buffer() == BUFFER);
    CHECK(first.offset() == 7);
    CHECK(first.firstByte() == 0);
    CHECK(first.size() == BYTES.size());

    list.uploadTexture(TEXTURE, 2, BYTES);
    const auto texture = Recording::last<Commands::UploadTexture>(list);
    CHECK(texture.texture() == TEXTURE);
    CHECK(texture.level() == 2);
    CHECK(texture.firstByte() == 16);
    CHECK(texture.size() == BYTES.size());

    list.uploadBuffer(OTHER_BUFFER, 0, BYTES);
    const auto second = Recording::last<Commands::UploadBuffer>(list);
    CHECK(second.firstByte() == 24);

    CHECK(Recording::contains(list.uploadBytes(), first.firstByte(), BYTES));
    CHECK(Recording::contains(list.uploadBytes(), texture.firstByte(), BYTES));
    CHECK(Recording::contains(list.uploadBytes(), second.firstByte(), BYTES));
}

TEST_CASE("Empty uploads are not recorded", "[CommandList]")
{
    CommandList list;

    list.uploadBuffer(BUFFER, 0, {});
    list.uploadTexture(TEXTURE, 0, {});

    CHECK(list.commands().empty());
}

TEST_CASE("copyBuffer copies a range that is not empty to another buffer", "[CommandList]")
{
    CommandList list;

    list.copyBuffer(BUFFER, BUFFER, 4);
    list.copyBuffer(BUFFER, OTHER_BUFFER, 0);
    CHECK(list.commands().empty());

    list.copyBuffer(BUFFER, OTHER_BUFFER, 4);
    const auto command = Recording::last<Commands::CopyBuffer>(list);
    CHECK(command.source() == BUFFER);
    CHECK(command.target() == OTHER_BUFFER);
    CHECK(command.size() == 4);
}

TEST_CASE("The name of a debug group outlives the string it was made from", "[CommandList]")
{
    CommandList list;

    std::string name = "Shadow cascade number 0";
    list.pushDebugGroup(name);
    const auto first = Recording::last<Commands::PushDebugGroup>(list);
    std::ranges::fill(name, '?');

    list.pushDebugGroup(std::string_view{"Opaque objects"}.substr(0, 6));
    const auto second = Recording::last<Commands::PushDebugGroup>(list);

    REQUIRE_FALSE(list.debugNames().empty());
    REQUIRE(list.debugNames().back() == '\0');
    REQUIRE(second.firstCharacter() < list.debugNames().size());
    CHECK(std::strcmp(list.debugNames().data() + first.firstCharacter(), "Shadow cascade number 0") == 0);
    CHECK(std::strcmp(list.debugNames().data() + second.firstCharacter(), "Opaque") == 0);
}

TEST_CASE("Every pop of a debug group needs its own push", "[CommandList]")
{
    CommandList list;
    list.popDebugGroup();
    CHECK(list.commands().empty());

    list.pushDebugGroup("Frame");
    list.pushDebugGroup("Shadows");
    list.popDebugGroup();
    list.popDebugGroup();
    CHECK(list.commands().size() == 4);
    static_cast<void>(Recording::last<Commands::PopDebugGroup>(list));

    list.popDebugGroup();
    CHECK(list.commands().size() == 4);
}

TEST_CASE("Debug groups are allowed during rendering", "[CommandList]")
{
    CommandList list;
    Recording::begin(list);

    list.pushDebugGroup("Opaque");
    list.popDebugGroup();

    CHECK(list.commands().size() == 3);
}

TEST_CASE("reset removes everything that was recorded", "[CommandList]")
{
    CommandList list;
    list.uploadBuffer(BUFFER, 0, BYTES);
    list.pushDebugGroup("Frame");
    Recording::begin(list);
    list.setUniform(0, 1.0f);

    list.reset();

    CHECK(list.commands().empty());
    CHECK(list.colorAttachments().empty());
    CHECK(list.uniformBytes().empty());
    CHECK(list.uploadBytes().empty());
    CHECK(list.debugNames().empty());
}

TEST_CASE("reset forgets an open rendering and an open debug group", "[CommandList]")
{
    CommandList list;
    list.pushDebugGroup("Frame");
    Recording::begin(list);

    list.reset();
    list.popDebugGroup();
    list.endRendering();
    CHECK(list.commands().empty());

    Recording::begin(list);
    CHECK(Recording::last<Commands::BeginRendering>(list).firstColor() == 0);
}

TEST_CASE("A command list is complete while no rendering is open", "[CommandList]")
{
    CommandList list;
    CHECK(list.isComplete());

    Recording::begin(list);
    CHECK_FALSE(list.isComplete());

    list.endRendering();
    CHECK(list.isComplete());
}

TEST_CASE("A command list is complete while no debug group is open", "[CommandList]")
{
    CommandList list;

    list.pushDebugGroup("Frame");
    list.pushDebugGroup("Shadows");
    CHECK_FALSE(list.isComplete());

    list.popDebugGroup();
    CHECK_FALSE(list.isComplete());

    list.popDebugGroup();
    CHECK(list.isComplete());
}

TEST_CASE("reset makes an open command list complete", "[CommandList]")
{
    CommandList list;
    list.pushDebugGroup("Frame");
    Recording::begin(list);

    list.reset();

    CHECK(list.isComplete());
}
} // namespace Hellfire::Engine::Graphics::CommandListTests
