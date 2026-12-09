// Fixture for the PE x64 exception-data reader (G23-T5): a C++ function with a
// try and two catches, whose UNWIND_INFO handler is __CxxFrameHandler3 and whose
// .xdata holds a FuncInfo (try block map, handler array, RTTI type descriptors).
// Own source; built with MSVC cl (see README.txt).
struct MyError {
  int code;
};

__declspec(noinline) int thrower(int x) {
  if (x > 3) {
    throw MyError{x};
  }
  return x * 2;
}

__declspec(noinline) int catcher(int x) {
  try {
    return thrower(x);
  } catch (const MyError& error) {
    return error.code;
  } catch (...) {
    return -1;
  }
}

int main() {
  return catcher(5);
}
