#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace tteng {

// Lock-free single-producer/single-consumer ring buffer.
// Requirements:
//   - N is a power of two
//   - T is trivially copyable (hot-path POD)
// Producer head_ and consumer tail_ live on isolated 64-byte cache lines
// to eliminate false sharing (MESI invalidation storms).
template <typename T, std::size_t N>
class SpscRing {
    static_assert((N & (N - 1)) == 0, "N must be a power of two");
    static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");

public:
    // Producer side (single thread)
    bool try_push(const T& value) noexcept {
        const std::size_t head = head_.load(std::memory_order_relaxed);
        const std::size_t next = head + 1;
        if (next - tail_cache_ > N) {            // full (tail_cache_ is stale-safe)
            tail_cache_ = tail_.load(std::memory_order_acquire);
            if (next - tail_cache_ > N) return false;
        }
        buffer_[head & (N - 1)] = value;
        head_.store(next, std::memory_order_release);
        return true;
    }

    // Consumer side (single thread)
    bool try_pop(T& out) noexcept {
        const std::size_t tail = tail_.load(std::memory_order_relaxed);
        if (tail == head_cache_) {               // empty (head_cache_ is stale-safe)
            head_cache_ = head_.load(std::memory_order_acquire);
            if (tail == head_cache_) return false;
        }
        out = buffer_[tail & (N - 1)];
        tail_.store(tail + 1, std::memory_order_release);
        return true;
    }

    std::size_t size_approx() const noexcept {
        return head_.load(std::memory_order_acquire)
             - tail_.load(std::memory_order_acquire);
    }

    static constexpr std::size_t capacity() noexcept { return N; }

private:
    alignas(64) std::atomic<std::size_t> head_{0};
    alignas(64) std::atomic<std::size_t> tail_{0};

    // Local caches (not shared — plain members, no atomic needed).
    alignas(64) std::size_t head_cache_{0};
    alignas(64) std::size_t tail_cache_{0};

    alignas(64) T buffer_[N]{};
};

} // namespace tteng