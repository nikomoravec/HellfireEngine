#pragma once

#include "Assertion.hpp"
#include "NoCopyNoMove.hpp"
#include "ResourceHandle.hpp"

#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace Hellfire::Engine
{
template<ResourceHandleType HandleType, typename ResourceType>
class ResourceTable final : public NoCopyNoMove
{
public:
    ResourceTable() noexcept
        : m_slots()
        , m_freeSlots()
    {
    }

    [[nodiscard]] HandleType add(ResourceType resource) noexcept
    {
        if (m_freeSlots.empty())
        {
            m_slots.emplace_back(std::move(resource), FIRST_GENERATION);
            return HandleType{static_cast<uint32_t>(m_slots.size() - 1), FIRST_GENERATION};
        }

        const uint32_t index = m_freeSlots.back();
        m_freeSlots.pop_back();

        Slot& slot = m_slots[index];
        slot.setResource(std::move(resource));

        return HandleType{index, slot.generation()};
    }

    [[nodiscard]] std::optional<ResourceType> extract(HandleType handle) noexcept
    {
        HELLFIRE_VERIFY_RETURN_VALUE(isValid(handle), std::nullopt, "Cannot extract a resource that no longer exists");

        Slot& slot = m_slots[handle.index()];
        std::optional<ResourceType> resource = slot.extract();

        if (slot.generation() != 0)
        {
            m_freeSlots.push_back(handle.index());
        }

        return resource;
    }

    [[nodiscard]] ResourceType* get(HandleType handle) noexcept
    {
        if (!isValid(handle))
        {
            return nullptr;
        }

        return &m_slots[handle.index()].resource();
    }

    [[nodiscard]] const ResourceType* get(HandleType handle) const noexcept
    {
        if (!isValid(handle))
        {
            return nullptr;
        }

        return &m_slots[handle.index()].resource();
    }

    [[nodiscard]] bool isValid(HandleType handle) const noexcept
    {
        return handle.index() < m_slots.size() && m_slots[handle.index()].holds(handle.generation());
    }

private:
    static constexpr uint32_t FIRST_GENERATION = 1;

    class Slot final
    {
    public:
        Slot(ResourceType resource, uint32_t generation) noexcept
            : m_resource(std::move(resource))
            , m_generation(generation)
        {
        }

        void setResource(ResourceType resource) noexcept
        {
            m_resource.emplace(std::move(resource));
        }

        [[nodiscard]] std::optional<ResourceType> extract() noexcept
        {
            ++m_generation;
            return std::exchange(m_resource, std::nullopt);
        }

        [[nodiscard]] bool holds(uint32_t generation) const noexcept
        {
            return m_resource.has_value() && m_generation == generation;
        }

        [[nodiscard]] ResourceType& resource() noexcept
        {
            return *m_resource;
        }

        [[nodiscard]] const ResourceType& resource() const noexcept
        {
            return *m_resource;
        }

        [[nodiscard]] uint32_t generation() const noexcept
        {
            return m_generation;
        }

    private:
        std::optional<ResourceType> m_resource;
        uint32_t m_generation;
    };

private:
    std::vector<Slot> m_slots;
    std::vector<uint32_t> m_freeSlots;
};
} // namespace Hellfire::Engine
