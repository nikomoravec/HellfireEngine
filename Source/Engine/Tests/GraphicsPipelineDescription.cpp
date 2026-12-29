#include "Graphics/GraphicsPipelineDescription.hpp"
#include "Graphics/BlendMode.hpp"
#include "Graphics/ColorTarget.hpp"
#include "Graphics/CullMode.hpp"
#include "Graphics/DepthFunction.hpp"
#include "Graphics/DepthTarget.hpp"
#include "Graphics/PrimitiveTopology.hpp"
#include "Graphics/TextureFormat.hpp"
#include "Graphics/VertexAttribute.hpp"
#include "Graphics/VertexFormat.hpp"
#include "Graphics/VertexLayout.hpp"
#include "ResourceHandle.hpp"

#include "catch2/catch_test_macros.hpp"

#include <optional>

namespace Hellfire::Engine::Graphics::GraphicsPipelineDescriptionTests
{
using Semantic = VertexAttribute::Semantic;

constexpr ShaderHandle SHADER{3, 1};
constexpr VertexAttribute POSITION{Semantic::POSITION, VertexFormat::FLOAT3, 0};
constexpr VertexAttribute TEXTURE_COORDINATES{Semantic::TEXCOORD_0, VertexFormat::FLOAT2, 12};
constexpr ColorTarget SCENE_COLOR{TextureFormat::RGBA16F, BlendMode::ALPHA};
constexpr ColorTarget ENTITY_ID{TextureFormat::R32UI, BlendMode::NONE};
constexpr DepthTarget SCENE_DEPTH{TextureFormat::DEPTH32F, DepthFunction::GREATER, true};

TEST_CASE("A description keeps the values it was created with", "[GraphicsPipelineDescription]")
{
    const VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};
    const GraphicsPipelineDescription description{SHADER, layout, PrimitiveTopology::LINE_LIST, CullMode::FRONT, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH};

    CHECK(description.shader() == SHADER);
    CHECK(description.vertexLayout() == layout);
    CHECK(description.primitiveTopology() == PrimitiveTopology::LINE_LIST);
    CHECK(description.cullMode() == CullMode::FRONT);

    REQUIRE(description.colorTargets().size() == 2);
    CHECK(description.colorTargets()[0].format() == TextureFormat::RGBA16F);
    CHECK(description.colorTargets()[0].blendMode() == BlendMode::ALPHA);
    CHECK(description.colorTargets()[1].format() == TextureFormat::R32UI);
    CHECK(description.colorTargets()[1].blendMode() == BlendMode::NONE);

    REQUIRE(description.depthTarget().has_value());
    CHECK(description.depthTarget()->format() == TextureFormat::DEPTH32F);
    CHECK(description.depthTarget()->function() == DepthFunction::GREATER);
    CHECK(description.depthTarget()->isWritten());
}

TEST_CASE("A description does not follow later changes of the layout it was created from", "[GraphicsPipelineDescription]")
{
    VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};
    const GraphicsPipelineDescription description{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR}, SCENE_DEPTH};

    layout = VertexLayout{12, {POSITION}};

    CHECK(description.vertexLayout() == VertexLayout{20, {POSITION, TEXTURE_COORDINATES}});
}

TEST_CASE("Descriptions with the same content are equal", "[GraphicsPipelineDescription]")
{
    const GraphicsPipelineDescription description{SHADER, VertexLayout{20, {POSITION, TEXTURE_COORDINATES}}, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH};
    const GraphicsPipelineDescription sameDescription{SHADER, VertexLayout{20, {TEXTURE_COORDINATES, POSITION}}, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH};

    CHECK(description == sameDescription);
}

TEST_CASE("Descriptions that differ in one value are not equal", "[GraphicsPipelineDescription]")
{
    const VertexLayout layout{20, {POSITION, TEXTURE_COORDINATES}};
    const GraphicsPipelineDescription description{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH};

    SECTION("Shader")
    {
        CHECK(description != GraphicsPipelineDescription{ShaderHandle{4, 1}, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH});
        CHECK(description != GraphicsPipelineDescription{ShaderHandle{3, 2}, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH});
    }

    SECTION("Vertex layout")
    {
        CHECK(description != GraphicsPipelineDescription{SHADER, VertexLayout{20, {POSITION}}, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH});
    }

    SECTION("Primitive topology")
    {
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::LINE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH});
    }

    SECTION("Cull mode")
    {
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::NONE, {SCENE_COLOR, ENTITY_ID}, SCENE_DEPTH});
    }

    SECTION("Color targets")
    {
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR}, SCENE_DEPTH});
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {ENTITY_ID, SCENE_COLOR}, SCENE_DEPTH});
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {ColorTarget{TextureFormat::RGBA8, BlendMode::ALPHA}, ENTITY_ID}, SCENE_DEPTH});
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {ColorTarget{TextureFormat::RGBA16F, BlendMode::NONE}, ENTITY_ID}, SCENE_DEPTH});
    }

    SECTION("Depth target")
    {
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, std::nullopt});
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, DepthTarget{TextureFormat::DEPTH32F, DepthFunction::ALWAYS, true}});
        CHECK(description != GraphicsPipelineDescription{SHADER, layout, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {SCENE_COLOR, ENTITY_ID}, DepthTarget{TextureFormat::DEPTH32F, DepthFunction::GREATER, false}});
    }
}

TEST_CASE("A full screen pass has neither vertex attributes nor a depth target", "[GraphicsPipelineDescription]")
{
    const GraphicsPipelineDescription description{SHADER, VertexLayout{0, {}}, PrimitiveTopology::TRIANGLE_LIST, CullMode::NONE, {SCENE_COLOR}, std::nullopt};

    CHECK(description.vertexLayout().attributes().empty());
    CHECK(description.colorTargets().size() == 1);
    CHECK_FALSE(description.depthTarget().has_value());
}

TEST_CASE("A depth only pass has no color targets", "[GraphicsPipelineDescription]")
{
    const GraphicsPipelineDescription description{SHADER, VertexLayout{12, {POSITION}}, PrimitiveTopology::TRIANGLE_LIST, CullMode::BACK, {}, SCENE_DEPTH};

    CHECK(description.colorTargets().empty());
    CHECK(description.depthTarget() == SCENE_DEPTH);
}
} // namespace Hellfire::Engine::Graphics::GraphicsPipelineDescriptionTests
