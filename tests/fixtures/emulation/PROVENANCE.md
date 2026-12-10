# Emulation fixtures

## `writable-store-x86_64.raw`

A 512-byte raw x86-64 image written for this repository (G27-T2). Loaded at
base `0x1000` (`--raw --arch x86_64 --base 0x1000 --entry 0x1000`), the entry
function stores `0x41` to the quad at file offset `0x100` (address `0x1100`),
loads it back, and returns it. The hand-encoded bytes are:

    48 c7 c0 41 00 00 00   mov rax, 0x41
    48 89 05 f2 00 00 00   mov [rip+0xf2], rax   ; 0x1100
    48 8b 05 eb 00 00 00   mov rax, [rip+0xeb]   ; 0x1100
    c3                     ret

`writable-store.s` is the same code in assembly (linked at `0x1000`, the data
quad sits at offset `0x100`); the displacements above are the encodings for
that layout. The rest of the file is zero. The fixture SHA-256 is
`f31369da13159577cfcd612af1be68180ebdbb1cfbfee655a5440acc11d75a8c3`.

Used by `cli.emulate_writable_image_json` (with `--writable-image` the store
lands in the emulation copy, is reported in `memory_writes`, and the fixture
hash is unchanged; the check script `cmake/checks/check_emulate_writable.cmake`
verifies the hash before and after) and by
`cli.emulate_readonly_image_stops` (without the flag the same store stops
with `ir.eval_memory`).

## `debug-stop-x86_64.elf`

A hand-built 4320-byte ELF64 x86-64 executable written for this repository
(G27-T4). One `PT_LOAD` maps the file at `0x100000000`; the `.text` section
at `0x100001000` holds the entry function, whose bytes at file offset
`0x1000` are:

    48 8b 04 24   mov rax, [rsp]
    48 01 f8      add rax, rdi
    c3            ret

The entry address is the mock debug adapter's entry stop
(`MockDebugAdapter`: static base `0x100000000`, entry at +`0x1000`), so
`donkey-cli debug launch <fixture> --mock --emulate-at-stop --json` starts
the emulation at a real (simulated) stop whose registers (`rdi` = 0) and
stack bytes (`00 01 02 ...` at `rsp`) are deterministic, and returns
`0x0706050403020100` -- the same value a direct `emulate` with `rsp` preset
and that stack quad mapped returns. The fixture SHA-256 is
`497146d59e809d67cde2d6c995bdd9ee48f84128c65e247be0d12dd1a0d022ba`. Used by
`cli.debug_launch_emulate_mock_json`.
