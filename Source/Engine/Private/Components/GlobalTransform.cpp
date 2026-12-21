#include "Components/GlobalTransform.hpp"

#include "Components/Transform.hpp"

#include "Assertion.hpp"

#include "glm/ext/matrix_double3x3.hpp"
#include "glm/geometric.hpp"
#include "glm/gtc/quaternion.hpp"

namespace Hellfire::Engine::Components
{
glm::dquat GlobalTransform::rotation() const noexcept
{
    return glm::normalize(glm::quat_cast(orientation()));
}

glm::dvec3 GlobalTransform::forward() const noexcept
{
    const glm::dvec3 axisX{m_matrix[0]};
    const double axisXLength = glm::length(axisX);
    HELLFIRE_VERIFY_RETURN_VALUE(axisXLength > Transform::MINIMUM_AXIS_LENGTH, Transform::WORLD_FORWARD, "Matrix has a degenerate X axis, length {}", axisXLength);

    return axisX / axisXLength;
}

glm::dmat3 GlobalTransform::orientation() const noexcept
{
    const glm::dvec3 axisX{m_matrix[0]};
    const double axisXLength = glm::length(axisX);
    HELLFIRE_VERIFY_RETURN_VALUE(axisXLength > Transform::MINIMUM_AXIS_LENGTH, glm::dmat3{1.0}, "Matrix has a degenerate X axis, length {}", axisXLength);
    const glm::dvec3 forward = axisX / axisXLength;

    const glm::dvec3 axisZ{m_matrix[2]};
    const glm::dvec3 upDirection = axisZ - glm::dot(axisZ, forward) * forward;
    const double upLength = glm::length(upDirection);

    HELLFIRE_VERIFY_RETURN_VALUE(upLength > Transform::MINIMUM_AXIS_LENGTH, glm::dmat3{1.0}, "Matrix has a degenerate Z axis, length {}", upLength);
    const glm::dvec3 up = upDirection / upLength;

    // Right is rebuilt rather than read, so a reflection never flips forward or up
    return glm::dmat3{forward, glm::cross(up, forward), up};
}
} // namespace Hellfire::Engine::Components
