#pragma once

#include "SystemUpdatePhase.hpp"
#include "VersionedComponent.hpp"

#include "glm/ext/matrix_double3x3.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/quaternion_double.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_double4.hpp"

#include <algorithm>
#include <cstdint>

namespace Hellfire::Engine
{
class Scene;

template<SystemUpdatePhase Phase>
class TransformPropagationSystem;

namespace Components
{
// World-space matrix composed from the entity's Transform and those of its ancestors
class GlobalTransform final
{
    friend Scene;

    template<SystemUpdatePhase Phase>
    friend class ::Hellfire::Engine::TransformPropagationSystem;

public:
    constexpr GlobalTransform() noexcept
        : m_matrix(1.0)
        , m_sourceVersion(0)
        , m_version(0)
    {
    }

    constexpr explicit GlobalTransform(const glm::dmat4& matrix) noexcept
        : m_matrix(matrix)
        , m_sourceVersion(0)
        , m_version(0)
    {
    }

    constexpr GlobalTransform(const GlobalTransform& other) noexcept = default;
    constexpr GlobalTransform(GlobalTransform&& other) noexcept = default;

    constexpr GlobalTransform& operator=(const GlobalTransform& other) noexcept
    {
        m_matrix = other.m_matrix;
        m_sourceVersion = other.m_sourceVersion;
        m_version = std::max(m_version, other.m_version) + 1;

        return *this;
    }

    constexpr GlobalTransform& operator=(GlobalTransform&& other) noexcept
    {
        return *this = other;
    }

    [[nodiscard]] constexpr const glm::dmat4& matrix() const noexcept
    {
        return m_matrix;
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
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

    constexpr bool operator==(const GlobalTransform& other) const noexcept
    {
        return m_matrix == other.m_matrix;
    }

private:
    // Columns are forward, right, up
    [[nodiscard]] glm::dmat3 orientation() const noexcept;

    glm::dmat4 m_matrix;
    uint32_t m_sourceVersion; // version of the Transform the matrix was composed from
    uint32_t m_version;
};

static_assert(VersionedComponent<GlobalTransform>);
} // namespace Components
} // namespace Hellfire::Engine
