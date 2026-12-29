#include "tteng/platform.hpp"
#include "tteng/spsc_ring.hpp"
#include "tteng/telemetry.hpp"
#include <atomic>
#include <cstdio>
#include <thread>

using namespace tteng;

struct Msg { std::uint64_t seq; std::uint64_t tsc; };

int main() {
    TimerResolutionGuard timer_guard;
    const double cycles_per_ns = telemetry::calibrate_tsc();
    std::printf("[ipc_smoke] TSC = %.3f cycles/ns\n", cycles_per_ns);

    SpscRing<Msg, 1u << 16> ring;   // 64K slots
    constexpr std::uint64_t kCount = 1'000'000;
    std::atomic<bool> start{false};

    // Producer on Core 2 (Feed Handler core)
    std::thread producer([&] {
        configure_rt_thread(cores::kFeedHandler, "producer");
        while (!start.load(std::memory_order_acquire)) _mm_pause();
        for (std::uint64_t i = 0; i < kCount; ++i) {
            while (!ring.try_push(Msg{i, 0})) _mm_pause();
        }
    });

    // Consumer on Core 4 (LOB/Strategy core)
    telemetry::StageDeltas deltas(kCount);
    std::thread consumer([&] {
        configure_rt_thread(cores::kLobStrategy, "consumer");
        while (!start.load(std::memory_order_acquire)) _mm_pause();
        for (std::uint64_t i = 0; i < kCount; ++i) {
            Msg m{};
            while (!ring.try_pop(m)) _mm_pause();
            deltas.record(0); // placeholder: measure round-trip below if needed
        }
    });

    // Measure one-way push→pop by timestamping inside the message in a second pass.
    start.store(true, std::memory_order_release);
    producer.join();
    consumer.join();

    // Second pass with timestamp: producer stamps rdtsc, consumer computes delta.
    telemetry::StageDeltas latency(kCount);
    SpscRing<Msg, 1u << 16> ring2;
    std::atomic<bool> start2{false};
    std::thread p2([&] {
        configure_rt_thread(cores::kFeedHandler, "p2");
        while (!start2.load(std::memory_order_acquire)) _mm_pause();
        for (std::uint64_t i = 0; i < kCount; ++i) {
            Msg m{i, telemetry::rdtsc_begin()};
            while (!ring2.try_push(m)) _mm_pause();
        }
    });
    std::thread c2([&] {
        configure_rt_thread(cores::kLobStrategy, "c2");
        while (!start2.load(std::memory_order_acquire)) _mm_pause();
        for (std::uint64_t i = 0; i < kCount; ++i) {
            Msg m{};
            while (!ring2.try_pop(m)) _mm_pause();
            latency.record(telemetry::rdtsc_end() - m.tsc);
        }
    });
    start2.store(true, std::memory_order_release);
    p2.join();
    c2.join();

    std::printf("%s", latency.report_markdown("SPSC push→pop", cycles_per_ns).c_str());
    return 0;
}