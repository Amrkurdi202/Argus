#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace syspulse {

/// Cache-line-aligned, lock-free Single-Producer Single-Consumer (SPSC) ring buffer.
/// Designed to sit inside a Windows CreateFileMappingW shared-memory region for
/// zero-copy IPC between the Elevated Collector Service and the WinUI 3 frontend.
template <typename T, size_t Capacity>
requires (std::is_trivially_copyable_v<T> && (Capacity >= 2) && ((Capacity & (Capacity - 1)) == 0))
class alignas(64) LockFreeSpscRingBuffer {
public:
    static constexpr size_t kMask = Capacity - 1;

    LockFreeSpscRingBuffer() noexcept = default;

    bool TryPush(const T& item) noexcept {
        const size_t head = m_head.load(std::memory_order_relaxed);
        const size_t next = (head + 1) & kMask;
        if (next == m_tail.load(std::memory_order_acquire)) {
            return false; // Full
        }
        m_slots[head] = item;
        m_head.store(next, std::memory_order_release);
        return true;
    }

    bool TryPop(T& outItem) noexcept {
        const size_t tail = m_tail.load(std::memory_order_relaxed);
        if (tail == m_head.load(std::memory_order_acquire)) {
            return false; // Empty
        }
        outItem = m_slots[tail];
        m_tail.store((tail + 1) & kMask, std::memory_order_release);
        return true;
    }

    size_t ApproxSize() const noexcept {
        const size_t head = m_head.load(std::memory_order_acquire);
        const size_t tail = m_tail.load(std::memory_order_acquire);
        return (head - tail) & kMask;
    }

    bool Empty() const noexcept {
        return m_head.load(std::memory_order_acquire) == m_tail.load(std::memory_order_acquire);
    }

private:
#pragma warning(push)
#pragma warning(disable : 4324) // Intentional cache-line padding to prevent false sharing
    alignas(64) std::atomic<size_t> m_head{0};
    alignas(64) std::atomic<size_t> m_tail{0};
    alignas(64) T m_slots[Capacity]{};
#pragma warning(pop)
};

} // namespace syspulse
