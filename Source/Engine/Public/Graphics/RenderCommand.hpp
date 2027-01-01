#pragma once

#include "Graphics/Commands/BeginRendering.hpp"
#include "Graphics/Commands/BufferBarrier.hpp"
#include "Graphics/Commands/CopyBuffer.hpp"
#include "Graphics/Commands/Draw.hpp"
#include "Graphics/Commands/DrawIndexed.hpp"
#include "Graphics/Commands/EndRendering.hpp"
#include "Graphics/Commands/PopDebugGroup.hpp"
#include "Graphics/Commands/PushDebugGroup.hpp"
#include "Graphics/Commands/SetIndexBuffer.hpp"
#include "Graphics/Commands/SetPipeline.hpp"
#include "Graphics/Commands/SetScissor.hpp"
#include "Graphics/Commands/SetTexture.hpp"
#include "Graphics/Commands/SetUniform.hpp"
#include "Graphics/Commands/SetVertexBuffer.hpp"
#include "Graphics/Commands/SetViewport.hpp"
#include "Graphics/Commands/TextureBarrier.hpp"
#include "Graphics/Commands/UploadBuffer.hpp"
#include "Graphics/Commands/UploadTexture.hpp"

#include <type_traits>
#include <variant>

namespace Hellfire::Engine::Graphics
{
using RenderCommand = std::variant<Commands::BeginRendering,
                                   Commands::EndRendering,
                                   Commands::TextureBarrier,
                                   Commands::BufferBarrier,
                                   Commands::SetViewport,
                                   Commands::SetScissor,
                                   Commands::SetPipeline,
                                   Commands::SetVertexBuffer,
                                   Commands::SetIndexBuffer,
                                   Commands::SetTexture,
                                   Commands::SetUniform,
                                   Commands::Draw,
                                   Commands::DrawIndexed,
                                   Commands::UploadBuffer,
                                   Commands::UploadTexture,
                                   Commands::CopyBuffer,
                                   Commands::PushDebugGroup,
                                   Commands::PopDebugGroup>;

static_assert(std::is_trivially_copyable_v<RenderCommand>);
} // namespace Hellfire::Engine::Graphics
