#pragma once

#include "CacheLine.hpp"
#include "NoCopyNoMove.hpp"
#include "UUIDv4.hpp"

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace Hellfire::Engine
{
class Scene;
class SceneCommandBuffersExecutor;
class SystemGraph;

template<typename Type>
concept SceneCommand = requires(Type& command, Scene& scene) {
    { command.apply(scene) } noexcept;
};

class alignas(CACHE_LINE_SIZE) CommandBuffer final : public NoCopyNoMove
{
    friend SceneCommandBuffersExecutor;
    friend SystemGraph;

    using ApplyFunction = void (*)(Scene& scene, std::byte* payload) noexcept;
    using DestroyFunction = void (*)(std::byte* payload) noexcept;

    class Record final
    {
    public:
        Record(ApplyFunction applyFunction, DestroyFunction destroyFunction, std::byte* payload) noexcept
            : m_apply(applyFunction)
            , m_destroy(destroyFunction)
            , m_payload(payload)
        {
        }

        void apply(Scene& scene) const noexcept
        {
            m_apply(scene, m_payload);
        }

        void destroy() const noexcept
        {
            if (m_destroy != nullptr)
            {
                m_destroy(m_payload);
            }
        }

    private:
        ApplyFunction m_apply;
        DestroyFunction m_destroy;
        std::byte* m_payload;
    };

    class Segment final
    {
    public:
        Segment(uint32_t node, uint32_t rangeStart, size_t firstRecord) noexcept
            : m_node(node)
            , m_rangeStart(rangeStart)
            , m_firstRecord(firstRecord)
        {
        }

        [[nodiscard]] uint32_t node() const noexcept
        {
            return m_node;
        }

        [[nodiscard]] uint32_t rangeStart() const noexcept
        {
            return m_rangeStart;
        }

        [[nodiscard]] size_t firstRecord() const noexcept
        {
            return m_firstRecord;
        }

    private:
        uint32_t m_node;
        uint32_t m_rangeStart;
        size_t m_firstRecord;
    };

public:
    static constexpr size_t BLOCK_SIZE = 64 * 1024;

    CommandBuffer();
    ~CommandBuffer();

    [[nodiscard]] UUIDv4 generateUUID() noexcept;

    template<SceneCommand Type, typename... Args> requires std::constructible_from<Type, Args...>
    void emplaceCommand(Args&&... args) noexcept
    {
        static_assert(alignof(Type) <= __STDCPP_DEFAULT_NEW_ALIGNMENT__, "Blocks are only aligned for the default new alignment");
        static_assert(sizeof(Type) <= BLOCK_SIZE, "A command must fit into one block");

        std::byte* payload = allocate(sizeof(Type), alignof(Type));
        std::construct_at(reinterpret_cast<Type*>(payload), std::forward<Args>(args)...);

        DestroyFunction destroy = nullptr;
        if constexpr (!std::is_trivially_destructible_v<Type>)
        {
            destroy = &destroyCommand<Type>;
        }

        m_records.emplace_back(&applyCommand<Type>, destroy, payload);
    }

private:
    template<SceneCommand Type>
    static void applyCommand(Scene& scene, std::byte* payload) noexcept
    {
        std::launder(reinterpret_cast<Type*>(payload))->apply(scene);
    }

    template<SceneCommand Type>
    static void destroyCommand(std::byte* payload) noexcept
    {
        std::destroy_at(std::launder(reinterpret_cast<Type*>(payload)));
    }

    void beginSegment(uint32_t node, uint32_t rangeStart) noexcept;

    [[nodiscard]] std::byte* allocate(size_t size, size_t alignment) noexcept;
    [[nodiscard]] size_t segmentEnd(size_t segmentIndex) const noexcept;
    void clear() noexcept;

private:
    std::vector<std::unique_ptr<std::byte[]>> m_blocks;
    size_t m_usedBlocks;
    size_t m_blockOffset;
    std::vector<Record> m_records;
    std::vector<Segment> m_segments;
    UUIDv4::Generator m_uuidGenerator;
};
} // namespace Hellfire::Engine
