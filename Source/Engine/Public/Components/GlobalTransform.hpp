#pragma once

#include "glm/ext/matrix_double3x3.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/quaternion_double.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_double4.hpp"

namespace Hellfire::Engine::Components
{
// World-space matrix composed from the entity's Transform and those of its ancestors
class GlobalTransform final
{
public:
    constexpr explicit GlobalTransform(const glm::dmat4& matrix) noexcept
        : m_matrix(matrix)
    {
    }

    [[nodiscard]] constexpr const glm::dmat4& matrix() const noexcept
    {
        return m_matrix;
    }

    [[nodiscard]] constexpr glm::dvec3 position() const noexcept
    {
        return glm::dvec3{m_matrix[3]};
    }

    [[nodiscard]] glm::dquat rotation() const noexcept;
    [[nodiscard]] glm::dvec3 forward() const noexcept;

    [[nodiscard]] constexpr glm::dmat4 modelRelativeTo(const glm::dvec3& origin) const noexcept
    {
        glm::dmat4 model = m_matrix;
        model[3] -= glm::dvec4{origin, 0.0};

        return model;
    }

    constexpr bool operator==(const GlobalTransform& other) const noexcept = default;

private:
    // Columns are forward, right, up
    [[nodiscard]] glm::dmat3 orientation() const noexcept;

    glm::dmat4 m_matrix;
};
} // namespace Hellfire::Engine::Components
