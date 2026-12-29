cmake_minimum_required(VERSION 3.24)
project(tteng LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Codec selection (compile-time) ----------------------------------------
set(TTENG_CODEC "CANONICAL" CACHE STRING "Wire codec: CANONICAL or ITCH_OUCH")
set_property(CACHE TTENG_CODEC PROPERTY STRINGS CANONICAL ITCH_OUCH)

# ---- Interface library: all engine headers + compile definitions -----------
add_library(tteng_core INTERFACE)
target_include_directories(tteng_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_definitions(tteng_core INTERFACE
    TTENG_CODEC_${TTENG_CODEC}=1
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)
target_link_libraries(tteng_core INTERFACE ws2_32 winmm)

# ---- Platform sources (compiled once, linked by every target) --------------
add_library(tteng_platform STATIC
    src/platform.cpp
    src/alloc_guard.cpp
    src/telemetry.cpp
)
target_link_libraries(tteng_platform PUBLIC tteng_core)

# ---- Compiler flags per config ---------------------------------------------
if(MSVC)
    target_compile_options(tteng_platform PRIVATE /W4 /permissive- /Zc:__cplusplus)
    target_compile_options(tteng_core INTERFACE /W4 /permissive- /Zc:__cplusplus)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "/O2 /arch:AVX2 /GL /DNDEBUG")
set(CMAKE_EXE_LINKER_FLAGS_RELEASE "/LTCG")

# ---- IPC smoke benchmark ---------------------------------------------------
add_executable(ipc_smoke_bench benchmarks/ipc_smoke_bench.cpp)
target_link_libraries(ipc_smoke_bench PRIVATE tteng_platform)

# ---- (Phase 2+) baseline target --------------------------------------------
add_executable(baseline_naive benchmarks/baseline_naive.cpp)
target_link_libraries(baseline_naive PRIVATE tteng_core)   # intentionally NOT tteng_platform hot path

# ---- ASan fuzz target (Phase 2) --------------------------------------------
add_executable(fuzz_lob tests/fuzz_lob.cpp)
target_link_libraries(fuzz_lob PRIVATE tteng_platform)
if(MSVC)
    target_compile_options(fuzz_lob PRIVATE /fsanitize=address)
    target_link_options(fuzz_lob PRIVATE /INCREMENTAL:NO)
endif()