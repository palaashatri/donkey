// Written for Donkey's tests (G15-T2): calls a function of a DLL through the IAT, calls one
// through a MinGW import thunk, and reads an imported data pointer without calling it. See
// PROVENANCE.md.
__declspec(dllimport) int provided_fn(int value);
__declspec(dllimport) int provided_value;
int provided_thunk_fn(int value);  // no dllimport: the linker makes a jmp thunk for it

int use_provided(int value) { return provided_fn(value) + provided_value; }

int use_thunk(int value) { return provided_thunk_fn(value); }

int main(void) { return use_provided(3) + use_thunk(2); }
