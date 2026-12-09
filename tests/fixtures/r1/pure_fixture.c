/* G20-T4: the self-contained case of the pure-function oracle. These functions
 * are trivial and pure, so the compiled library and the lifted IR must agree on
 * every input: the harness is tested here without R1. */

#include <stdint.h>

uint32_t fixture_add(uint32_t a, uint32_t b) {
  return a + b;
}

uint64_t fixture_fib(uint32_t n) {
  uint64_t a = 0;
  uint64_t b = 1;
  for (uint32_t i = 0; i < n; ++i) {
    const uint64_t next = a + b;
    a = b;
    b = next;
  }
  return a;
}

uint32_t fixture_sum(const uint32_t* values, uint32_t count) {
  uint32_t sum = 0;
  for (uint32_t i = 0; i < count; ++i) {
    sum += values[i];
  }
  return sum;
}

uint32_t fixture_weighted(uint32_t seed, const uint32_t* values, uint32_t count) {
  uint32_t total = seed;
  for (uint32_t i = 0; i < count; ++i) {
    total += values[i] * (i + 1);
  }
  return total;
}
