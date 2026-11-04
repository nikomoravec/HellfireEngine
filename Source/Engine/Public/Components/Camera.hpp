#pragma once

#include "Units.hpp"

#include "glm/ext/matrix_double4x4.hpp"

namespace Hellfire::Engine::Components
{
class GlobalTransform;

class Camera final
{
public:
    constexpr Camera(double fov, double nearPlane, double farPlane) noexcept
        : m_fov(fov)
        , m_nearPlane(nearPlane)
        , m_farPlane(farPlane)
    {
    }

    constexpr Camera() noexcept
        : Camera(90.0, HF_UNIT(0.02), HF_UNIT(100000.0))
    {
    }

    // World space -> view space (+X right, +Y up, +Z forward), the basis projection() expects
    [[nodiscard]] static glm::dmat4 view(const GlobalTransform& transform) noexcept;
    [[nodiscard]] static glm::dmat4 viewRotation(const GlobalTransform& transform) noexcept;

    [[nodiscard]] glm::dmat4 projection(double aspectRatio) const noexcept;

    [[nodiscard]] constexpr double& fov() noexcept
    {
        return m_fov;
    }

    [[nodiscard]] constexpr double fov() const noexcept
    {
        return m_fov;
    }

    [[nodiscard]] constexpr double& nearPlane() noexcept
    {
        return m_nearPlane;
    }

    [[nodiscard]] constexpr double nearPlane() const noexcept
    {
        return m_nearPlane;
    }

    [[nodiscard]] constexpr double& farPlane() noexcept
    {
        return m_farPlane;
    }

    [[nodiscard]] constexpr double farPlane() const noexcept
    {
        return m_farPlane;
    }

    constexpr bool operator==(const Camera& other) const noexcept = default;

private:
    double m_fov;
    double m_nearPlane;
    double m_farPlane;
};
} // namespace Hellfire::Engine::Components
