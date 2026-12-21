#include "Components/Camera.hpp"
#include "Components/GlobalTransform.hpp"
#include "Components/Transform.hpp"
#include "Logger.hpp"
#include "Math/Rotator.hpp"
#include "StaticOnly.hpp"
#include "Units.hpp"

#include "catch2/catch_test_macros.hpp"
#include "catch2/generators/catch_generators.hpp"
#include "glm/ext/matrix_double4x4.hpp"
#include "glm/ext/vector_double3.hpp"
#include "glm/ext/vector_double4.hpp"
#include "glm/geometric.hpp"
#include "glm/trigonometric.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <string>
#include <vector>

namespace Hellfire::Engine::Components::CameraTests
{
constexpr double TOLERANCE = 1e-9;
constexpr glm::dvec3 POSITION{10.0, -20.0, 30.0};
constexpr glm::dvec3 SCALE{0.5, 2.0, 3.0};

class Projection final : public StaticOnly
{
public:
    static glm::dvec3 normalizedDeviceCoordinates(const glm::dmat4& viewProjection, const glm::dvec3& point)
    {
        const glm::dvec4 clip = viewProjection * glm::dvec4{point, 1.0};
        return glm::dvec3{clip} / clip.w;
    }
};

class RecordingOutput final : public LogOutput
{
public:
    explicit RecordingOutput(std::vector<std::string>& messages) noexcept
        : m_messages(messages)
    {
    }

    void write(const LogMessage& message) noexcept override
    {
        m_messages.emplace_back(message.text());
    }

private:
    std::vector<std::string>& m_messages;
};

class DefaultLoggerFixture
{
public:
    DefaultLoggerFixture()
        : m_messages()
        , m_logger()
    {
        m_logger.addOutput(std::make_unique<RecordingOutput>(m_messages));
        m_logger.makeDefault();
    }

protected:
    [[nodiscard]] bool wasLogged(const std::string& text) const noexcept
    {
        return std::ranges::any_of(m_messages, [&text](const std::string& message) { return message.find(text) != std::string::npos; });
    }

    std::vector<std::string> m_messages;
    Logger m_logger;
};

TEST_CASE("A default Camera has a 90 degree field of view, a 2 centimeter near plane and a 100 kilometer far plane", "[Camera]")
{
    const Camera camera{};

    CHECK(camera.fov() == 90.0);
    CHECK(camera.nearPlane() == HF_UNIT(0.02));
    CHECK(camera.farPlane() == HF_UNIT(100000.0));
}

TEST_CASE("A Camera built from values works in constant evaluation", "[Camera]")
{
    constexpr Camera camera{60.0, 0.5, 500.0};

    STATIC_CHECK(camera.fov() == 60.0);
    STATIC_CHECK(camera.nearPlane() == 0.5);
    STATIC_CHECK(camera.farPlane() == 500.0);
    STATIC_CHECK(camera == Camera{60.0, 0.5, 500.0});
    STATIC_CHECK(camera != Camera{});
}

TEST_CASE("Camera settings can be written through their accessors", "[Camera]")
{
    Camera camera{};

    camera.fov() = 60.0;
    camera.nearPlane() = 0.5;
    camera.farPlane() = 500.0;

    CHECK(camera == Camera{60.0, 0.5, 500.0});
}

TEST_CASE("Camera operator== compares every setting", "[Camera]")
{
    const Camera camera{60.0, 0.5, 500.0};

    CHECK(camera == Camera{60.0, 0.5, 500.0});
    CHECK(camera != Camera{61.0, 0.5, 500.0});
    CHECK(camera != Camera{60.0, 0.6, 500.0});
    CHECK(camera != Camera{60.0, 0.5, 501.0});
}

TEST_CASE("Engine forward, right and up land on depth, screen right and screen up", "[Camera]")
{
    // 90 degree horizontal field of view with a square aspect ratio, so the screen edges sit at 45 degrees
    const auto [point, expected] = GENERATE(table<glm::dvec3, glm::dvec3>({
        {glm::dvec3{10.0, 0.0, 0.0}, glm::dvec3{0.0, 0.0, 0.375}},
        {glm::dvec3{20.0, 0.0, 0.0}, glm::dvec3{0.0, 0.0, 0.0625}},
        {glm::dvec3{10.0, 10.0, 0.0}, glm::dvec3{1.0, 0.0, 0.375}},
        {glm::dvec3{10.0, -10.0, 0.0}, glm::dvec3{-1.0, 0.0, 0.375}},
        {glm::dvec3{10.0, 0.0, 10.0}, glm::dvec3{0.0, 1.0, 0.375}},
        {glm::dvec3{10.0, 0.0, -10.0}, glm::dvec3{0.0, -1.0, 0.375}},
    }));
    const Camera camera{90.0, 5.0, 25.0};

    const glm::dmat4 viewProjection = camera.projection(1.0) * Camera::view(GlobalTransform{glm::dmat4{1.0}});

    CHECK(glm::distance(Projection::normalizedDeviceCoordinates(viewProjection, point), expected) < TOLERANCE);
}

TEST_CASE("The field of view spans the screen width and the aspect ratio narrows the height", "[Camera]")
{
    const double fov = GENERATE(30.0, 60.0, 90.0, 120.0, 170.0);
    const double aspectRatio = GENERATE(0.5, 1.0, 16.0 / 9.0, 2.0);
    const double halfWidth = 10.0 * std::tan(glm::radians(fov) * 0.5);
    const double halfHeight = halfWidth / aspectRatio;

    const glm::dmat4 viewProjection = Camera{fov, 5.0, 25.0}.projection(aspectRatio) * Camera::view(GlobalTransform{glm::dmat4{1.0}});

    CHECK(glm::distance(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{10.0, halfWidth, 0.0}), glm::dvec3{1.0, 0.0, 0.375}) < TOLERANCE);
    CHECK(glm::distance(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{10.0, 0.0, halfHeight}), glm::dvec3{0.0, 1.0, 0.375}) < TOLERANCE);
}

TEST_CASE("Depth is 1 on the near plane, 0 on the far plane and negative beyond it", "[Camera]")
{
    const double nearPlane = GENERATE(0.02, 1.0, 10.0);
    const double farPlaneInNearPlanes = GENERATE(2.0, 100.0, 10000.0);
    const double farPlane = nearPlane * farPlaneInNearPlanes;
    const double middle = (nearPlane + farPlane) * 0.5;
    const Camera camera{90.0, nearPlane, farPlane};

    const glm::dmat4 viewProjection = camera.projection(1.0) * Camera::view(GlobalTransform{glm::dmat4{1.0}});

    CHECK(std::abs(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{nearPlane, 0.0, 0.0}).z - 1.0) < TOLERANCE);
    CHECK(std::abs(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{middle, 0.0, 0.0}).z - nearPlane / (nearPlane + farPlane)) < TOLERANCE);
    CHECK(std::abs(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{farPlane, 0.0, 0.0}).z) < TOLERANCE);
    CHECK(Projection::normalizedDeviceCoordinates(viewProjection, glm::dvec3{farPlane * 2.0, 0.0, 0.0}).z < 0.0);
}

TEST_CASE("view follows the camera position and rotation and ignores its scale", "[Camera]")
{
    const Math::Rotator rotator = GENERATE(Math::Rotator{}, Math::Rotator{30.0, 40.0, 50.0}, Math::Rotator{-60.0, 170.0, -120.0}, Math::Rotator{90.0, 45.0, 0.0});
    const Transform transform{POSITION, rotator, SCALE};

    const glm::dmat4 view = Camera::view(GlobalTransform{transform.model()});

    CHECK(glm::distance(view * glm::dvec4{POSITION, 1.0}, glm::dvec4{0.0, 0.0, 0.0, 1.0}) < TOLERANCE);
    CHECK(glm::distance(view * glm::dvec4{POSITION + transform.forward() * 10.0, 1.0}, glm::dvec4{0.0, 0.0, 10.0, 1.0}) < TOLERANCE);
    CHECK(glm::distance(view * glm::dvec4{POSITION + transform.right() * 10.0, 1.0}, glm::dvec4{10.0, 0.0, 0.0, 1.0}) < TOLERANCE);
    CHECK(glm::distance(view * glm::dvec4{POSITION + transform.up() * 10.0, 1.0}, glm::dvec4{0.0, 10.0, 0.0, 1.0}) < TOLERANCE);
}

TEST_CASE("viewRotation is view for points already relative to the camera position", "[Camera]")
{
    const Math::Rotator rotator = GENERATE(Math::Rotator{}, Math::Rotator{30.0, 40.0, 50.0}, Math::Rotator{-60.0, 170.0, -120.0}, Math::Rotator{90.0, 45.0, 0.0});
    const glm::dvec3 point = GENERATE(glm::dvec3{0.0}, glm::dvec3{100.0, -50.0, 25.0});
    const GlobalTransform transform{Transform{POSITION, rotator, SCALE}.model()};

    const glm::dvec4 expected = Camera::view(transform) * glm::dvec4{point, 1.0};

    CHECK(glm::distance(Camera::viewRotation(transform) * glm::dvec4{point - POSITION, 1.0}, expected) < TOLERANCE);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "projection reports a field of view outside (0, 180) degrees and returns identity", "[Camera]")
{
    const double fov = GENERATE(-10.0, 0.0, 180.0, 200.0, std::numeric_limits<double>::quiet_NaN());
    const Camera camera{fov, 1.0, 1000.0};

    CHECK(camera.projection(1.0) == glm::dmat4{1.0});
    CHECK(m_messages.size() == 1u);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "projection reports a near plane that is not positive and returns identity", "[Camera]")
{
    const double nearPlane = GENERATE(-1.0, 0.0, std::numeric_limits<double>::quiet_NaN());
    const Camera camera{90.0, nearPlane, 1000.0};

    CHECK(camera.projection(1.0) == glm::dmat4{1.0});
    CHECK(m_messages.size() == 1u);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "projection reports a far plane that is not finite and beyond the near plane and returns identity", "[Camera]")
{
    const double farPlane = GENERATE(-1.0, 0.5, 1.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN());
    const Camera camera{90.0, 1.0, farPlane};

    CHECK(camera.projection(1.0) == glm::dmat4{1.0});
    CHECK(wasLogged("must be finite and beyond the near plane"));
}

TEST_CASE_METHOD(DefaultLoggerFixture, "projection reports an aspect ratio that is not positive and finite and returns identity", "[Camera]")
{
    const double aspectRatio = GENERATE(-1.0, 0.0, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN());
    const Camera camera{90.0, 1.0, 1000.0};

    CHECK(camera.projection(aspectRatio) == glm::dmat4{1.0});
    CHECK(m_messages.size() == 1u);
}

TEST_CASE_METHOD(DefaultLoggerFixture, "projection accepts settings just inside the valid range", "[Camera]")
{
    const auto [fov, nearPlane, aspectRatio] = GENERATE(table<double, double, double>({
        {0.001, 1e-6, 1e-6},
        {179.9, 1e-6, 1e6},
    }));
    const Camera camera{fov, nearPlane, 1000.0};

    const glm::dmat4 result = camera.projection(aspectRatio);

    CHECK(m_messages.empty());
    CHECK(result != glm::dmat4{1.0});
    CHECK(std::isfinite(result[0][0]));
    CHECK(std::isfinite(result[1][1]));
}
} // namespace Hellfire::Engine::Components::CameraTests
