/* x86-only facilities the runtime spells directly, in one place.
 *
 * The PS4 image is x86-64, so the guest ABI moves its vectors in xmm registers and the
 * runtime reads the time stamp counter. arm64 has neither <xmmintrin.h> nor rdtsc, so on
 * that target this header supplies the same names over portable implementations: __m128
 * becomes a 16-byte vector the loads/stores below copy with memcpy, and __rdtsc becomes
 * the architecture's own monotonic counter (cntvct_el0), whose rate host_tsc_hz() in
 * runtime_kernel.c measures the same way it measures the real TSC.
 *
 * The hooks that pass __m128 are only ever entered from the guest image, so what matters
 * here is that the type and the moves keep the same shape on both targets. */
#ifndef BB_ARCH_COMPAT_H
#define BB_ARCH_COMPAT_H

#if defined(__x86_64__) || defined(__i386__)
#include <immintrin.h>
#include <x86intrin.h>
#else

#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef float __m128 __attribute__((vector_size(16), aligned(16)));

static inline void _mm_storeu_ps(float *p, __m128 v) { memcpy(p, &v, sizeof v); }
static inline void _mm_store_ps(float *p, __m128 v) { memcpy(p, &v, sizeof v); }
static inline __m128 _mm_loadu_ps(const float *p) {
    __m128 v;
    memcpy(&v, p, sizeof v);
    return v;
}
static inline __m128 _mm_setr_ps(float a, float b, float c, float d) {
    const float f[4] = {a, b, c, d};
    return _mm_loadu_ps(f);
}

#if defined(__aarch64__)
static inline unsigned long long __rdtsc(void) {
    unsigned long long v;
    __asm__ __volatile__("mrs %0, cntvct_el0" : "=r"(v));
    return v;
}
#else
#include <time.h>
static inline unsigned long long __rdtsc(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (unsigned long long)t.tv_sec * 1000000000ull + (unsigned long long)t.tv_nsec;
}
#endif

/* The x87/SSE control state the hooks read on entry and restore around guest code. arm64
   has no mxcsr and no x87: read the architectural defaults (nx=off, all exceptions masked,
   round-to-nearest) and ignore a write, so the hooks keep their shape. */
#define BB_READ_FPU_STATE(mx, cw)  do { (mx) = 0x1f80u; (cw) = 0x037fu; } while (0)
#define BB_WRITE_FPU_STATE(mx, cw) do { (void)(mx); (void)(cw); } while (0)

#endif /* !x86 */

#if defined(__x86_64__) || defined(__i386__)
#define BB_READ_FPU_STATE(mx, cw)  __asm__ volatile("stmxcsr %0\n\tfnstcw %1" : "=m"(mx), "=m"(cw))
#define BB_WRITE_FPU_STATE(mx, cw) __asm__ volatile("ldmxcsr %0\n\tfldcw %1" : : "m"(mx), "m"(cw))
#endif

#endif /* BB_ARCH_COMPAT_H */
