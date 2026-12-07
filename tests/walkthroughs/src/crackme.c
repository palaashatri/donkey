#include <stdio.h>
#include <string.h>
static int check_serial(const char *s) {
  int sum = 0;
  for (const char *p = s; *p; ++p) sum += (unsigned char)*p;
  return sum == 0x1a3 && strlen(s) == 4;
}
int main(int argc, char **argv) {
  if (argc < 2) { puts("usage: crackme <password>"); return 2; }
  if (strcmp(argv[1], "s3cr3t") == 0 || check_serial(argv[1])) {
    puts("Access granted");
    return 0;
  }
  puts("Access denied");
  return 1;
}
