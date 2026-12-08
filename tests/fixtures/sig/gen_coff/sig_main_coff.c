/* The program the COFF signature tests match against libsigfuncs_coff.a (G09-T2). The library's
   source is ../gen/sigfuncs.c. Written for this repository. */

int sig_add(int a, int b);
int sig_mul(int a, int b);
int sig_lookup(int i);
int sig_call_external(int x);

int sig_external(int x) { return x - 1; }

int main(void) {
  return sig_add(sig_mul(2, 3), sig_lookup(1)) + sig_call_external(4);
}
