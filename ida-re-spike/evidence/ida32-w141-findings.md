# ida32-w141: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w141` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w141\proj\ida32w141` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w141\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in both `ida-re\evidence\ida32-dll-exports.txt` and `ida-dll-exports.txt`;
- **not** in the already-compared set (all 147 `ida32*.md` evidence files, the board, and the 184
  ida32-mentioning `F` blocks of the report): a word-boundary grep over the whole corpus returns
  **0 hits** for all eight;
- not in the seven-name logic-differing set (`init_database`, `save_database`, `get_loader_name`,
  `init_plugins`, `set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`);
- not among the eight exports decompiled by the concurrent `ida32-w140` worker
  (`bf_decrypt_cbc`, `calc_prefix_color`, `dirtree_chdir`, `enum_type_data_t__get_max_serial`,
  `find_byter`, `hexplace_t__beginning`, `qvfscanf`, `reg_data_type`), and no `name`-containing
  export (hedge against that worker's names round);
- exactly one `ida.dll` decompile evidence file exists in `ida-re\evidence\dll-decomp`.

Selection script: `zerg-work\ida32-w141\work\select.py` (423 survivors remained after these
filters).

## Method

- `ida32.dll` and `ida.dll` both live in this project; decompiles are keyed by export name.
- `scripts\normalize_diff.py` normalizes image addresses (`0x1........`), `FUN_*`/`func_0x*`/
  `thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/`joined_r0x*`/
  `LAB_*` labels and `local_/in_stack_/extraout_` stack temporaries. Numbers, hex struct offsets and
  C types are deliberately kept, so width/layout differences stay visible. Full diffs:
  `zerg-work\ida32-w141\diff-report.txt`.
- The one structural difference (`append_disp`) was re-checked in raw disassembly with
  `scripts\DumpRange.java` (`asm_append_disp_32.log`, `asm_append_disp_64.log`).
- Provenance: all eight `ida.dll` decompiles resolve to exactly the addresses of the recorded
  `dll-decomp` evidence files and are textually identical to them (`work\provenance.py`, 8/8
  `text_identical=True`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `append_disp` | `0x1000dfe00` | `0x1000e3ae0` | 23 | WIDTH-ONLY (inf-width truncation guard only in ida.dll; asm-confirmed) |
| `bitcountr_zero` | `0x1003a8880` | `0x1003b78b0` | 0 | IDENTICAL after address normalization |
| `choose_local_tinfo_and_delta` | `0x100264ef0` | `0x100270a10` | 0 | IDENTICAL after address normalization |
| `dirtree_resolve_path` | `0x10032e7c0` | `0x10033c130` | 8 | WIDTH-ONLY (pointer-sized cursor copy) |
| `extract_insn_opreprs_from_metadata` | `0x100383e80` | `0x100393630` | 0 | IDENTICAL after address normalization |
| `hexplace_t__clone` | `0x100117b40` | `0x10011dee0` | 5 | WIDTH-ONLY (8-byte members stored as two 4-byte stores) |
| `navstack_t_stack_clear` | `0x1000fe4d0` | `0x1001041a0` | 36 | WIDTH-ONLY (counter type/loop rewrite, pointer-size 8 vs 4 argument) |
| `qwrite` | `0x1003a87e0` | `0x1003b7810` | 0 | IDENTICAL after address normalization |

Total 72 normalized diff lines. **No new logic difference.**

## Details

### bitcountr_zero, choose_local_tinfo_and_delta, extract_insn_opreprs_from_metadata, qwrite
After normalizing addresses and data symbols the normalized decompiles are equal (13/13, 14/14,
49/49 and 15/15 lines). The only raw differences are image addresses of globals/string data and
stack-cookie symbols. No code difference.

### append_disp
23 diff lines:
- `param_2` is `longlong` in `ida.dll` vs `int` in `ida32.dll`; `btoa64` vs `btoa32` is the
  matching number-to-string routine.
- **The one structural block exists only in `ida.dll`** (asm-confirmed):
  - `ida.dll` `0x1000e3b0d`..`0x1000e3b2f`: `MOV RAX,[0x101fddb40]` (kernel context),
    `MOV RCX,[RAX+0x668]`, `MOV RAX,[RCX+0x18]`, `CMP dword ptr [RAX+0x18],0x8`, `JZ`; if the
    inf width is not 8 (i.e. not 64-bit mode), `MOVSXD RBX,EDX` sign-extends the 32-bit argument.
  - `ida32.dll` `0x1000dfe30`..`0x1000dfe42`: no such load/compare; `MOV EBX,EDX` and the abs
    computation (`NEG R8D` / `CMOVNS R8D,EDX`) run directly on the 32-bit value.
  In the 32-bit build the argument is already 32-bit, so the truncation is unnecessary - this is
  the same 64-bit-mode inf-width guard class as the `is_cvt64`/inf-flag blocks in
  `set_processor_type` and `init_database`, not a logic difference.

### dirtree_resolve_path
8 diff lines, all width:
- `param_1` is `undefined8 *` vs `undefined4 *`, and the returned cursor is copied field-wise:
  `*param_1 = *puVar1` copies 8 vs 4 bytes, then a byte is copied at `param_1 + 1` (8-byte vs
  4-byte stride);
- the local buffer is `auStack_18[16]` vs `auStackX_8[32]` (stack layout).

### hexplace_t__clone
5 diff lines, all width: the fields at `param_1 + 0x10` and `param_1 + 0x18` are copied as single
8-byte stores in `ida.dll` but as pairs of 4-byte stores in `ida32.dll` (`*(undefined4 *)(puVar2 + 2)`,
`*(undefined4 *)(puVar2 + 3)`), i.e. pointer-sized place_t members.

### navstack_t_stack_clear
36 diff lines, all width/layout:
- `param_1` is `undefined8 *` vs `undefined4 *`; `uVar1` is `undefined8` vs `undefined4`;
- the 8-byte address temporary `uStackX_8` becomes `auStackX_8[2]` (two 4-byte elements), and
  `auStackX_18[2]` becomes `auStackX_18[4]`;
- the loop counter is `longlong lVar4` with `uVar5 = uVar3 - 1` counting down in `ida.dll` vs
  `uint uVar4` counting up (`while (uVar4 < uVar3)`) in `ida32.dll` - the same loop, rewritten;
- the size argument passed to the address-set helper is `8` in `ida.dll` and `4` in `ida32.dll`
  (`FUN(auStackX_18,uVar2,1,&uStackX_8,8,0x41)` vs `FUN(auStackX_18,uVar2,1,auStackX_8,4,0x41)`),
  i.e. `sizeof(ea_t)`.

## Conclusion

Eight more `ida32.dll` exports compared. Four are identical after address normalization
(`bitcountr_zero`, `choose_local_tinfo_and_delta`, `extract_insn_opreprs_from_metadata`, `qwrite`)
and four are width/layout only (`append_disp`, `dirtree_resolve_path`, `hexplace_t__clone`,
`navstack_t_stack_clear`; 72 normalized diff lines). No new logic difference: the logic-differing
set stays at seven exports (`init_database`, `save_database`, `get_loader_name`, `init_plugins`,
`set_processor_type`, `get_idp_name`, `get_loader_name_from_dll`).
