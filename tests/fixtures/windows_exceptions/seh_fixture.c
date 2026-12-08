/* Fixture for the PE x64 exception-data reader (G23-T5): a C function with a
   __try/__except around a call, whose UNWIND_INFO handler is __C_specific_handler
   and whose .xdata holds a scope table. Own source; built with MSVC cl (see
   README.txt). */
#include <windows.h>
#include <excpt.h>

__declspec(noinline) int may_fail(int x) { return 100 / x; }

__declspec(noinline) int seh_protected(int x) {
  __try {
    x = may_fail(x);
  } __except (GetExceptionCode() == EXCEPTION_INT_DIVIDE_BY_ZERO ? EXCEPTION_EXECUTE_HANDLER
                                                               : EXCEPTION_CONTINUE_SEARCH) {
    x = 42;
  }
  return x;
}

int main(void) { return seh_protected(1); }
