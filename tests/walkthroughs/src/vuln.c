#include <stdio.h>
#include <string.h>
typedef int (*handler_t)(int);
static int h0(int x) { return x + 1; }
static int h1(int x) { return x * 2; }
static int h2(int x) { return x - 3; }
static handler_t table[3] = { h0, h1, h2 };
static int dispatch(int op, int v) {
  switch (op) {
    case 0: return 100 + v;
    case 1: return 200 + v;
    case 2: return 300 + v;
    case 3: return 400 + v;
    case 4: return 500 + v;
    case 5: return 600 + v;
    default: return -1;
  }
}
static void copy_name(const char *in) {
  char buf[32];
  strcpy(buf, in);
  printf("hello %s\n", buf);
}
int main(int argc, char **argv) {
  int op = argc > 2 ? argv[2][0] - '0' : 1;
  if (argc > 1) copy_name(argv[1]);
  printf("%d %d\n", dispatch(op, 7), table[op % 3](op));
  return 0;
}
