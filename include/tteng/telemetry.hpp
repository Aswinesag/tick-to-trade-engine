// telemetry.hpp
#pragma once
#include <cstdint>
#include <vector>
#include <string>

namespace tteng::telemetry {

// Calibrate TSC against QPC once at startup.
// Returns cycles-per-nanosecond (so ns = cycles / cycles_per_ns).
double calibrate_tsc();

inline std::uint64_t rdtsc_begin() noexcept {
    unsigned aux;
    return __rdtscp(&aux);           // lfenced read
}
inline std::uint64_t rdtsc_end() noexcept {
    unsigned aux;
    return __rdtscp(&aux);
}

// Fixed-size sample buffer for stage deltas (pre-allocated, zero hot-path alloc).
class StageDeltas {
public:
    explicit StageDeltas(std::size_t capacity);
    void record(std::uint64_t cycles) noexcept;
    std::size_t count() const noexcept { return count_; }
    // P50/P99/P99.9/P99.99 in nanoseconds given cycles_per_ns.
    std::string report_markdown(const char* name, double cycles_per_ns) const;

private:
    std::vector<std::uint64_t> samples_;
    std::size_t count_ = 0;
};

} // namespace tteng::telemetry