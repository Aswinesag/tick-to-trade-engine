#include "tteng/platform.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <cstdio>

namespace tteng {

TimerResolutionGuard::TimerResolutionGuard() {
    // 1. Ask for 1 ms timer resolution.
    if (timeBeginPeriod(1) == TIMERR_NOERROR) {
        timer_set_ = true;
    } else {
        std::fprintf(stderr, "[tteng] timeBeginPeriod(1) failed\n");
    }

    // 2. Opt out of Windows 11 power throttling so the 1 ms request is honored
    //    even when the window is minimized/occluded.
    PROCESS_POWER_THROTTLING_STATE state{};
    state.Version      = PROCESS_POWER_THROTTLING_CURRENT_VERSION;
    state.ControlMask  = PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION;
    state.StateMask    = 0; // 0 = do NOT ignore timer resolution (i.e. honor it)
    if (SetProcessInformation(GetCurrentProcess(),
                              ProcessPowerThrottling,
                              &state, sizeof(state))) {
        throttling_disabled_ = true;
    } else {
        std::fprintf(stderr, "[tteng] SetProcessInformation(PowerThrottling) failed: %lu\n",
                     GetLastError());
    }
}

TimerResolutionGuard::~TimerResolutionGuard() {
    if (timer_set_) timeEndPeriod(1);
}

bool pin_current_thread_to_core(int logical_core) {
    if (logical_core < 0 || logical_core >= 64) return false;
    const DWORD_PTR mask = DWORD_PTR{1} << logical_core;
    return SetThreadAffinityMask(GetCurrentThread(), mask) != 0;
}

bool set_current_thread_time_critical() {
    return SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL) != 0;
}

bool configure_rt_thread(int logical_core, std::string_view name) {
    bool ok = pin_current_thread_to_core(logical_core);
    ok &= set_current_thread_time_critical();
    if (!ok) {
        std::fprintf(stderr, "[tteng] configure_rt_thread(%.*s, core %d) partial failure\n",
                     (int)name.size(), name.data(), logical_core);
    }
    return ok;
}

} // namespace tteng