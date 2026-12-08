// Written for Donkey's tests (G15-T2): a DLL the consumer imports from. See PROVENANCE.md.
__declspec(dllexport) int provided_value = 7;

__declspec(dllexport) int provided_fn(int value) { return value + 1; }

__declspec(dllexport) int provided_thunk_fn(int value) { return value + 2; }
