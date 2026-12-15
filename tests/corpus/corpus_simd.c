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
/* Integer packed lanes (G08-T2): the same pointer shape, 16 bytes viewed as
 * int32 lanes; the lane width each function operates on is the intrinsic's.
 * Wrap-around add/subtract and moves are modelled; saturating forms, the
 * low/widening multiplies and the compare-to-mask forms follow below
 * (G08-T2 remainder slice). pmulld (_mm_mullo_epi32) is SSE4.1 and this
 * library builds at -msse2, so it is proved by the hand-encoded lanes test
 * instead of a function here. */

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
/* Saturating packed add/subtract (G08-T2 remainder): each lane clamps to
 * its signed or unsigned range instead of wrapping. */

CORPUS void simd_adds_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_adds_epi8(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_adds_u8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_adds_epu8(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_adds_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_adds_epi16(_mm_loadu_si128((const __m128i*)a),
                                                 _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_adds_u16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_adds_epu16(_mm_loadu_si128((const __m128i*)a),
                                                 _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_subs_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_subs_epi8(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_subs_u8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_subs_epu8(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_subs_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_subs_epi16(_mm_loadu_si128((const __m128i*)a),
                                                 _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_subs_u16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_subs_epu16(_mm_loadu_si128((const __m128i*)a),
                                                 _mm_loadu_si128((const __m128i*)b)));
}

/* Packed multiplies: pmullw keeps the low 16 bits of each product;
 * pmuludq widens the even 32-bit lanes' unsigned products to 64 bits. */

CORPUS void simd_mullo_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_mullo_epi16(_mm_loadu_si128((const __m128i*)a),
                                                  _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_mul_epu32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_mul_epu32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

/* Compare-to-mask: each lane is all ones when the lanes are equal. */

CORPUS void simd_cmpeq_i8(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_cmpeq_epi8(_mm_loadu_si128((const __m128i*)a),
                                                 _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_cmpeq_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_cmpeq_epi16(_mm_loadu_si128((const __m128i*)a),
                                                  _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_cmpeq_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_cmpeq_epi32(_mm_loadu_si128((const __m128i*)a),
                                                  _mm_loadu_si128((const __m128i*)b)));
}

/* Packed logicals, register and memory source forms alike. */

CORPUS void simd_and_i(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_and_si128(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_or_i(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_or_si128(_mm_loadu_si128((const __m128i*)a),
                                               _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_xor_i(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_xor_si128(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

/* Packed shifts (G08-T2 shifts slice): variable counts taken from the low
 * 64 bits of the b operand, immediate counts, and the byte shifts. pshufb
 * (_mm_shuffle_epi8) is SSSE3 and this library builds at -msse2, so it is
 * proved by the hand-encoded lanes test instead of a function here. */

CORPUS void simd_srl_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_srl_epi16(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sra_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sra_epi16(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sll_i16(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sll_epi16(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_srl_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_srl_epi32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sra_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sra_epi32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sll_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sll_epi32(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_srl_i64(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_srl_epi64(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_sll_i64(const int32_t* a, const int32_t* b, int32_t* out) {
  _mm_storeu_si128((__m128i*)out, _mm_sll_epi64(_mm_loadu_si128((const __m128i*)a),
                                                _mm_loadu_si128((const __m128i*)b)));
}

CORPUS void simd_srli_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_srli_epi32(_mm_loadu_si128((const __m128i*)a), 1));
}

CORPUS void simd_srai_i32(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_srai_epi32(_mm_loadu_si128((const __m128i*)a), 1));
}

CORPUS void simd_srli_i64(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_srli_epi64(_mm_loadu_si128((const __m128i*)a), 32));
}

CORPUS void simd_srldq_i(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_srli_si128(_mm_loadu_si128((const __m128i*)a), 2));
}

CORPUS void simd_slldq_i(const int32_t* a, const int32_t* b, int32_t* out) {
  (void)b;
  _mm_storeu_si128((__m128i*)out, _mm_slli_si128(_mm_loadu_si128((const __m128i*)a), 2));
}
