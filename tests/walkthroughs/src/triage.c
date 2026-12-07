#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static const char *kUrl = "http://updates.example.invalid/payload.bin";
static void beacon(const char *host) { printf("beacon to %s\n", host); }
static int persist(void) {
  const char *home = getenv("HOME");
  char path[256];
  snprintf(path, sizeof path, "%s/.cache/svc.sh", home ? home : "/tmp");
  FILE *f = fopen(path, "w");
  if (!f) return -1;
  fputs("#!/bin/sh\necho hi\n", f);
  fclose(f);
  return 0;
}
static void run_cmd(const char *c) { system(c); }
int main(int argc, char **argv) {
  if (argc > 1 && strcmp(argv[1], "run") == 0) { run_cmd("true"); }
  beacon(kUrl);
  return persist();
}
