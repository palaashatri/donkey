/* Ground-truth pair for binary diffing (G28-T1), version 1. Built side by side with
 * diff_v2.c by tests/CMakeLists.txt at -O0 with the host C compiler; every function is
 * exported and noinline (the corpus.c pattern) so no function is cloned or merged away.
 * v2 differs by design: diff_added is placed first (so the functions after it move
 * address), diff_changed has a different body, diff_removed is gone, and the two
 * byte-identical twins diff_twin_a/diff_twin_b are the designed ambiguous pair. */
#include <stdint.h>

#if defined(_WIN32)
#define DIFFCORPUS __declspec(dllexport) __declspec(noinline)
#else
#define DIFFCORPUS __attribute__((visibility("default"), noinline, used))
#endif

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
  return x + 1000;
}

DIFFCORPUS int diff_removed(int x) {
  return x + 11;
}

DIFFCORPUS int diff_twin_a(int x) {
  return (x * 2 + 1) ^ 0x1357;
}

DIFFCORPUS int diff_twin_b(int x) {
  return (x * 2 + 1) ^ 0x1357;
}
