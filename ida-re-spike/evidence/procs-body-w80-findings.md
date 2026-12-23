# procs-body-w80 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w80 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(under `C:\Program Files\IDA Professional 9.3\procs\`), one callee of an already-documented body that
has no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w80/ghidra` (`procsbodyw80`; six programs,
`-noanalysis` imports, then one analysis pass each, 8 GB heap, JDK 25.0.5.103), decompiled by address
with `ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w80\decomp\<module>\`. Every chosen address was screened against an index of all
address-bearing lines of the report and every `ida-re\evidence` text file (`scripts\corpus.py`), and
each parent was checked to be documented for its own module (`scripts\paircheck.py`). Addresses are
image-base-relative (PE base 0x130000000) and only meaningful inside their own module.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | FUN_130002920 (main-table [1], F490) | **0x130002790** |
| st9 | FUN_130006ab0 (main-table [1], F480) | **0x1300068e0** |
| st20 | FUN_130001930 (segment annotator, F604) | **0x1300016a0** |
| z8 | FUN_1300011e0 (decoder, F532) | **0x130001100** |
| m740 | FUN_130002360 (main-table [1], F448) | **0x1300021d0** |
| m7700 | FUN_130002c10 (operand dispatcher, F686) | **0x130002e80** |

## st7 - FUN_130002920 (F490) -> chosen FUN_130002790 @ 0x130002790

- Behavior: sub-object destructor (MSVC scalar-deleting-destructor template). It stores vtable
  `PTR_FUN_1300077f8` at `+0`, then releases three member groups with `qfree`:
  `[7]` (also zeroing `[8]` and `[9]`), `[4]` after running the sub-destructor `FUN_1300037c0(ptr+4, 0)`
  (also zeroing `[6]`), and `[1]` (also zeroing `[2]` and `[3]`). Each group is skipped when its head
  qword is already NULL.
- Offsets: vtable `+0`; member groups at qword indices 1-3 (bytes `+8..+0x1f`), 4-6
  (`+0x20..+0x37`), 7-9 (`+0x38..+0x4f`).
- Call site: `FUN_130002920(param_1, flags)` calls it on `param_1 + 0x10` (byte offset `+0x80`) - the
  parent is itself the deleting destructor of the enclosing object: it sets vtable
  `PTR_LAB_1300077c8`, calls `remove_event_listener(param_1)`, and on `flags & 1` frees the object
  unless `flags & 4` is set, in which case it goes through `_guard_check_icall`.
- Trap paths: none - no `interr`/`swi`, no stack cookie in either body.
- Twin: identical template in st9 FUN_1300068e0 and m740 FUN_1300021d0 (below) - one shared source
  template across three processor DLLs, same shape as the earlier cross-module twins (F546, F575).
- Collision check: 0x130002790 has zero hits in the report and all evidence files.
- Evidence: `decomp/st7/dll_0x130002790_130002790_st7.dll.c`, parent
  `dll_0x130002920_130002920_st7.dll.c`.

## st9 - FUN_130006ab0 (F480) -> chosen FUN_1300068e0 @ 0x1300068e0

- Behavior: the same sub-object destructor template as st7 FUN_130002790. vtable
  `PTR_FUN_13000ef20` at `+0`; frees member groups `[7]`/`[8]`/`[9]`, `[4]` via sub-destructor
  `FUN_130007d70(ptr+4, 0)` then `qfree` (zeroing `[6]`), and `[1]` (zeroing `[2]`/`[3]`).
- Offsets: vtable `+0`; groups at `+8..+0x1f`, `+0x20..+0x37`, `+0x38..+0x4f` (same layout as st7).
- Call site: parent FUN_130006ab0 calls it on `param_1 + 0x10` (`+0x80`). The parent differs from the
  st7/m740 twins in one extra leading block: it first frees `param_1[0x244]` (byte `+0x1220`) with
  `FUN_130007eb0(ptr+0x244, 0)` + `qfree`, zeroing `[0x246]`; then it stores vtable
  `PTR_LAB_13000eef0`, calls `remove_event_listener(param_1)`, and applies the same
  `flags & 1` / `flags & 4` / `_guard_check_icall` delete logic.
- Trap paths: none - no `interr`/`swi`, no stack cookie in either body.
- Collision check: 0x1300068e0 has zero hits in the report and all evidence files.
- Evidence: `decomp/st9/dll_0x1300068e0_1300068e0_st9.dll.c`, parent
  `dll_0x130006ab0_130006ab0_st9.dll.c`.

## st20 - FUN_130001930 (F604) -> chosen FUN_1300016a0 @ 0x1300016a0

- Behavior: variadic message forwarder. It spills the two variadic qwords to
  `local_res18`/`local_res20` and tail-calls outctx vtable slot `+0xa8` with the fixed message kind
  `4`: `(*(*ctx + 0xa8))(ctx, 4, fmt, &args)`. The format string is passed through untouched.
- Offsets: `ctx` vtable at `+0`, slot `+0xa8` = message emitter; message-kind constant 4.
- Call site: parent FUN_130001930 (notify 0xe) calls it with `"section %s"`, the segment name and its
  own 4th argument. The parent first skips special segments (`is_spec_segm(*(seg + 0xb8))`), builds a
  qstring with `get_segm_name(&name, seg, 1)`, substitutes the default string `DAT_130006ce1` when the
  qstring length is 0, prints, then frees the qstring.
- Twin: m740 FUN_130001970 (documented in F705/w79) is the same `+0xa8`/kind-4 wrapper at a different
  address - another cross-module shared implementation.
- Trap paths: none - no `interr`/`swi`, no stack cookie.
- Collision check: 0x1300016a0 has 3 hits, all call-site mentions
  (procs-body-w21-findings.md line 87 is another DLL's numeric collision; procs-body-w46-findings.md
  lines 24 and 27 are the st20 "section %s" call site); no section anywhere.
- Evidence: `decomp/st20/dll_0x1300016a0_1300016a0_st20.dll.c`, parent
  `dll_0x130001930_130001930_st20.dll.c`.

## z8 - FUN_1300011e0 (F532) -> chosen FUN_130001100 @ 0x130001100

- Behavior: effective-address builder for one operand record, driven by the Z8 register pointer
  (sreg 0x22, the value printed as `.rp` by z8 FUN_1300028c0 in F609). Args:
  `(insn_ctx, op_record, index, flag4, flag5)`.
  - If `flag4 != 0`, sets `op_record+5 = 1`.
  - Reads `rp = get_sreg(*(insn_ctx + 0x10), 0x22)` (0 when the sreg lookup returns -1).
  - `rp == 0`: short form - `*(u16 *)(op + 6) = (-(flag4 != 0) & 0x10) + index`, type `1`
    (type `9` when `flag5 != 0`).
  - `rp != 0`: bank arithmetic - when the low nibble is 0 and bits 8-11 are non-zero:
    `addr = ((bits4_7 * 0x10 + 0xff + bits8_11) * 0x10) + index` (only if bits 8-11 != 0 and
    bits 4-7 < 0xf); otherwise `addr = index + (rp & 0xf0) + ((rp & 0xf) << 8)`. The 64-bit
    address is stored at `op + 0x10`, type `2` (type `8` when `flag5 != 0`).
  - The chosen type byte is written to `op + 1`.
- Offsets: op record `+1` type, `+5` flag, `+6` u16 short address, `+0x10` qword address;
  `insn_ctx + 0x10` = proc/state pointer; sreg 0x22.
- Call site: parent FUN_1300011e0 case 0x93 calls it with `(insn, insn+0x28, next_byte >> 4, 0,
  bVar8 != 2)` and afterwards marks `insn+0x55 = 1` and re-reads sreg 0x22.
- Trap paths: none in this body - no `interr`/`swi`, no cookie (the parent's trap paths are covered by
  F532).
- Collision check: 0x130001100 has 3 hits, all about other DLLs' same-numbered functions
  (procs-body-w23-findings.md line 51, procs-body-w77-findings.md lines 37/41 - st7's 69-byte
  0x130001100). Cross-DLL numeric collision only; no z8 section exists.
- Evidence: `decomp/z8/dll_0x130001100_130001100_z8.dll.c`, parent
  `dll_0x1300011e0_1300011e0_z8.dll.c`.

## m740 - FUN_130002360 (F448) -> chosen FUN_1300021d0 @ 0x1300021d0

- Behavior: the same sub-object destructor template as st7 FUN_130002790 / st9 FUN_1300068e0.
  vtable `PTR_FUN_130006230` at `+0`; frees `[7]` (zeroing `[8]`/`[9]`), `[4]` via sub-destructor
  `FUN_130003020(ptr+4, 0)` then `qfree` (zeroing `[6]`), and `[1]` (zeroing `[2]`/`[3]`).
- Offsets: vtable `+0`; groups at `+8..+0x1f`, `+0x20..+0x37`, `+0x38..+0x4f`.
- Call site: parent FUN_130002360 calls it on `param_1 + 0x10` (`+0x80`), then sets vtable
  `PTR_LAB_130006200`, calls `remove_event_listener(param_1)` and applies the same
  `flags & 1` / `flags & 4` / `_guard_check_icall` delete logic as the st7/st9 twins.
- Trap paths: none - no `interr`/`swi`, no stack cookie in either body.
- Collision check: 0x1300021d0 has 3 hits, all mere `LAB_1300021d0` labels inside an unrelated
  decompile (procs-body-w18-decomp/dll_0x130001960_130001960.c); no section anywhere.
- Evidence: `decomp/m740/dll_0x1300021d0_1300021d0_m740.dll.c`, parent
  `dll_0x130002360_130002360_m740.dll.c`.

## m7700 - FUN_130002c10 (F686) -> chosen FUN_130002e80 @ 0x130002e80

- Behavior: bracketed-operand emitter used by the operand dispatcher's case 4. It switches on the
  flag byte at `op+0x20`:
  - bit 2 set: `(` (0x28) via vtable `+0x18`, base operand print `FUN_130002d80(ctx, op, 0)`,
    `,` (0x2c), a space (0x20) via `+0x58` unless the config byte `*(ctx[0x4f] + 4) & 2` is set,
    then the opcode-string-table name `*(*(ctx[0x4e] + 0x38) + *(u16 *)(op + 6) * 8)` with format
    0x21 via `+0x30`, and `)` (0x29).
  - bit 3 clear: base print only; bit 3 set: `(` + base print + `)`.
  - Then always `,` + space + the same table-indexed name print.
- Offsets: `op+0x20` flag byte, `op+6` u16 name index; ctx `+0x270` (`ctx[0x4e]`) opcode-string
  table owner with table at `+0x38`, ctx `+0x278` (`ctx[0x4f]`) config object with flags at `+4`.
  Vtable slots used: `+0x10`, `+0x18`, `+0x30`, `+0x58`.
- Trap paths: none - no `interr`/`swi`, no cookie. Two "Could not recover jumptable" warnings are
  decompiler artifacts of vtable tail jumps, not traps. The parent FUN_130002c10 owns
  `interr(0x272e)` + `swi(3)` (already documented F686).
- Collision check: 0x130002e80 has 1 hit, the call-site note in procs-body-w73-findings.md line 126
  ("a further outctx-only helper (not decompiled here)"); no section anywhere.
- Evidence: `decomp/m7700/dll_0x130002e80_130002e80_m7700.dll.c`, parent
  `dll_0x130002c10_130002c10_m7700.dll.c`.

## Trap inventory

None of the six chosen bodies contains `interr`, `swi`, or a `/GS` cookie - this wave adds no trap
codes. Every trap named above belongs to a parent already documented (m7700 0x272e in F686).

## Cross-module note

The three destructor picks plus their parents form one shared MSVC deleting-destructor template in
st7, st9 and m740 (st9's parent adds one extra `+0x1220` member free), and st20 FUN_1300016a0 repeats
m740 FUN_130001970's `+0xa8`/kind-4 message wrapper. These are two more instances of the recurring
cross-module shared implementation pattern (F546, F575, F612).
