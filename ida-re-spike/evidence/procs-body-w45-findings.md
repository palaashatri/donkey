# procs-body-w45 findings - one deeper notifier callee for m32r, nds32, h8, sh3, pdp11, java

Worker: procs-body-w45. Scope: for each of six shipped processor modules under
`C:\Program Files\IDA Professional 9.3\procs\`, one callee of the LPH[6] notifier that no earlier
wave documented as a subject, with behavior, offsets and trap paths.

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w45\ghidra-w45`
(project `proj-w45`), `-noanalysis` PE imports (the DLLs' preferred base is already 0x130000000, so
addresses match the report), 8 GB heap, `DecompileSelected.java` by address. Every chosen address was
grepped against the report and every `ida-re\evidence\*.md`; nds32 0x130009840 and pdp11 0x130003e00
also occur only as *call sites* inside the earlier notifier decompilations
(`dll_0x13000bad0_13000bad0.c`, `dll_0x1300031c0_1300031c0.c`) - neither was ever documented as a
function. The other four are absent everywhere.

| module | notifier (earlier F entry) | notify case | chosen callee | shape |
|---|---|---|---|---|
| m32r | FUN_130003d00 (F447/F477) | 0x13 | **FUN_130003130** | operand renderer, type-dispatch |
| nds32 | FUN_13000bad0 (F450/F511) | 0x13 | **FUN_130009840** | operand printer + SFR name tables |
| h8 | FUN_13000dd40 (F435/F508) | 0x13 | **FUN_13000cff0** | operand renderer, recursive; interr(0x2770) |
| sh3 | FUN_130009040 (F468/F505) | 0x13 | **FUN_130007ca0** | operand renderer; bad-phrase swi(3) |
| pdp11 | FUN_1300031c0 (F468/F499) | 0x60 | **FUN_130003e00** | thread-safe one-time-init guard |
| java | FUN_1300080a0 (F528/F550) | 0xf | **FUN_1300054e0** | exception-table / `.catch` printer |

## m32r.dll - FUN_130003130 @ 0x130003130 (notify 0x13, via thunk_FUN_130003130)
- Called as `thunk_FUN_130003130((longlong *)*param_3, (undefined1 *)param_3[1])`; param_1 is the output
  context (outctx, vtable at `*param_1`), param_2 the operand record. Always returns success (low byte 1).
- Behavior: dispatch on the operand type byte `param_2[1]`.
  - type 1: prints the 8-byte name-table entry `*(*(param_1[0x4e]+0x38) + *(ushort *)(param_2+6) * 8)`
    through vtable `+0x30(...,0x21)`.
  - type 3: emits `0x40` then switches on `param_2[0x20]`: 0 - `is_defarg(param_1[0x5a],*param_2)`;
    if not a defarg prints the name table entry, else wraps it as `0x28` + `+0x10(param_2,0)` + `0x2c`
    + `+0x58(0x20)` + name + `0x29`; 1 - name followed by `0x2b`; 2/3 - `0x2b`/`0x2d` then the shared
    name-print tail.
  - type 4: `0x40`, `0x28`, `+0x10(param_2,0xc4)`, `0x2c`, `+0x58(0x20)`, name, `0x29`.
  - type 5: `FUN_130003b70(param_1[0x4d])` (m32r processor object); null -> `0x23` +
    `+0x10(param_2,4)`; else `+0x30(name-or-DAT_1300082c0, 0x22)`.
  - type 7: `+0x70(param_1,param_2, param_1[0x1c]*0x10 + *(param_2+0x10))` (out_ea); failure ->
    `+0x10(param_2,0xc9)`.
- Offsets: operand `+6` (ushort name index), `+0x10` (qword value), `+0x20` (subtype), `+0` (register
  number); outctx `+0x268` (`param_1[0x4d]`, processor object), `+0x270` (`[0x4e]`, name-table holder,
  table at `+0x38`), `+0x2d0` (`[0x5a]`, current insn), `+0xe0` (`[0x1c]`, address delta).
- Trap paths: none - no interr/swi in the body; no stack cookie either.
- Evidence: `decomp\m32r\dll_0x130003130_130003130_m32r.dll.c` (notifier
  `dll_0x130003d00_130003d00_m32r.dll.c`).

## nds32.dll - FUN_130009840 @ 0x130009840 (notify 0x13)
- Called as `FUN_130009840(param_1, (longlong *)*param_3, (char *)param_3[1], param_4)`; param_2 is
  outctx, param_3 the operand record. Returns 1 in the low byte.
- Behavior: switch on type byte `param_3[1]` (0..7; anything else returns 0).
  - 1: immediate/register form - when `*param_3==0 && param_3[0x20]!=0` prints `DAT_130019d6c`
    (vtable `+0x30`) then decimal `+0x68` of `param_3[0x20]`; otherwise prints via FUN_130009780 and,
    if `param_3[0x20]!=0`, emits `0x3c,0x3c,0x23` then hex `+0x68` of `param_3[0x21]`.
  - 2: memory operand - opcode at `*(short *)(param_2+0xf8)`; for 5/0xd/0xe/6 emits `0x5b`; for 0x5d
    with is_numop emits `0x23` + `+0x10(...,200)`; else out_ea `+0x70`; on failure `+0x10(...,0xc0)` and
    `remember_problem(2, param_2[0x1e], 0)`.
  - 3/4: memory forms with `0x5b`/`0x28`/`0x2b`/`0x2c`/`0x3c`/`0x23`/`0x29`/`0x5d` token sequences,
    is_stkvar special cases (`0xc6`), signed displacement `+/-` printing, `remember_problem` on
    failure.
  - 5: AndeStar system/SFR register naming - opcode `param_2[0xf8]` in {0x46,0x47} selects names
    `d0.lo, dma_cfg, pfmc0, d0.hi, dma_gcsw, pfmc1, d1.lo, dma_chnsel, pfmc2, d1.hi, dma_act,
    dma_setup, pfm_ctl, dma_isaddr, dma_esaddr, dma_tcnt, dma_status, dma_2dset, dma_rcnt,
    dma_hstatus, dma_2dsctl`; opcodes {0xcd,0xce} map cache-operation names via FUN_1300083d0; 0xca
    selects `no_wake_grant/wake_grant/wait_done`; 0xcb selects `targetread/targetwrite/rwrite/
    rwritelock/unlock/invalidate`; 0x72 with insn `+0x101==3` and `(+0xfc & 0x1ff)==10` prints a
    signed offset; opcode 0x15 prints the 6-entry group names (table DAT_13001959c..).
  - 7: out_ea `+0x70` with `param_1[0x1c]*0x10 + *(param_3+0x10)`; failure -> problem 200 +
    `remember_problem(2,param_2[0x1e],0)`.
- Offsets: operand `+6`, `+8` (value), `+0x10` (qword), `+0x20`, `+0x21`; outctx `+0xf8` (opcode),
  `+0xf0` (`[0x1e]`), `+0x109`, `+0x131`, `+0x136`, `+0x159`, `+0x101`, `+0xfc`, `+0x2d0` (`[0x5a]`,
  insn), `+0x270` (`[0x4e]`, name-table holder at `+0x38`), `+0xe0` (`[0x1c]`).
- Trap paths: none - no interr/swi in the body (the bad-type path just returns 0).
- Evidence: `decomp\nds32\dll_0x130009840_130009840_nds32.dll.c`.

## h8.dll - FUN_13000cff0 @ 0x13000cff0 (notify 0x13, via thunk_FUN_13000cff0)
- Called as `thunk_FUN_13000cff0((longlong *)*param_3, (undefined1 *)param_3[1])`; param_1 is outctx,
  param_2 the operand record.
- Behavior: switch on `param_2[1]` type: 0 - return 0; 1/9 - print name entry; 2 - emit
  `0x130000040` and, for subtype 2/3, `0x40`, then falls into 7; 7 - computes the target EA (subtype 1:
  `get_sreg(param_1[0x1e],0x30)` low byte merged into the operand value; else
  `param_1[0x1c]*0x10 + *(param_2+0x10)`), emits `0x40` when `(*(lVar5+0x18)+4)&1` and
  `param_2[0x21]&0x20`, prints the EA `+0x48`, then either renders a symbolic name (`+0x30`) or a
  bracketed hex offset (`+0x38(0x12)`, `+0x60(value,0x10)`, `+0x40(0x12)`) with
  `remember_problem(2,param_1[0x1e],0)`; subtype 1 additionally goes through FUN_13000c6e0; 3 -
  `0x130000040` with `0x2d`/`0x2b` markers around the name and an xrefblk_t_first_from/
  xrefblk_t_next_from walk (type 2 from, keeps xref type 1) to retarget via FUN_13000c6e0; 4 - the
  memory form: `0x130000040`, `0x28`, `+0x10(param_2, 0xc4 or 0xa4)`, FUN_13000d530, `0x2c`; for
  subtype 2 it builds a synthetic operand record from outctx fields and RECURSES into itself, for
  subtype 1 calls `+0x30`, else prints the name and `0x29`; then `0x2e` and `0x62`+`0x29` (bit 0 of
  `param_2[0x21]`) or `0x6c`/`0x77`+`0x29` (bit 1); 5 - `0x130000023` + `+0x10(param_2,0)`; 8 -
  prints two name entries joined by `0x2d`, the second indexed by
  `(char)param_2[0x20] + *(ushort *)(param_2+6) - 1`.
- Offsets: operand `+6` (ushort), `+0x10`, `+0x20` (subtype), `+0x21` (flag bits); outctx `+0x1c`,
  `+0x22`, `+0x24`, `+0x10b`, `+0x10e`, `+0x12a`, `+0x12b`; processor object `param_1[0x4d] = +0x268`
  (`+0x18` flags, `+0xe0` family word), `param_1[0x4e] = +0x270` (name table at `+0x38`),
  `param_1[0x1e] = +0xf0`, `param_1[0x5a] = +0x2d0`.
- Trap paths: the default type case is a hard assertion - `interr(0x2770)` when
  `*under_debugger_exref == 0`, else `swi(3)`; the body has no under_debugger bypass for the recursion
  path. Stack cookie DAT_1300170c0.
- Evidence: `decomp\h8\dll_13000cff0_13000cff0_h8.dll.c`.

## sh3.dll - FUN_130007ca0 @ 0x130007ca0 (notify 0x13, via thunk_FUN_130007ca0)
- Called as `thunk_FUN_130007ca0((longlong *)*param_3, (undefined1 *)param_3[1], ...)`; param_1 is
  outctx, param_2 the operand record.
- Behavior: switch on `param_2[1]` type (<8): 0 - return; 2 - `+0x10(param_2,0xc0)`; 3 - register
  form: `0x130000040`, then subtype 0: is_defarg - name, or `0x28`+`+0x10(param_2,0)`+`0x2c`+name+
  `0x29`; subtype 1 - name+`0x2b`; subtype 2 - `0x2d` then shared name+`0x2c`+`0x29`; subtype 3 -
  `0x28`+name then shared; any other subtype prints `%a: bad phrase number` (FUN_130007990) and
  executes `swi(3)` with no under_debugger branch; 1 - print name; 4 - memory/register-indirect form
  with `0x40`/`0x28`/`0x10(param_2,0xc4)`/`0x2c`+name+`0x29`, a special case at name index 0x59 that
  resolves the EA name via get_ea_name and FUN_130008150 (formats DAT_13000cdf8/DAT_13000cdfc), and a
  `0x40` repeat when index 0x5c and opcode `(short)param_1[0x1f] == 0x9d`; 5 - `0x130000023`, then
  `+0x10(param_2, 0x40/0x44)` (0x44 when opcode 1) unless FUN_130008dc0 returns a >1-length name, in
  which case `+0x30(name,0x22)`; 7 - out_ea `+0x70` with `param_1[0x1c]*0x10 + *(param_2+0x10)`,
  failure -> `0x38(0x12)`+`0x60(value,0x10)`+`0x40(0x12)`+`remember_problem(2,param_1[0x1e],0)`.
- Offsets: operand `+6` (short), `+0x10`, `+0x20` (subtype); outctx `+0xe0` (`[0x1c]`), `+0xf0`
  (`[0x1e]`), `+0xf8` (`[0x1f]`, opcode), `+0x268` (`[0x4d]`), `+0x270` (`[0x4e]`), `+0x2d0`
  (`[0x5a]`, insn).
- Trap paths: `swi(3)` after the `%a: bad phrase number` message (unconditional); the fall-through
  `out: %a: bad optype %d` (FUN_130007860) only reports, it does not trap.
- Evidence: `decomp\sh3\dll_130007ca0_130007ca0_sh3.dll.c`.

## pdp11.dll - FUN_130003e00 @ 0x130003e00 (notify 0x60, one-time-init guard for DAT_1300081c8)
- Behavior: the CRT thread-safe static-initialization helper. Takes the SRW lock at DAT_1300081d8
  exclusively and loops: if `*param_1 == 0` it stores -1 (initialization done) and releases; if
  `*param_1 != -1` it writes DAT_130008108 into the TLS block at
  `ThreadLocalStoragePointer[_tls_index*8] + 4` and releases; if `*param_1 == -1` (another thread is
  initializing) it waits on `SleepConditionVariableSRW(&DAT_1300081d0, &DAT_1300081d8, INFINITE, 0)`.
  The notifier case 0x60 first compares the TLS dword `+4` with DAT_1300081c8 and, when it is smaller,
  calls `FUN_130003e00(&DAT_1300081c8)` and only initializes its netnode pair
  (`_DAT_130008150/58/60`) when the guard word is -1.
- Offsets: guard word DAT_1300081c8 (param_1), SRWLOCK DAT_1300081d8, CONDITION_VARIABLE
  DAT_1300081d0, TLS dword at `ThreadLocalStoragePointer[_tls_index*8]+4`, stored stamp
  DAT_130008108.
- Trap paths: none - no interr/swi; the two decompiler "Could not recover jumptable ... Treating
  indirect jump as call" warnings are indirect calls through the Windows lock API, not traps.
- Evidence: `decomp\pdp11\dll_0x130003e00_130003e00_pdp11.dll.c` (notifier
  `dll_0x1300031c0_1300031c0_pdp11.dll.c`).

## java.dll - FUN_1300054e0 @ 0x1300054e0 (notify 0xf, via thunk_FUN_1300054e0)
- Called as `thunk_FUN_1300054e0((longlong *)*param_3, (longlong *)param_3[1], ...)`; param_1 outctx,
  param_2 exception-table record, param_4 reserved.
- Behavior: starts the line (`FUN_1300096e0(outctx,4)`), fetches module data DAT_130025260 and the
  table record via `FUN_1300138b0(module,-1,param_2,...)`; kind byte `record[0x17]`:
  - kind 1/9: if not batch mode prints via FUN_130009620; for kind 9 walks five 8-byte slots at
    `module+0x81b9`, printing the first non-empty one with FUN_1300031a0 or vtable `+0x98`; ends with
    FUN_130009020(outctx,2).
  - kind 2: clears mask 0x1800 in `outctx+0x90`; if `module+0x817d & 0x20` calls FUN_130009bb0; when
    the exception netnode `module+0x8199` is set it reads its altval count (0 -> corruption path) and
    for each entry reads a 10-byte supval (tag 0x53) into `start/end/handler + uint`, sets
    `module+0xa4 = 4`, and prints `.catch ` / ` from` / ` using` / ` to` (PTR_s_from_13001d6a0) with
    each index via FUN_130009940, terminated by FUN_1300090d0('\0'); then prints FUN_130009620 or
    `+0x98`, optionally FUN_1300063b0(module+0x81e9, 2), and bails if `*(short *)(module+0x8195)` is
    set.
- Offsets: module data `+0x18` (name/options), `+0xa4` (format index), `+0x817d` (flags byte),
  `+0x8195` (short), `+0x8199` (exception netnode), `+0x81b9` (five qword slots), `+0x81e9`;
  outctx `+0x90` (dword flag mask), dword index `[0x12]`.
- Trap paths: the corruption path `FUN_130007aa0` - a non-returning wrapper around
  `FUN_130007c60("Database is corrupted!")` - is taken when the netnode altval count is 0 or a supval
  record is not exactly 10 bytes. FUN_1300054e0 itself contains no interr/swi.
- Evidence: `decomp\java\dll_0x1300054e0_1300054e0_java.dll.c`, `dll_0x130007aa0_130007aa0_java.dll.c`.

## Summary
- Six modules, six previously undocumented notifier callees; four of the six sit on notify case 0x13
  (operand rendering) - the counterpart of F519's 0xb operand-apply convention - while java uses 0xf
  (exception-table printing) and pdp11 0x60 (one-time init).
- Trap inventory: h8 adds `interr(0x2770)`/`swi(3)` on an unknown operand type, sh3 `swi(3)` after
  `%a: bad phrase number`, java the non-returning `Database is corrupted!` path; m32r, nds32 and
  pdp11 are trap-free.
