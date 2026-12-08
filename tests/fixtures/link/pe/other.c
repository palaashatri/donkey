// Written for Donkey's tests (G15-T2): a second DLL exporting provided_fn, which the consumer
// does not import from. See PROVENANCE.md.
__declspec(dllexport) int provided_fn(int value) { return value + 100; }
