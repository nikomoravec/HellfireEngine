#include "SystemBase.hpp"
#include "Assertion.hpp"

namespace Hellfire::Engine
{
SystemBase::SystemBase(Scene& scene, entt::id_type type) noexcept
    : m_scene(scene)
    , m_type(type)
{
}

SystemBase::~SystemBase() = default;

SystemUpdatePhase SystemBase::phase() const noexcept
{
    return SystemUpdatePhase::UPDATE;
}

uint32_t SystemBase::workSize() const noexcept
{
    return 1;
}

void SystemBase::tickRange(uint32_t first, uint32_t last) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(first == 0 && last == workSize(), "System {} overrides workSize but not tickRange", type());
    tick();
}

entt::id_type SystemBase::type() const noexcept
{
    return m_type;
}

const Scene& SystemBase::scene() const noexcept
{
    return m_scene;
}
} // namespace Hellfire::Engine
