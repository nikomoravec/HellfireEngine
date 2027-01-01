#pragma once

#include "Graphics/TextureFormat.hpp"

#include "NoCopyNoMove.hpp"
#include "ResourceHandle.hpp"

#include "glm/ext/vector_int2.hpp"

namespace Hellfire::Engine::Graphics
{
class Swapchain : public NoCopyNoMove
{
public:
    virtual ~Swapchain();

    [[nodiscard]] virtual TextureHandle acquire() noexcept = 0;
    virtual void present() noexcept = 0;

    [[nodiscard]] virtual TextureFormat format() const noexcept = 0;
    [[nodiscard]] virtual glm::ivec2 size() const noexcept = 0;
};
} // namespace Hellfire::Engine::Graphics
