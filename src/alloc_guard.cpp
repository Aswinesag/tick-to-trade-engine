#include "tteng/alloc_guard.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <new>

namespace tteng::alloc_guard {
namespace {
    std::atomic<bool>        g_armed{false};
    std::atomic<std::size_t> g_allocs{0};
    std::atomic<std::size_t> g_aborts{0};
}

void arm()    { g_armed.store(true,  std::memory_order_release); }
void disarm() { g_armed.store(false, std::memory_order_release); }
bool armed()  noexcept { return g_armed.load(std::memory_order_acquire); }
std::size_t alloc_count() noexcept { return g_allocs.load(std::memory_order_relaxed); }
std::size_t abort_count() noexcept { return g_aborts.load(std::memory_order_relaxed); }

} // namespace tteng::alloc_guard

// Global operator new/delete overrides. Kept outside the namespace so they
// replace the program-wide allocation functions.
void* operator new(std::size_t sz) {
    if (tteng::alloc_guard::armed()) {
        tteng::alloc_guard::g_aborts.fetch_add(1, std::memory_order_relaxed);
        std::fprintf(stderr, "[tteng] FATAL: hot-path allocation of %zu bytes\n", sz);
        std::abort();
    }
    tteng::alloc_guard::g_allocs.fetch_add(1, std::memory_order_relaxed);
    if (void* p = std::malloc(sz ? sz : 1)) return p;
    throw std::bad_alloc{};
}

void* operator new[](std::size_t sz) { return ::operator new(sz); }
void  operator delete(void* p) noexcept { std::free(p); }
void  operator delete[](void* p) noexcept { std::free(p); }
void  operator delete(void* p, std::size_t) noexcept { std::free(p); }
void  operator delete[](void* p, std::size_t) noexcept { std::free(p); }