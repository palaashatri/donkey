# Provenance: firmware fixtures (G30-T3)

Every file in this directory is **synthetic and hand-written for this
repository**. No vendor firmware image, linker script, CMSIS header or SVD
file was fetched, copied or committed, and none is needed:

- `firmware.bin` is written by `make_sample_firmware.py`, a deterministic
  generator written for this repository (64 vector-table words, then filler;
  the code bytes are never asserted decoded — Thumb decoding/lifting is G13
  and is not done). Its layout is documented in its docstring and mirrored
  by `tests/unit/firmware_test.cpp`.
- `memory_map.txt` is a hand-written user memory map (flash `0x08000000`,
  RAM `0x20000000`) in the `fwmap` grammar of `src/binary/firmware.cpp`.
- `device.svd` is a hand-written tiny CMSIS-SVD subset sample with invented
  peripheral names (`DEMO_UART`, `DEMO_TIMER`). SVD element names follow the
  public CMSIS-SVD schema documents (Arm), reimplemented in Donkey's own
  words; nothing from a vendor file is vendored, and Donkey bundles no SVD.
- `bad_memory_map.txt` is a deliberately invalid map (unknown directive) for
  the CLI refusal test.

Regenerate the binary with:

```
python tests/fixtures/firmware/make_sample_firmware.py
```

Copies and truncations of `memory_map.txt` and `device.svd` under
`tests/fuzz/corpus/memory_map/` and `tests/fuzz/corpus/svd/` are seeds for
`fuzz_memory_map` and `fuzz_svd`.
