// telemetry.cpp
#include "tteng/telemetry.hpp"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <sstream>
#include <intrin.h>

namespace tteng::telemetry {

double calibrate_tsc() {
    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);
    const auto c0 = __rdtsc();
    QueryPerformanceCounter(&start);
    // Busy-wait ~200 ms for a stable calibration window.
    do { QueryPerformanceCounter(&end); }
    while ((end.QuadPart - start.QuadPart) * 1000 / freq.QuadPart < 200);
    const auto c1 = __rdtsc();
    const double ns = double(end.QuadPart - start.QuadPart) * 1e9 / double(freq.QuadPart);
    return double(c1 - c0) / ns;
}

StageDeltas::StageDeltas(std::size_t capacity) : samples_(capacity) {}

void StageDeltas::record(std::uint64_t cycles) noexcept {
    if (count_ < samples_.size()) samples_[count_++] = cycles;
}

std::string StageDeltas::report_markdown(const char* name, double cycles_per_ns) const {
    if (count_ == 0) return {};
    std::vector<std::uint64_t> sorted(samples_.begin(), samples_.begin() + count_);
    std::sort(sorted.begin(), sorted.end());
    auto pct = [&](double p) {
        const std::size_t idx = std::min(sorted.size() - 1,
            static_cast<std::size_t>(p * double(sorted.size() - 1)));
        return double(sorted[idx]) / cycles_per_ns;
    };
    std::ostringstream os;
    os << "| " << name << " | n=" << count_
       << " | P50=" << pct(0.50) << " ns"
       << " | P99=" << pct(0.99) << " ns"
       << " | P99.9=" << pct(0.999) << " ns"
       << " | P99.99=" << pct(0.9999) << " ns |\n";
    return os.str();
}

} // namespace tteng::telemetry