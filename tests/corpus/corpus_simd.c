/* Packed floating-point corpus (G08-T1) and packed integer corpus (G08-T2):
 * x86-64 SSE single/double and integer code.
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
#include <stdint.h>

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

/* Integer packed lanes (G08-T2): the same pointer shape, 16 bytes viewed as
 * int32 lanes; the lane width each function operates on is the intrinsic's.
 * Wrap-around add/subtract, moves and the shuffle/unpack interleaves are
 * modelled: saturating forms and pmuludq/pmullw are not and have no function
 * here. */

CORPUS void simd_copy_i(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_loadu_si128((const __m128i*)a));
}

CORPUS void simd_add_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_add_epi8(_mm_loadu_si128((const __m128i*)a),
                                               _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sub_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sub_epi8(_mm_loadu_si128((const __m128i*)a),
                                               _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_add_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_add_epi16(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sub_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sub_epi16(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_add_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_add_epi32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sub_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sub_epi32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_add_i64(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_add_epi64(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sub_i64(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sub_epi64(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

/* Shuffle and unpack interleaves (G08-T2 continued): pshufd selects each
 * result dword by two immediate bits (here the reverse shuffle), and the
 * unpack intrinsics alternate destination and source lanes at 8, 16 and
 * 32-bit widths, low halves and high halves. */

CORPUS void simd_shuffle_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out,
                   _mm_shuffle_epi32(_mm_loadu_si128((const __m128i*)a), _MM_SHUFFLE(0, 1, 2, 3)));
}

CORPUS void simd_unpacklo_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpacklo_epi8(_mm_loadu_si128((const __m128i*)a),
                                                    _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_unpackhi_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpackhi_epi8(_mm_loadu_si128((const __m128i*)a),
                                                    _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_unpacklo_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpacklo_epi16(_mm_loadu_si128((const __m128i*)a),
                                                     _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_unpackhi_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpackhi_epi16(_mm_loadu_si128((const __m128i*)a),
                                                     _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_unpacklo_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpacklo_epi32(_mm_loadu_si128((const __m128i*)a),
                                                     _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_unpackhi_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_unpackhi_epi32(_mm_loadu_si128((const __m128i*)a),
                                                     _mm_loadu_si128((const __m128i*)b)));
}
