#pragma once

#include "Math/Rotator.hpp"
#include "VersionedComponent.hpp"

#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/quaternion_double.hpp"
#include "glm/ext/vector_double3.hpp"

#include <algorithm>
#include <cstdint>
#include <expected>

namespace Hellfire::Engine::Components
{
class Transform final
{
public:
    static constexpr glm::dvec3 WORLD_FORWARD{1.0, 0.0, 0.0};
    static constexpr glm::dvec3 WORLD_RIGHT{0.0, 1.0, 0.0};
    static constexpr glm::dvec3 WORLD_UP{0.0, 0.0, 1.0};
    static constexpr double MINIMUM_AXIS_LENGTH = 1e-8;

    enum class Error : uint32_t
    {
        NOT_FINITE,
        DEGENERATE_AXIS
    };

    constexpr Transform() noexcept
        : m_position(0.0)
        , m_rotator()
        , m_scale(1.0)
        , m_version(0)
    {
    }

    constexpr Transform(const glm::dvec3& position, const Math::Rotator& rotator, const glm::dvec3& scale) noexcept
        : m_position(position)
        , m_rotator(rotator)
        , m_scale(scale)
        , m_version(0)
    {
    }

    constexpr Transform(const Transform& other) noexcept = default;
    constexpr Transform(Transform&& other) noexcept = default;

    constexpr Transform& operator=(const Transform& other) noexcept
    {
        m_position = other.m_position;
        m_rotator = other.m_rotator;
        m_scale = other.m_scale;
        m_version = std::max(m_version, other.m_version) + 1;

        return *this;
    }

    constexpr Transform& operator=(Transform&& other) noexcept
    {
        return *this = other;
    }

    [[nodiscard]] constexpr const glm::dvec3& position() const noexcept
    {
        return m_position;
    }

    constexpr void setPosition(const glm::dvec3& position) noexcept
    {
        m_position = position;
        m_version++;
    }

    [[nodiscard]] constexpr const Math::Rotator& rotator() const noexcept
    {
        return m_rotator;
    }

    constexpr void setRotator(const Math::Rotator& rotator) noexcept
    {
        m_rotator = rotator;
        m_version++;
    }

    [[nodiscard]] constexpr const glm::dvec3& scale() const noexcept
    {
        return m_scale;
    }

    constexpr void setScale(const glm::dvec3& scale) noexcept
    {
        m_scale = scale;
        m_version++;
    }

    [[nodiscard]] constexpr uint32_t version() const noexcept
    {
        return m_version;
    }

    [[nodiscard]] glm::dvec3 forward() const noexcept
    {
        return m_rotator.quaternion() * WORLD_FORWARD;
    }

    [[nodiscard]] glm::dvec3 right() const noexcept
    {
        return m_rotator.quaternion() * WORLD_RIGHT;
    }

    [[nodiscard]] glm::dvec3 up() const noexcept
    {
        return m_rotator.quaternion() * WORLD_UP;
    }

    [[nodiscard]] static std::expected<Transform, Error> fromMatrix(const glm::dmat4& matrix) noexcept;

    [[nodiscard]] glm::dmat4 model() const noexcept;

    constexpr bool operator==(const Transform& other) const noexcept
    {
        return m_position == other.m_position && m_rotator == other.m_rotator && m_scale == other.m_scale;
    }

private:
    glm::dvec3 m_position;
    Math::Rotator m_rotator;
    glm::dvec3 m_scale;
    uint32_t m_version;
};

static_assert(VersionedComponent<Transform>);
} // namespace Hellfire::Engine::Components
