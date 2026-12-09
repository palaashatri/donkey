/* Packed floating-point corpus (G08-T1): x86-64 SSE single/double code.
 *
 * Every function takes pointers to 16 bytes of lanes (four floats or two
 * doubles) and writes 16 bytes of result lanes, through SSE intrinsics, so
 * the compiled code is straight-line packed arithmetic and packed moves
 * (movups/movaps loads and stores around addps/addpd and friends) with no
 * loop, shuffle or horizontal operation that the lifter does not model.
 * Pointer arguments arrive in general registers on both System V and Win64,
 * so one source builds on both; the hi lane of a __m128 argument or result
 * is never relied on, because the IR evaluator seeds only a scalar low lane
 * for an XMM parameter. x86-64 with GCC or Clang only (the CMake rule); the
 * intrinsics header does not exist for AArch64. */

#include <immintrin.h>

/* Every function is exported (and not inlined or cloned), as in corpus.c. */
#if defined(_WIN32)
#define CORPUS __declspec(dllexport) __declspec(noinline)
#else
#define CORPUS __attribute__((visibility("default"), noinline, used))
#endif

CORPUS void simd_copy_ps(const float* a, const float* b, float* out) {
  (void)b;
  _mm_storeu_ps(out, _mm_loadu_ps(a));
}

CORPUS void simd_add_ps(const float* a, const float* b, float* out) {
  _mm_storeu_ps(out, _mm_add_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));
}

CORPUS void simd_sub_ps(const float* a, const float* b, float* out) {
  _mm_storeu_ps(out, _mm_sub_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));
}

CORPUS void simd_mul_ps(const float* a, const float* b, float* out) {
  _mm_storeu_ps(out, _mm_mul_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));
}

CORPUS void simd_div_ps(const float* a, const float* b, float* out) {
  _mm_storeu_ps(out, _mm_div_ps(_mm_loadu_ps(a), _mm_loadu_ps(b)));
}

CORPUS void simd_copy_pd(const double* a, const double* b, double* out) {
  (void)b;
  _mm_storeu_pd(out, _mm_loadu_pd(a));
}

CORPUS void simd_add_pd(const double* a, const double* b, double* out) {
  _mm_storeu_pd(out, _mm_add_pd(_mm_loadu_pd(a), _mm_loadu_pd(b)));
}

CORPUS void simd_sub_pd(const double* a, const double* b, double* out) {
  _mm_storeu_pd(out, _mm_sub_pd(_mm_loadu_pd(a), _mm_loadu_pd(b)));
}

CORPUS void simd_mul_pd(const double* a, const double* b, double* out) {
  _mm_storeu_pd(out, _mm_mul_pd(_mm_loadu_pd(a), _mm_loadu_pd(b)));
}

CORPUS void simd_div_pd(const double* a, const double* b, double* out) {
  _mm_storeu_pd(out, _mm_div_pd(_mm_loadu_pd(a), _mm_loadu_pd(b)));
}
