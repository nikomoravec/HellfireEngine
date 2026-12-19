#include "SceneCommandBuffersExecutor.hpp"

#include <algorithm>
#include <utility>

namespace Hellfire::Engine
{
SceneCommandBuffersExecutor::SceneCommandBuffersExecutor() noexcept
    : m_buffers()
    , m_count(0)
    , m_order()
{
}

void SceneCommandBuffersExecutor::resize(uint32_t threadCount) noexcept
{
    if (m_count != threadCount)
    {
        m_buffers = std::make_unique<CommandBuffer[]>(threadCount);
        m_count = threadCount;
    }
}

std::span<CommandBuffer> SceneCommandBuffersExecutor::buffers() noexcept
{
    return {m_buffers.get(), m_count};
}

void SceneCommandBuffersExecutor::apply(Scene& scene) noexcept
{
    m_order.clear();
    for (CommandBuffer& buffer : buffers())
    {
        for (size_t index = 0; index < buffer.m_segments.size(); index++)
        {
            if (buffer.segmentEnd(index) > buffer.m_segments[index].m_firstRecord)
            {
                m_order.emplace_back(&buffer, index);
            }
        }
    }

    std::ranges::stable_sort(m_order, {}, [](const std::pair<CommandBuffer*, size_t>& entry) {
        const CommandBuffer::Segment& segment = entry.first->m_segments[entry.second];
        return std::pair{segment.m_node, segment.m_rangeStart};
    });

    for (const auto& [buffer, segmentIndex] : m_order)
    {
        const size_t last = buffer->segmentEnd(segmentIndex);
        for (size_t index = buffer->m_segments[segmentIndex].m_firstRecord; index < last; index++)
        {
            const CommandBuffer::Record& record = buffer->m_records[index];
            record.m_apply(scene, record.m_payload);
        }
    }

    for (CommandBuffer& buffer : buffers())
    {
        buffer.clear();
    }
}
} // namespace Hellfire::Engine
