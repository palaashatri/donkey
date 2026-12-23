# procs-body-w49 findings - six deeper processor callees

Worker: procs-body-w49. Scope: one previously undocumented callee each for **arm, mips, z80, ppc, avr, 78k0** (procs image base 0x130000000).

Method: private Ghidra 12.2 project `zerg-work\procs-body-w49\ghidra` (project `w49`), the six DLLs imported with `-noanalysis`, functions decompiled on demand by address with `DecompileSelected.java`. Raw decompilations are kept in `zerg-work\procs-body-w49\out\<module>\`; the six chosen ones are copied to `ida-re\evidence\procs-w49\`.

Novelty: every chosen address below returned **zero occurrences** when grepped across the report `ida-re\report\ida-pro-reverse-engineering.md` and all `ida-re\evidence\*.md` files at the time of writing (call sites in older dumps were checked one by one; none of the six was ever documented).

| module | chosen callee | parent (already documented) | context | trap |
|---|---|---|---|---|
| arm | FUN_130011390 @ 0x130011390 | FUN_130008a50 (F558) -> FUN_130008b30 | operand materializer, case 0 | none |
| mips | FUN_130018920 @ 0x130018920 | notifier FUN_13001e4c0 (F416) | notifier call, line 145 | none |
| z80 | FUN_130007080 @ 0x130007080 | notifier FUN_130006160 (F416/F526) | notify case 0x5e | none |
| ppc | FUN_130012250 @ 0x130012250 | notifier FUN_130024720 (F416) | notifier call, line 183 | none |
| avr | FUN_130005140 @ 0x130005140 | notifier FUN_130003920 (F416) | notify case 0x5e | none |
| 78k0 | FUN_130002dd0 @ 0x130002dd0 | decoder FUN_130001030 (F532) | 7 call sites | none |

---

## arm - FUN_130011390 @ 0x130011390

Call path: `FUN_130008a50` (ARM assembler decode helper, F558) calls `FUN_130008b30` (operand materializer) which in its case 0 calls `FUN_130011390(op, param_5, param_6, param_4 + 0x10, param_4 + 0x30)`.

Behavior (observed):
1. `FUN_130010460(regno)` - register-descriptor lookup; a 0 result returns false.
2. The descriptor is resolved through the context vtable `(**(code **)*param_3)(param_3, desc, op)` to a record pointer; `*param_5 = (record - op) >> 5` - the record index in a **0x20-byte-stride** table.
3. If the destination record differs from the resolved one, it is synchronised: the id dword at record+0, the name pointer at record+8 and the length at record+0x10 are copied into dest+0/+8/+0x10 (the name is duplicated with the qalloc thunk 0x130055ba4 and memcpy thunk 0x1300575d2, the old buffer released with 0x130055acc; dest+0x18 gets the length too).
4. Returns true iff the destination id (dest+0) is >= 0.

Offsets: resolved record `{+0:int id, +8:char *name, +0x10:int len}`, stride 0x20; destination `{+0:int id, +8:char *name, +0x10:int len}`.

Trap paths: none - no `interr`/`swi` in the body. Failure is the silent false return when the descriptor lookup misses; the only other exception source is the heap allocation, which has no explicit check here.

## mips - FUN_130018920 @ 0x130018920

Call path: notifier `FUN_13001e4c0` line 145: `FUN_130018920(param_1, *param_3, param_3[1], param_3[2])`.

Behavior: register-name resolver.
- Empty/NULL name returns 0.
- It walks the module's register table: object at `proc+0x10`, entry **count at +0x40 (int)**, array of qword descriptors at **+0x38**.
- Match rule: `_stricmp(name, entry) == 0`, or - when the user name does not start with `$` and the entry does - `_stricmp(entry + 1, name) == 0`. So the netnode-style `$` prefix on a register name is optional.
- On a match it writes a class word into `*param_3`: `0x40 << 0x10` for index < 0x20 or index == 0x40, `0x20 << 0x10` for 0x20 <= index < 0x40, `0x40 << 0x10` for index > 0x40; it writes the descriptor qword `array[i]` into `*param_2` and returns 1.

Offsets: proc+0x10 register-info object, +0x38 descriptor array, +0x40 count; output spec dword high half = class 0x20/0x40.

Trap paths: none - no `interr`/`swi`; no match returns 0.

## z80 - FUN_130007080 @ 0x130007080

Call path: notifier `FUN_130006160` notify case 0x5e: `FUN_130007080(*param_3)`.

Behavior: one-time registration helper (MSVC thread-safe static-init idiom).
1. Builds a 0x13-byte name string in a local qstring `{ptr, len, cap}`: 0x12 bytes copied from `.rdata` 0x13000ddc8 plus a NUL, via qalloc thunk 0x130007314 and memcpy 0x130008432.
2. Duplicates it into a second buffer (0x13000730e/0x130008438) and frees the first (0x13000729c).
3. Fills a 0x2c-byte stack record passed to the registration call: `+0` the notify argument, `+8` second-buffer pointer, `+0x10` length, `+0x18` length again, `+0x20 = -1`, `+0x24 = 2`, `+0x28 = 3`.
4. TLS guard: the per-thread int at `GS:[0x58] + __tls_index*8` compared with guard dword `0x130010164`; `FUN_1300075b0` locks, if the guard is -1 `FUN_130007984(&UNK_130008620)` constructs and `FUN_130007544` releases.
5. Calls `func_0x1300073c8(&record, uRam_130010140, 0x130010090, 0, 0)` - a registration/dispatch taking the record, a global handle and a static table (inferred).
6. Frees the second buffer.

Offsets: guard 0x130010164, handle global 0x130010140, table 0x130010090, name literal 0x13000ddc8 (0x12 bytes).

Trap paths: none in this body (no `interr`/`swi`).

## ppc - FUN_130012250 @ 0x130012250

Call path: notifier `FUN_130024720` line 183: `FUN_130012250(param_1, *param_3, param_3[1], (int)param_3[2])`.

Behavior: operand/branch classifier that fills a 3-dword result record `param_2`.
- Reads an instruction field `func_0x1300317bb(*param_3, 2)`; `(field & 0x3f) == 1` returns true immediately.
- If the option probe `FUN_130016b50(param_4)` is set: the EA `func_0x1300317af(0, *param_3, 0)` must be valid (not 0 / -1); a local struct initialised by `FUN_13000dec0` is classified by `FUN_130010290`, its buffers released twice with `func_0x130031551`, and the result is `== 1`.
- Else `FUN_13001b4d0(proc, param_3)` non-zero returns false; when `FUN_130023620(proc) == 9`, `FUN_1300130d0(proc, param_3, &rec)` produces the record: 0 copies it to `param_2` (`func_0x130031785`), otherwise `param_2` is cleared and `[0] = 3`, `[2] = 3`; the record is freed and true returned.
- Otherwise the immediate size `func_0x1300317af(0, *param_3, 0)` is taken. With `func_0x130031509(0x43, 0x20)` and `FUN_1300165d0(param_3)` it emits type 0x24 through `FUN_130010770`, with the mask `(*(proc+0x20)+0x10) >> 3 & ((size+7) >> 3)`; a 9-nibble field with size > 8 emits `FUN_13001f1c0(param_2, 0x25, 0x24)`. When `size == func_0x130031509(3,4)*8 + 8` it emits `(4,3)`. The fallback clears the record and sets `[2] = 3`, `[0] = 3`.

Offsets: `proc+0x20` = address-space object, its `+0x10` = address mask; result record dwords at `+0` (type) and `+8` (sub-type).

Trap paths: none - no `interr`/`swi` in the body; every branch returns a bool.

## avr - FUN_130005140 @ 0x130005140

Call path: notifier `FUN_130003920` notify case 0x5e: `FUN_130005140(*param_3)`.

Behavior: the same one-time registration template as z80's FUN_130007080.
1. 0x13-byte name from `.rdata` 0x130008a50 (0x12 bytes + NUL), qalloc thunk 0x130005366, memcpy 0x13000658c.
2. Second buffer via 0x1300053c6/0x130006598, first freed with 0x130005360.
3. Same 0x2c-byte record: `+0` notify argument, `+8` name pointer, `+0x10`/`+0x18` length, `+0x20 = -1`, `+0x24 = 2`, `+0x28 = 3`.
4. TLS-guarded init at guard dword `0x13000b1f4` (lock FUN_130005710, constructor FUN_130005ae4(&UNK_1300067a0), unlock FUN_1300056a4).
5. `func_0x130005528(&record, uRam_13000b180, 0x13000b0c0, 0x13000b090, 2)` - same call shape as z80, one argument differs (2 instead of 0,0).
6. Frees the second buffer.

Offsets: guard 0x13000b1f4, handle 0x13000b180, tables 0x13000b0c0 / 0x13000b090, literal 0x130008a50.

Trap paths: none (no `interr`/`swi`).

Cross-module result: z80 and avr compile the **same registration helper** from one source template; only the guard/handle/table addresses and one final argument differ. This extends the cross-family reuse pattern already seen for the modmerge registration (F546/F575) and the sreg annotator (F575).

## 78k0 - FUN_130002dd0 @ 0x130002dd0

Call path: main 78k0 decoder `FUN_130001030` (F532), seven call sites (e.g. line 290/294/298 with the SFR table, 567/574/578 for `param_1+0x28`, 585 for `param_1+0x50`).

Behavior: fills one operand record `param_2` for the current instruction:
- `+2` = current opcode byte (`proc+0x1a`)
- fetch the next code byte (import thunk 0x130005378)
- `+1` = 8
- `+0x10` = fetched byte + 0xff00 (the SFR address-space base)
- `+8` = `param_3 & 7` (register field)
- `+0x20` = 0x20 (operand type tag)

Its sibling FUN_130002d70 writes the same layout but `+0x10 = 0xff00/0xfe00 + byte` and `+0x20 = 8 or 0x40`, so the record is `{+1: width, +2: opcode, +8: register, +0x10: address, +0x20: type}`.

Trap paths: none - pure field stores, no `interr`/`swi`, no failure return.
