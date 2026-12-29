#pragma once
#include <cstdint>
#include <string_view>

namespace tteng {

// Timer resolution guard — must be constructed on the main thread before any
// benchmark/engine thread starts, and destroyed at process exit.
// On Windows 11 timeBeginPeriod(1) alone is ignored when the process window is
// occluded/minimized; SetProcessInformation opts out of that throttling.
class TimerResolutionGuard {
public:
    TimerResolutionGuard();
    ~TimerResolutionGuard();
    TimerResolutionGuard(const TimerResolutionGuard&) = delete;
    TimerResolutionGuard& operator=(const TimerResolutionGuard&) = delete;

private:
    bool timer_set_ = false;
    bool throttling_disabled_ = false;
};

// Pin the calling thread to a single logical processor.
// Uses the confirmed 0/2/4/6 map on i5-11400H (4 distinct physical cores).
// Returns false if SetThreadAffinityMask fails.
bool pin_current_thread_to_core(int logical_core);

// Raise the calling thread to THREAD_PRIORITY_TIME_CRITICAL.
bool set_current_thread_time_critical();

// Convenience: pin + RT priority in one call. Logs a warning on partial failure.
bool configure_rt_thread(int logical_core, std::string_view name);

// Named logical-core constants matching the PDF's 4-stage pipeline.
namespace cores {
    inline constexpr int kExchangeSimulator = 0;
    inline constexpr int kFeedHandler       = 2;
    inline constexpr int kLobStrategy       = 4;
    inline constexpr int kOrderGateway      = 6;
}

} // namespace tteng