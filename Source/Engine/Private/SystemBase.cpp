#include "SystemBase.hpp"
#include "Assertion.hpp"

namespace Hellfire::Engine
{
SystemBase::SystemBase(entt::id_type type, SystemUpdatePhase phase) noexcept
    : m_scene(nullptr)
    , m_type(type)
    , m_phase(phase)
{
}

SystemBase::~SystemBase() = default;

SystemUpdatePhase SystemBase::phase() const noexcept
{
    return m_phase;
}

void SystemBase::tick(const Time& time, const Input& input, CommandBuffer& commands) noexcept
{
    tickRange(time, input, commands, 0, workSize());
}

uint32_t SystemBase::workSize() const noexcept
{
    return 1;
}

uint32_t SystemBase::minimumRangeSize() const noexcept
{
    return 1;
}

void SystemBase::tickRange(const Time& time, const Input& input, CommandBuffer& commands, uint32_t first, uint32_t last) noexcept
{
    HELLFIRE_VERIFY_RETURN_VOID(first == 0 && last == workSize(), "Range [{}, {}) is not the whole work of system {}", first, last, type());
    tick(time, input, commands);
}

entt::id_type SystemBase::type() const noexcept
{
    return m_type;
}

const Scene& SystemBase::scene() const noexcept
{
    return *m_scene;
}
} // namespace Hellfire::Engine
