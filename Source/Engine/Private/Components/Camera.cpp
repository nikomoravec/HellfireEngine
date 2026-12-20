#include "Components/Camera.hpp"
#include "Components/GlobalTransform.hpp"

#include "Assertion.hpp"

#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/trigonometric.hpp"

#include <cmath>

namespace Hellfire::Engine::Components
{
glm::dmat4 Camera::view(const GlobalTransform& transform) noexcept
{
    return viewRotation(transform) * glm::translate(glm::dmat4{1.0}, -transform.position());
}

glm::dmat4 Camera::viewRotation(const GlobalTransform& transform) noexcept
{
    constexpr glm::dmat4 ENGINE_TO_VIEW_BASIS{
        0.0, 0.0, 1.0, 0.0,
        1.0, 0.0, 0.0, 0.0,
        0.0, 1.0, 0.0, 0.0,
        0.0, 0.0, 0.0, 1.0};

    return ENGINE_TO_VIEW_BASIS * glm::mat4_cast(glm::conjugate(transform.rotation()));
}

glm::dmat4 Camera::projection(double aspectRatio) const noexcept
{
    HELLFIRE_VERIFY_RETURN_VALUE(m_fov > 0.0 && m_fov < 180.0, glm::dmat4{1.0}, "Field of view {} is outside (0, 180) degrees", m_fov);
    HELLFIRE_VERIFY_RETURN_VALUE(m_nearPlane > 0.0, glm::dmat4{1.0}, "Near plane {} must be positive", m_nearPlane);
    HELLFIRE_VERIFY_RETURN_VALUE(m_farPlane > m_nearPlane && std::isfinite(m_farPlane), glm::dmat4{1.0}, "Far plane {} must be finite and beyond the near plane {}", m_farPlane, m_nearPlane);
    HELLFIRE_VERIFY_RETURN_VALUE(aspectRatio > 0.0 && std::isfinite(aspectRatio), glm::dmat4{1.0}, "Aspect ratio {} must be positive and finite", aspectRatio);

    const double t = std::tan(glm::radians(m_fov) * 0.5);
    const double depthRange = m_farPlane - m_nearPlane;

    return {
        1.0 / t, 0.0, 0.0, 0.0,
        0.0, aspectRatio / t, 0.0, 0.0,
        0.0, 0.0, -m_nearPlane / depthRange, 1.0,
        0.0, 0.0, m_nearPlane * m_farPlane / depthRange, 0.0};
}
} // namespace Hellfire::Engine::Components
