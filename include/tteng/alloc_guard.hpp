#pragma once
#include <cstddef>

namespace tteng::alloc_guard {

// Arm the guard: any global operator new during live trading calls std::abort().
// Disarm during startup (pool pre-allocation, socket setup, logging).
void arm();
void disarm();
bool armed() noexcept;

// Counters for diagnostics (monotonic; useful in benchmarks).
std::size_t alloc_count() noexcept;
std::size_t abort_count() noexcept;

} // namespace tteng::alloc_guard