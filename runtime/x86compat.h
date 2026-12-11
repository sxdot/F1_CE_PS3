// x86 intrinsics on every host. On x86-64 this is the compiler's own <x86intrin.h>. On AArch64 (the Android port) the
// SSE..SSE4.2 and FMA intrinsics the runtime is written in come from SIMDe (third_party/simde), which lowers them to
// NEON; the few that touch machine state (the timestamp counter, the spin-wait hint, MXCSR) are mapped by hand below.
// The AVX2/BMI2/F16C paths stay off on AArch64 (their __AVX2__ etc. guards are not defined), as in the v2 build.
#pragma once

#if defined(__x86_64__) || defined(_M_X64) || defined(__i386__)
#include <x86intrin.h>
#include <immintrin.h>
#elif defined(__aarch64__)
#define SIMDE_ENABLE_NATIVE_ALIASES
#include <simde/x86/sse4.2.h>
#include <simde/x86/fma.h>
#include <cstdint>
#ifndef _MM_FROUND_NO_EXC
#define _MM_FROUND_NO_EXC SIMDE_MM_FROUND_NO_EXC
#endif

// The time base: CNTVCT_EL0 counts at a fixed rate (CNTFRQ_EL0, often 19.2 MHz on phones) on every core. Callers that
// turn ticks into time calibrate the rate against the clock (core.cpp), so a slower counter only costs resolution.
static inline __attribute__((always_inline)) uint64_t __rdtsc() {
    uint64_t v;
    __asm__ volatile("isb; mrs %0, cntvct_el0" : "=r"(v) :: "memory");
    return v;
}
#undef _mm_pause
static inline __attribute__((always_inline)) void _mm_pause() { __asm__ volatile("yield" ::: "memory"); }

// MXCSR. The runtime only sets FTZ (bit 15) and DAZ (bit 6) on SPU threads, as the SPU flushes denormals; FPCR.FZ
// (bit 24) does both on AArch64, for scalar and NEON arithmetic. Rounding stays round-to-nearest (the x86 build never
// changes it either), and exception flags are not modelled.
#undef _mm_getcsr
#undef _mm_setcsr
static inline uint32_t _mm_getcsr() {
    uint64_t fpcr;
    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
    return 0x1F80u | ((fpcr >> 24) & 1 ? 0x8040u : 0u);   // exceptions masked, as x86's default
}
static inline void _mm_setcsr(uint32_t csr) {
    uint64_t fpcr;
    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
    fpcr = (csr & 0x8040u) ? (fpcr | (1ull << 24)) : (fpcr & ~(1ull << 24));
    __asm__ volatile("msr fpcr, %0" :: "r"(fpcr));
}
#else
#error "unsupported host architecture"
#endif
