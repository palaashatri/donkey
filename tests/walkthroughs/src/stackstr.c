#include <stdio.h>
int main(void) {
  char s[16];
  s[0] = 'c'; s[1] = 'm'; s[2] = 'd'; s[3] = '.'; s[4] = 'e'; s[5] = 'x'; s[6] = 'e'; s[7] = 0;
  unsigned char enc[] = { 0x1b, 0x16, 0x1f, 0x1f, 0x1c, 0x00 };
  char out[8];
  for (int i = 0; i < 5; ++i) out[i] = (char)(enc[i] ^ 0x73);
  out[5] = 0;
  printf("%s %s\n", s, out);
  return 0;
}
