#include "CommandBuffer.hpp"

#include <memory>
#include <vector>

namespace Hellfire::Engine
{
CommandBuffer::CommandBuffer()
    : m_blocks()
    , m_usedBlocks(0)
    , m_blockOffset(0)
    , m_records()
    , m_segments()
    , m_uuidGenerator(UUIDv4::createGenerator())
{
    m_segments.emplace_back(0, 0, 0);
}

CommandBuffer::~CommandBuffer()
{
    clear();
}

UUIDv4 CommandBuffer::generateUUID() noexcept
{
    return UUIDv4::generate(m_uuidGenerator);
}

void CommandBuffer::beginSegment(uint32_t node, uint32_t rangeStart) noexcept
{
    m_segments.emplace_back(node, rangeStart, m_records.size());
}

std::byte* CommandBuffer::allocate(size_t size, size_t alignment) noexcept
{
    size_t offset = (m_blockOffset + alignment - 1) & ~(alignment - 1);
    if (m_usedBlocks == 0 || offset + size > BLOCK_SIZE)
    {
        if (m_usedBlocks == m_blocks.size())
        {
            m_blocks.push_back(std::make_unique_for_overwrite<std::byte[]>(BLOCK_SIZE));
        }

        m_usedBlocks++;
        offset = 0;
    }

    m_blockOffset = offset + size;
    return m_blocks[m_usedBlocks - 1].get() + offset;
}

size_t CommandBuffer::segmentEnd(size_t segmentIndex) const noexcept
{
    if (segmentIndex + 1 < m_segments.size())
    {
        return m_segments[segmentIndex + 1].m_firstRecord;
    }

    return m_records.size();
}

void CommandBuffer::clear() noexcept
{
    for (const Record& record : m_records)
    {
        if (record.m_destroy != nullptr)
        {
            record.m_destroy(record.m_payload);
        }
    }

    m_records.clear();
    m_segments.clear();
    m_segments.emplace_back(0, 0, 0);
    m_usedBlocks = 0;
    m_blockOffset = 0;
}
} // namespace Hellfire::Engine
