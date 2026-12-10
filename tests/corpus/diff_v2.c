/* Ground-truth pair for binary diffing (G28-T1), version 2. See diff_v1.c: diff_added
 * is first (unchanged functions move address), diff_changed computes x + 2000 instead of
 * x + 1000 (the same instruction shape with a different constant, so only stage C can
 * pair it), and
 * diff_removed is gone. */
#include <stdint.h>

#if defined(_WIN32)
#define DIFFCORPUS __declspec(dllexport) __declspec(noinline)
#else
#define DIFFCORPUS __attribute__((visibility("default"), noinline, used))
#endif

DIFFCORPUS int diff_added(int x) {
  return x + 19;
}

DIFFCORPUS int diff_helper(int x) {
  return (x ^ 0x2b3c) + 7;
}

DIFFCORPUS int diff_caller(int x) {
  return diff_helper(x) + 1;
}

DIFFCORPUS int diff_unchanged_add(int a, int b) {
  return a + b;
}

DIFFCORPUS uint32_t diff_unchanged_mix(uint32_t x) {
  return (x ^ (x >> 7)) * 3u + 1u;
}

DIFFCORPUS int diff_changed(int x) {
  return x + 2000;
}

DIFFCORPUS int diff_twin_a(int x) {
  return (x * 2 + 1) ^ 0x1357;
}

DIFFCORPUS int diff_twin_b(int x) {
  return (x * 2 + 1) ^ 0x1357;
}
