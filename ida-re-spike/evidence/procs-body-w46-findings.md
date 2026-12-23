# procs-body-w46 findings - one deeper notifier callee for six processor modules

Worker: procs-body-w46. Scope: **st20, st7, st9, z8, m16c, h8500** (all under
`C:\Program Files\IDA Professional 9.3\procs\`). Private Ghidra 12.2 project:
`C:\Users\palaa\code\zerg-work\procs-body-w46\ghidra-procs46` (project `procs46`, six DLLs imported with
`-noanalysis`, analyzed once each). Decompiled output under `...\procs-body-w46\decomp\<module>\`, run
logs under `...\procs-body-w46\logs\`. All addresses are image-base-relative (PE base 0x130000000) and
are only meaningful inside their own module.

Method: the slot-[0] notifier of each module was decompiled first, then one direct callee from its
switch that no earlier wave documented was decompiled with DecompileSelected.java. Every chosen
address was grepped over all of `ida-re` before it was picked; collisions found while screening
(`0x130001fa0`, `0x130003cf0`, `0x1300045a0`, `0x130011e80`, `0x130010640`, `0x130004740`,
`0x130002f80`, `0x130001460`, `0x130001700`, `0x130002c10`, `0x130001d90`, `0x1300040f0`,
`0x130007f40`) were rejected for that reason. Each section records the notify case, behavior,
offsets and trap paths.

## st20 - notifier FUN_130002070, chosen **FUN_130001930 @ 0x130001930** (notify case 0xe)

- Behavior: segment-name annotation for the listing. `param_1` is the outctx, `param_2` the segment.
  If `is_spec_segm(*(byte *)(seg+0xb8))` is false (the segment type byte says it is not a synthetic
  segment) it fetches the name with `get_segm_name(&qstr, seg, 1)`, substitutes the empty string
  `DAT_130006ce1` when the name length is zero, and emits `section %s` through
  `FUN_1300016a0(outctx, "section %s", name, param_4)`; the qstring is then freed. Special segments
  are skipped entirely (no output).
- Offsets: segment record type byte `+0xb8`; local qstring triple `{ptr, len, cap}`; outctx is
  `param_1` (format helper `FUN_1300016a0` is the only consumer of its state here).
- Trap paths: none - no `interr`/`swi`; the only failure mode is the silent skip of special segments.
- Evidence: `decomp\st20\dll_0x130002070_130002070_st20.dll.c`,
  `dll_0x130001930_130001930_st20.dll.c`.

## st7 - notifier FUN_130002d80, chosen **FUN_130003c60 @ 0x130003c60** (notify case 0x5e)

- Behavior: modmerge handler registration. `param_1` is the merge object passed in. It builds a
  0x13-byte qstring holding `"Processor specific"` (reserve 0x13, `memmove` 0x12 bytes, NUL at
  +0x12), deep-copies it with `qalloc_or_throw`/`memcpy`, and fills a registration record:
  `+0 = param_1`, `+0x20 = -1`, `+0x24 = 2`, `+0x28 = 3`. It then runs the TLS once-init guard
  `DAT_13000a164` which registers the finalizer `LAB_1300051e0` with `atexit`, and calls
  `create_std_modmerge_handlers(&record, DAT_13000a140, &PTR_PTR_13000a090, 0, 0)`. The copied
  string is freed at the end.
- Offsets: module-data global `DAT_13000a140`; handler table `PTR_PTR_13000a090`; TLS guard
  `DAT_13000a164`; record fields `+0x20/-0x24/-0x28 = -1/2/3`; atexit target `LAB_1300051e0`.
- Trap paths: no `interr`/`swi`; the allocation-failure path is `qalloc_or_throw` (throws, by name).
- Note: `0x130003c60` also appears in earlier evidence for **other modules** (procs-body-w20/w33);
  this section documents st7's own function.
- Evidence: `decomp\st7\dll_0x130002d80_130002d80_st7.dll.c`,
  `dll_0x130003c60_130003c60_st7.dll.c`.

## st9 - notifier FUN_130006f80, chosen **FUN_130006df0 @ 0x130006df0** (notify cases 5 and 0x56)

- Behavior: re-applies the saved ioport configuration. Reads the register print style with
  `netnode_altval(proc+0x78, -1, 0x41)` into `proc+0x1244` - the same field the case-8 options
  dialog writes (values 1/2/4 = decimal/hex/binary, the three radix names of F480). Reads the device
  string with `netnode_qsupstr(*(proc+0xd8), proc+0x88, -1, 0x53)`. If it is non-empty and not
  `"NONE"`: query the cfg name through ioport vtable `+0x48` (0x104 buffer), clear the enabled qword
  `+0xc0`, call predicate vtable `+0x10`, zero mode `+0xd0`, free the old record vector
  (`+0xa0`/`+0xb0` via `FUN_130007d70` + `qfree`), then
  `read_ioports(proc+0xa0, proc+0x88, cfg, {PTR_FUN_13000ef10, ioport})`. When mode bit 0 is set and
  count `+0xa8 != 0` it walks the 0x58-byte records and calls vtable `+0x20(port, name, comment)`,
  substituting `""` for absent name/comment strings.
- Offsets: processor `+0x78` netnode, `+0xd8` netnode manager, `+0x88`/`+0x90` device string,
  `+0xa0` record vector, `+0xa8` count, `+0xb0` capacity, `+0xc0` enabled qword, `+0xd0` mode dword,
  `+0x1244` print style. Record (0x58 bytes): `+0` port EA, `+8`/`+0x10` name ptr/len,
  `+0x20`/`+0x28` comment ptr/len. Ioport vtable slots `+0x10`, `+0x20`, `+0x48`.
- Trap paths: none - no `interr`/`swi`; only the `/GS` stack-cookie check, with `NONE`/empty string as
  the silent early exit.
- Evidence: `decomp\st9\dll_0x130006f80_130006f80_st9.dll.c`,
  `dll_0x130006df0_130006df0_st9.dll.c`.

## z8 - notifier FUN_130003950, chosen **FUN_130002c90 @ 0x130002c90** (notify case 0xe)

- Behavior: segment-relative offset annotator. `param_3` is the segment EA; it calls
  `get_segm_name(&qstr, seg, 1)` and prints through `FUN_130002600(outctx, fmt, ...)` with the packed
  format descriptor at `DAT_1300079b0`, whose bytes are
  `01 04 "segment %s" 02 04 00 00` (two tagged fragments, the same 01/02 tag encoding as the
  H8/500 table of F442); an empty segment name is replaced by the empty string at `0x1300079fb`
  (verified: zero bytes there). Then, if `outctx[2]` (qword at +0x10, the current EA) minus
  `get_segm_base(seg)` is nonzero, it formats that delta with `btoa64(buf, 0x88, delta, 0)` and prints
  `"%s %s"` with the processor name pointer at `procdesc+0x20` and the number string.
- Offsets: outctx EA at qword index 2 (`+0x10`); processor descriptor `*(mod+0x18)`, name pointer
  `+0x20`; segment base via `get_segm_base`; packed-format descriptor at `0x1300079b0`.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `decomp\z8\dll_0x130003950_130003950_z8.dll.c`,
  `dll_0x130002c90_130002c90_z8.dll.c`.

## m16c - notifier FUN_130011050, chosen **FUN_1300102e0 @ 0x1300102e0** (notify case 0x13, via thunk)

- Behavior: operand printer. `param_1` is the outctx, `param_2` the operand record. If the
  presence byte `op+0x21` is set: when the processor sub-type `procmod+0x1ec == 6` and the type
  byte `op+1 == 1` it takes the "special register" path, otherwise it emits `0x5b` (`[`) first and
  closes with `0x5d` (`]`) at the end. Switch on `op+1`:
  0 = nothing; 1 = register name from the bank `procdesc+0x38` indexed by `u16@op+6` (out tag
  `0x130000021`, plus char `0x42` on the special path); 2/6/7 = data address
  `qword@op+0x10 + calc_dataseg(proc+0x1c, *op, -1)*0x10` printed via vtable `+0x70`, and on failure
  it emits `0x12`, prints the value in hex via `+0x60(base 0x10)`, emits `0x12` and calls
  `remember_problem(2, outctx[0x1e], 0)`; 3 = `[` register `]`; 4 = `FUN_13000f950` then vtable
  `+0x10(op, value)` then the bracket form; 5 = SFR-name path: if `procmod+0x215` is enabled and
  `FUN_130010e30(procmod, outctx[0x28], dword@op+8)` returns a non-empty name, print it with tag
  `0x22`, else `#` plus the value through `+0x10`; 8 = emit `char (&DAT_130016530)[qword@op+8]`;
  9 = register-list mask `u16@op+8`, table `DAT_130016538` (or `DAT_130016558` when sub-type 6),
  starting bit `(subtype==6)+7` and rotating down to 0, `','` between entries, each name with tag
  `0x21`; 0xa = if `outctx` byte `+0xfe` has bit 0x10 emit `0x43`; default = return 0.
- Offsets: operand record `+1` type, `+6` u16, `+8` qword, `+0x10` qword, `+0x21` presence byte;
  outctx qword 0x4d (`+0x268`) = procmod, qword 0x4e (`+0x270`) = processor descriptor, qword 0x1e
  (`+0xf0`) = EA argument for `remember_problem`, byte `+0xfe` flags; procmod `+0x1ec` sub-type,
  `+0x215` SFR-names flag; procdesc `+0x38` register bank; processor `+0x1c` dataseg base.
  Outctx vtable slots `+0x10`, `+0x18`, `+0x30`, `+0x38`, `+0x40`, `+0x60`, `+0x70`.
- Trap paths: no `interr`/`swi`; the address-print failure path is the problem channel
  (`0x12` markers + `remember_problem(2, ...)`), and an unknown type returns 0.
- Evidence: `decomp\m16c\dll_0x130011050_130011050_m16c.dll.c`,
  `dll_0x1300102e0_1300102e0_m16c.dll.c`.

## h8500 - notifier FUN_130003db0, chosen **FUN_130003480 @ 0x130003480** (notify case 0x12)

- Behavior: outctx flag-driven format-fragment selector. It reads the flags dword at
  `outctx+0xfc` and, for the first matching bit, tail-calls vtable slot `+0x110(outctx, 8, token)`
  and returns: bit 1 -> `".b"`, bit 2 -> `".w"`, bit 0x40 -> `"/f"`, bit 0x80 (sign) -> `"/ne"`,
  else bit 8 -> `"/eq"` or a null token. The tokens are NUL-terminated 4-byte strings packed in
  .rdata at `0x130006f34` (`".b"`), `0x6f38` (`".w"`), `0x6f3c` (`"/f"`), `0x6f40` (`"/ne"`),
  `0x6f44` (`"/eq"`); `0x6f48` begins `".text"` - a shared token bank, not five separate literals.
- Offsets: outctx flags `+0xfc` (bits 0, 1, 6, 7, 8 tested), vtable slot `+0x110`, constant second
  argument 8.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `decomp\h8500\dll_0x130003db0_130003db0_h8500.dll.c`,
  `dll_0x130003480_130003480_h8500.dll.c`.

## Cross-checks

- All six chosen callees are distinct notify cases from earlier waves' picks for these modules:
  0xe (st20), 0x5e (st7), 5/0x56 (st9), 0xe (z8), 0x13 (m16c), 0x12 (h8500).
- Address grep over all `ida-re` evidence: `0x130001930`, `0x130006df0`, `0x130002c90`,
  `0x1300102e0`, `0x130003480` are absent everywhere; `0x130003c60` appears only for other
  modules (noted in its section).
- Trap survey: none of the six chosen callees contains `interr` or `swi`, so this wave adds no trap
  code; the documented trap map is unchanged. Only the m16c `remember_problem(2, ...)` and the st7
  `qalloc_or_throw` allocation path are non-returning/problem-reporting routes.
- The m16c callee is reached through `thunk_FUN_1300102e0` in the notifier's case 0x13; the thunk
  symbol could not be resolved by name, so the target was decompiled by address.
