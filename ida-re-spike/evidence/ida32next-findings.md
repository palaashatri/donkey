# ida32next: 64-bit vs 32-bit comparison of four ida32.dll exports

Worker: ida32next. Scope: `add_func_ex`, `add_segm_ex`, `get_entry`, `switch_dbctx` only.

## Method

1. `ida32.dll` (IDA Professional 9.3, `C:\Program Files\IDA Professional 9.3\ida32.dll`)
   imported once into a private Ghidra 12.2 project
   `C:\Users\palaa\code\zerg-work\ida32next\ida32next` with `-noanalysis`
   (Ghidra PE loader, x86:LE:64:default:windows).
2. One `-process` run with `DecompileSelected.java` decompiled all four exports by name:
   - `add_func_ex` @ `0x1002182b0`
   - `add_segm_ex` @ `0x100204990`
   - `get_entry` @ `0x100242530`
   - `switch_dbctx` @ `0x10009c460`
3. Each was diffed against the ida.dll evidence in `ida-re\evidence\dll-decomp`
   (`dll_add_func_ex_1002231e0.c`, `dll_add_segm_ex_10020eb70.c`,
   `dll_get_entry_10024d7a0.c`, `dll_switch_dbctx_10009f5f0.c`) after normalizing with
   `zerg-work\ida32next\normalize_diff.py` - the exact same rules as ida32core:
   - `lRam/puRam00000001XXXXXXXX`, `func_0x0001XXXXXXXX`, `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`,
     `_?DAT_1XXXXXXXX` and bare `0x1XXXXXXXX` -> `ADDR` placeholders;
   - the 3-line file header (`// requested`, `// resolved`) is dropped.
   "Diff lines" = +/- lines in the unified diff of the normalized files, excluding headers.
   A second pass (`normalize_diff_ext.py`) additionally normalized `uRam...` globals,
   `code_r0x...` labels and the address inside the `/* 0x... N name */` comment; its counts
   are quoted as "extended" below.
4. Key differences were checked against the raw instructions with `DumpFunction.java`
   in the same private project (dumps kept under `zerg-work\ida32next\`).

## Summary

| export | ida32 address | ida.dll address | normalized equal | diff lines (base / extended) | non-width difference |
|---|---|---|---|---|---|
| `add_func_ex` | `0x1002182b0` | `0x1002231e0` | no | 384 / 378 | yes - struct init inlined in ida32, helper call in ida.dll; one symbol-resolution difference. No behavior change. |
| `add_segm_ex` | `0x100204990` | `0x10020eb70` | no | 4 / 4 | no |
| `get_entry` | `0x100242530` | `0x10024d7a0` | no | 25 / 25 | no |
| `switch_dbctx` | `0x10009c460` | `0x10009f5f0` | no | 12 / 4 | no |

No pair is textually equal after address normalization: every residual difference is a
4-byte-vs-8-byte (EA / netnode index / pointer-sized field) effect or a struct-offset shift
caused by it, except the `add_func_ex` items listed below. No control-flow or data-flow
difference was found in any of the four.

## add_func_ex (ida32 0x1002182b0, ida.dll 0x1002231e0) - not equal, 384 diff lines

The ida32 export is a 22-byte thunk: `MOV RDX,RCX; MOV RCX,[0x101fc2c48];
MOV RCX,[RCX+0x5a8]; JMP 0x10020b0f0` - the real body is `0x10020b0f0`..`0x10020b7cb`,
which is what the decompiler followed and what the diff compares.

Address/width differences:

- **32-bit `func_t`:** parameter `int *param_1` (ida32) vs `longlong *param_1` (ida.dll);
  `param_1[1]` is the 4-byte EA instead of an 8-byte one.
- **Struct field shifts (32-bit EA shrink):** db object `+0x5a8` vs `+0x668` (same
  `-0xc0` as the other exports); netnode containers `plVar2 + 0xa7` vs `plVar1 + 0xb1`
  and `plVar2 + 0x9e` vs `plVar1 + 0xa7`; `+0x538` vs `+0x588`; `+0x570` vs `+0x630`.
- **Element indexing:** `puVar13[2]` / `puVar13[4]` vs `puVar11 + 2` / `puVar11[3]`
  (4-byte vs 8-byte elements); `puVar12[7]` vs `puVar10[6]`.
- **Netnode value widths:** `0xffffffff` vs `0xffffffffffffffff` (`FUN(plVar2,0xffffffff,iVar1)`,
  `FUN(*plVar2,puVar12,0xffffffff,0)`).
- **xref EA truncation:** `(ulonglong)puStack_138 & 0xffffffff` vs plain `uStack_1d8`.
- **Max-EA bound folded away** (verified in raw ida32 bytes): ida.dll computes
  `uVar8 = 0x100000000; if (*(int *)(plVar1[3]+0x18) == 8) uVar8 = -1;` and tests
  `(ulonglong)param_1[1] < uVar8`. ida32 has just
  `10020b36e MOV EDX,dword ptr [RSI+0x4] / CMP EDX,-0x1 / JNC` - with a 32-bit EA the
  bound check is exactly `param_1[1] != -1`, which is how the decompiler printed it.

Non-width differences (both verified against the raw bytes, neither changes behavior):

- **Struct init inlined in ida32.** ida.dll calls `func_0x000100048a90(auStack_1b8)`
  (368-byte struct) before `FUN_1000b6a80(db,ea,&stack)`. ida32 has no such call: the
  compiler expanded it as explicit stores
  `10020b243 MOV qword ptr [RSP+0x70],-0x1 / 10020b24c MOV dword ptr [RSP+0x78],0xffffffff`
  followed by zero stores (`R13`=0) through `[RBP+0x44]` (216-byte struct), then
  `10020b2c2 CALL 0x1000b3220` (the counterpart of `FUN_1000b6a80`). Same initialized
  values (-1 netnode, -1 value, zeros), same subsequent call; an inlining/codegen
  difference, not a semantic one.
- **Symbol resolution:** ida.dll shows `xrefblk_t_first_to(&uStack_1d8,*puVar10,1)` while
  ida32 shows `func_0x0001000b2060(&puStack_138,*puVar12,1)`. `xrefblk_t_first_to` is
  exported by both DLLs; the call just resolves to the export entry in the ida.dll project
  and to an unnamed address in the noanalysis ida32 project. The loop-advance call is
  unnamed in both (`func_0x0001000b56b0` / `func_0x0001000b20a0`).

The `/* 0x... N name */` comment differs (`15` in both). Its `N` is a decompiler-internal
function index, not an instruction count (e.g. `switch_dbctx` has ~39 real instructions but
`N`=1758), so it carries no code meaning.

## add_segm_ex (ida32 0x100204990, ida.dll 0x10020eb70) - not equal, 4 diff lines

- Only two changed lines: the function comment address (`0x204990` vs `0x20eb70`) and the
  db-object field `+0x5a8` vs `+0x668` in
  `FUN_10020c1b0(*(undefined8 *)(lRam... + 0x5a8),param_1,param_2,param_3,param_4)`.
- Raw ida32: `1002049a2 MOV RCX,qword ptr [0x101fc2c48] / 1002049a9 MOV RCX,qword ptr [RCX+0x5a8] /
  1002049b0 CALL 0x1002021d0` - the same single forwarding call as ida.dll, only the struct
  offset is 32-bit-sized.
- No non-width difference.

## get_entry (ida32 0x100242530, ida.dll 0x10024d7a0) - not equal, 25 diff lines

- **`ea_t` width:** return `int` vs `ulonglong`, parameter `undefined4` vs `undefined8`,
  locals `int` vs `longlong/ulonglong`; `if (iVar3 != -1)` vs `if (uVar4 != 0xffffffffffffffff)`.
- **Netnode array index:** `puVar1 + 0xeb` vs `puVar1 + 0xf8` (8-byte elements; raw ida32
  `LEA RCX,[RBX+0x758]`), and db field `+0x5a8` vs `+0x668`.
- **64-bit-EA mask block absent in ida32** (the one structural difference). ida.dll has
  `if (*(int *)(puVar1[3]+0x18) == 4) { if (high32(ea) == -1 || high32(ea) == 1)
  ea &= *(ulonglong *)(puVar1[3]+0x10); }` - the 32-bit-EA sign-extension fix-up.
  Raw ida32 at the tail target `0x100072220` is only:
  `MOV EBX,EDX / CMP EDX,-0x1 / JZ 0x10007223c / MOV RCX,qword ptr [RCX] / MOV EDX,0x1d /
  CALL 0x1001d11d0 / SUB EBX,EAX / MOV EAX,EBX / RET` - no `[..+0x18]` test and no `[..+0x10]`
  mask. With a 32-bit EA the mask is a no-op, so this is a direct consequence of the
  32-bit address size.
- No non-width difference: the block is exactly the 64-bit-EA adaptation logic.

## switch_dbctx (ida32 0x10009c460, ida.dll 0x10009f5f0) - not equal, 12 diff lines

- Decompiled logic is line-for-line identical after normalizing global addresses. The
  changed globals are just the .data layout: `0x101fc2c58/68/50/60/48` (ida32) vs
  `0x101fddb50/60/48/58/40` (ida.dll). The base normalization did not cover `uRam...`
  names, which is why the base count is 12 and the extended count is 4.
- **db field shift:** `_dbg = *(undefined8 *)(lVar3 + 0x1f8)` vs `+0x250` (`-0x58`, the
  32-bit-EA struct shrink).
- The comment line differs (`0x9c460 1757` vs `0x9f5f0 1758`; the number is the
  decompiler-internal function index).
- The `[lRam + param_1 * 8]` pointer-array scaling is identical in both (the DLL itself is
  x86-64; only EA/index types are 32-bit).
- No non-width difference.

## Cross-export note

The kernel global object reached through `[db_global]` is at `+0x5a8` in ida32 against
`+0x668` in ida.dll in `add_func_ex` and `add_segm_ex`, matching the `-0xc0` shift
ida32core found in `netnode_check`, `get_db_byte` and `save_database`. Per-structure
offsets shift by other amounts (`+0x758`/`+0x7c0`, `+0x1f8`/`+0x250`, `+0x538`/`+0x588`,
`+0x570`/`+0x630`), as expected when individual pointer/EA-sized members shrink inside
different containers.

[done] four exports compared; all differences are 32-bit address sizing / struct-offset shifts, plus one inlined struct init and one symbol-resolution difference in add_func_ex (no behavior change)
