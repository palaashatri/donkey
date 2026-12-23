# procs-body-w79 findings - six second-level callees (st7, st9, st20, z8, m740, m7700)

Worker: procs-body-w79 (swarm worker). Scope: for each of **st7, st9, st20, z8, m740, m7700**
(under `C:\Program Files\IDA Professional 9.3\procs\`), one callee of an already-documented body that
has no section of its own, with behavior, offsets and trap paths. Nothing else.

Method: private Ghidra 12.2 project `zerg-work/procs-body-w79/ghidra` (`procsbodyw79`; six programs,
`-noanalysis` imports, then one analysis pass each, 8 GB heap, JDK 25.0.5.103), decompiled by address
with `ida-re\tools\ghidra-scripts\DecompileSelected.java`; decompiles retained under
`zerg-work\procs-body-w79\decomp\<module>\`. Every chosen address was screened against an index of all
address-bearing lines of the report and every `ida-re\evidence` text file (`corpus.py`). Each parent
(chosen callee's caller) was additionally checked to co-occur with its module name on the same corpus
line (`paircheck.py`), so the "documented body" claim is not a cross-DLL numeric collision. Addresses
are image-base-relative (PE base 0x130000000) and only meaningful inside their own module.

| module | documented parent | chosen callee |
|---|---|---|
| st7 | FUN_130001f80 (operand printer, F595/w43) | **0x1300021c0** |
| st9 | FUN_130005d70 (operand printer, F512/w17) | **0x130006070** |
| st20 | FUN_1300015b0 (length probe, F659/w65) | **0x1300011d0** |
| z8 | FUN_1300026a0 (operand formatter, F482/w16) | **0x130002880** |
| m740 | FUN_1300019d0 (address-name printer, F517/w18) | **0x130001970** |
| m7700 | FUN_130002c10 (operand dispatcher, F686/w73) | **0x130002540** |

## st7 - notifier 0x130002d80 -> documented FUN_130001f80 (F595) -> chosen FUN_1300021c0 @ 0x1300021c0

- Behavior: operand-name printer. Calls
  `get_name_expr(&name, (char)op[2] + outctx_ea, op[0], param_3, -1, 1)`; `param_3` is the value
  FUN_130001940 returned for `op+0x10`.
  - On success (`>= 1`): if the name contains `+` or `-` (two `strchr` probes), it brackets the
    name with two colored attribute bytes taken from `*(outctx[0x4f] + 0x100)` and `+0x101`
    (vtable `+0x18`), then prints the name (vtable `+0x30`, extra 0). Plain names are printed
    directly.
  - On failure (`< 1`): `FUN_130002c40(outctx[0x4d])` (module-data lookup). If NULL: emit
    marker 0x12 (vtable `+0x38`), print `op+0x10` as 0x10 raw bytes (vtable `+0x60`), emit
    marker 0x12 again (vtable `+0x40`) and call `remember_problem(2, outctx_ea, 0)`. If non-NULL:
    print `*(found+8)` (or the default string `DAT_130007499` when `*(found+0x10)==0`) with
    format 0x22 (vtable `+0x30`).
  - The heap name is always released with `qfree`.
- Offsets: `op_t`: `+0` type byte, `+2` signed byte displacement added to the EA, `+0x10`
  immediate/value qword. `outctx`: `+0xf0` current EA (`param_1[0x1e]`), `+0x268` module data
  (`param_1[0x4d]`), `+0x278` device/config object (`param_1[0x4f]`) whose `+0x100`/`+0x101`
  are the two colored-format attribute bytes. Vtable slots used: `+0x18`, `+0x30`, `+0x38`,
  `+0x40`, `+0x60`.
- Trap paths: none in this body - no `interr`/`swi`, no stack cookie. Its failure path is the
  problem list (`remember_problem(2, ea, 0)`), not a trap. The parent FUN_130001f80 owns
  `interr(0x288b)` + `swi(3)` for operand types > 7 (already documented F595).
- Collision check: 2 hits, both call-site mentions (procs-body-w43-findings.md lines 21 and 24
  inside the FUN_130001f80 section); no section anywhere.
- Evidence: `decomp/st7/dll_0x1300021c0_1300021c0_st7.dll.c`, parent
  `dll_0x130001f80_130001f80_st7.dll.c`.

## st9 - notifier 0x130006f80 -> documented FUN_130005d70 (F512) -> chosen FUN_130006070 @ 0x130006070

- Behavior: SFR/register operand emitter with name caching. Called in FUN_130005d70 case 3,
  sub-case `op[0x21] == 2`, between two literal parentheses: the 16-bit address passed in is
  `(short)op[0x22] | (short)op[0x21] << 8` (big-endian SFR number from the operand bytes).
  It prints the register text through vtable `+0x30` using the opcode-string table
  `*(proc[0x4e] + 0x38) + addr*8` with format 0x21. Then, only when bit 0xb of the dword
  at `proc+0x2d0` is clear, it resolves the SFR name with `FUN_130004b70(proc, addr)` (the SFR
  name resolver documented as F702/w78) and, when non-NULL, stores it at
  `*(proc[0x4d] + 0x1238)` - the pending-operand name cache also used by st9 FUN_130005ba0
  (F617).
- Offsets: `proc`: `+0x268` module data (`param_1[0x4d]`), `+0x270` opcode-string table owner
  (`param_1[0x4e]`, table at `+0x38`), `+0x2d0` flags dword (`param_1[0x5a]`, tested bit 0xb).
  Cache slot `+0x1238` inside the module data.
- Trap paths: none in this body - no `interr`/`swi`, no cookie. The parent FUN_130005d70 owns
  `interr(0x275d)` on an unknown sub-type (already documented F512).
- Collision check: 0x130006070 has zero hits in the report and all evidence files.
- Evidence: `decomp/st9/dll_0x130006070_130006070_st9.dll.c`, parent
  `dll_0x130005d70_130005d70_st9.dll.c`.

## st20 - notifier 0x130002070 -> documented FUN_1300015b0 (F659) -> chosen FUN_1300011d0 @ 0x1300011d0

- Behavior: `insn_t` initializer/constructor. It fills a 0x168-byte object and returns it:
  `+0`, `+8`, `+0x10` = 0xffffffffffffffff (three BADADDR sentinels), `+0x18` = 0, the dword
  at `+0x20` = 0, and from `+0x28` onward a repeating pattern of four zero qwords followed by
  one zero dword (stride 0x28) through the final dword at `+0x160`. The length probe
  FUN_1300015b0 calls it for a local `insn_t` before `decode_insn(insn, ea)`, then requires
  the itype word at `insn+0x18` to be 0x2b and returns the u16 at `insn+0x1a` (zero otherwise).
- Offsets: object size 0x168 (0x2d qword slots); sentinel qwords at `+0`, `+8`, `+0x10`;
  zero dword at `+0x20`; then `+0x28`-strided `[4 qwords zero][1 dword zero]` groups;
  `+0x18` = itype u16, `+0x1a` = the word the probe forwards.
- Trap paths: none - no `interr`/`swi` in the constructor. (The parent has a `/GS` stack cookie,
  `DAT_1300090c0`, already visible in its decompile.)
- Collision check: 1 hit, a call-site mention in procs-body-w65-findings.md line 57
  ("It initializes a local 0x168-byte insn_t (FUN_1300011d0)"); no section.
- Evidence: `decomp/st20/dll_0x1300011d0_1300011d0_st20.dll.c`, parent
  `dll_0x1300015b0_1300015b0_st20.dll.c`.

## z8 - notifier 0x130003950 -> documented FUN_1300026a0 (F482) -> chosen FUN_130002880 @ 0x130002880

- Behavior: the z8 module's varargs message-wrapper around `callui` service `0x18`, subtype `2`:
  it copies three variadic qwords to a stack argument block and calls
  `(*(callui_exref))(0x18, 2, fmt, &args)`. Used by the operand formatter
  `FUN_1300026a0` for `"out: %a: bad optype %d"` and by the segment-definition validator
  FUN_130003350 for `"Error in definition of segment %s %s"` (that validator then creates a
  segment via FUN_130003090 with type 2 for `CODE`, 3 for `DATA`, or 0xc for `DATA` whose
  class string contains `DAT_130008340`).
- Offsets: callui arguments: id `0x18`, subtype `2`, then the format pointer and the three-qword
  varargs block (`local_res10/18/20`). Compare: z8 FUN_130003410 uses service `0x1e`, and
  m7700 wrappers use `0x18/1` and `0x18/2` (F684, F688).
- Trap paths: none - no `interr`/`swi`, no cookie.
- Collision check: 1 hit, the call-site mention in procs-body-w16-findings.md line 70; no section.
- Evidence: `decomp/z8/dll_0x130002880_130002880_z8.dll.c`, parents
  `dll_0x1300026a0_1300026a0_z8.dll.c`, `dll_0x130003350_130003350_z8.dll.c`.

## m740 - notifier 0x130002780 -> documented FUN_1300019d0 (F517) -> chosen FUN_130001970 @ 0x130001970

- Behavior: diagnostic forwarder. When the name at `*(*(proc+0x18)+0x28)` is empty,
  FUN_1300019d0 calls `FUN_130001970(param_2, "end of file", param_3, param_4)` and returns.
  FUN_130001970 is a thin variadic wrapper: it copies the two variadic qwords to
  `local_res18/20` and tail-forwards to outctx vtable slot `+0xa8` with the fixed message kind
  `4`: `(*(*param_1 + 0xa8))(param_1, 4, fmt, &args)`.
- Offsets: `param_1` is the output context (vtable at `+0`); slot `+0xa8` = message emitter;
  message kind constant 4; the format string is passed through untouched.
- Trap paths: none - no `interr`/`swi`, no cookie.
- Collision check: 2 hits - procs-body-w18-findings.md line 84 and its decompile
  `procs-body-w18-decomp/dll_0x1300019d0_1300019d0.c` line 13, both call sites; no section.
- Evidence: `decomp/m740/dll_0x130001970_130001970_m740.dll.c`, parent
  `dll_0x1300019d0_1300019d0_m740.dll.c`.

## m7700 - notifier 0x130003930 -> documented FUN_130002c10 (F686) -> chosen FUN_130002540 @ 0x130002540

- Behavior: register-list operand emitter driven by the 8-bit mask in the low byte of the qword
  at `insn+8`. It first reads the cached itype at `outctx+0xf8` (short): itypes `0x40`/`0x41`
  select the opcode-string-table name source, itypes `0x14`/`0x4d` select the static name
  table; any other itype exits returning 0 (low byte 0, Ghidra shows the upper byte as an
  unrecovered `in_RAX`). For bit positions 0..7 of the mask: when the bit is set it emits `,`
  (vtable `+0x18`) then a space (vtable `+0x58`) between entries, and prints the name via
  vtable `+0x30` format 0x21. Name source: `PTR_DAT_130007938` (8 pointers, walked downward) for
  the static case, or `*(proc[0x4e]+0x38)` indexed by the matching entry of `DAT_13000797c`
  (8 dwords, also walked downward) for the itype 0x40/0x41 case. Returns 1 if the loop ran to 8.
  Caller FUN_130002c10 case 5 enters it only when `*(proc[0x4f]+4) & 0x10`, and falls through to
  the raw operand print (vtable `+0x10`) when it returns 0.
- Offsets: `outctx+0xf8` = itype (short); `proc+0x270` = opcode-string table owner
  (`param_1[0x4e]`, table at `+0x38`); `proc+0x278` = config object (`param_1[0x4f]`, flags
  byte at `+4`); mask qword `insn+8`; data tables `0x130007938` and `0x13000797c`.
- Trap paths: none in this body - no `interr`/`swi`, no cookie. The caller FUN_130002c10 owns
  `interr(0x272e)` + `swi(3)` (already documented F686).
- Collision check: 1 hit, the call-site note in procs-body-w73-findings.md line 127 (inside the
  FUN_130002c10 section); no section of its own.
- Evidence: `decomp/m7700/dll_0x130002540_130002540_m7700.dll.c`, parent
  `dll_0x130002c10_130002c10_m7700.dll.c`.

## Trap inventory

None of the six chosen bodies contains `interr`, `swi`, or a `/GS` cookie - this wave adds no
trap codes. Each documented parent trap is pre-existing: st7 0x288b (F595), st9 0x275d (F512),
m7700 0x272e (F686).
