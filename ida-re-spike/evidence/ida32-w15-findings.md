# ida32-w15: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w15` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w15\proj\ida32w15` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap, JDK 25), decompiled by export name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w15\decomp32\` and
`decomp64\`.

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set of the 23 ida32 rounds (F42/F124/F132/F177/F315/F332/F340/
  F341/F349/F372/F381/F384/F385/F394/F396/F400/F404/F408/F411/F417/F424/F429/F433 plus every
  `ida32*-findings.md` file): a word-boundary grep over that corpus returns **0 hits** for all
  eight;
- its `ida.dll` twin has a decompile evidence file in `ida-re\evidence\dll-decomp`.

## Method

- `ida32.dll` and `ida.dll` both load at image base `0x100000000` in this project.
- `normalize_diff.py` (this workspace) normalizes image addresses (`0x1........`), `FUN_*`/
  `func_0x*`/`thunk_FUN_*`, `uRam/lRam/...` globals, `UNK_/DAT_/PTR_` data symbols, `code_r0x*`/
  `joined_r0x*`/`LAB_*` labels and `local_/in_stack_/extraout_` stack temporaries. Numbers, hex
  struct offsets and C types are deliberately kept, so width/layout differences stay visible.
  Full diffs: `zerg-work\ida32-w15\diff-report.txt`.
- Non-width candidates were re-checked in raw disassembly with `scripts\DumpFuncs.java`
  (`asm32.log`, `asm64.log`, `asm32-getword-body.log`, `asm64-getword-body.log`).
- Provenance: the eight `ida.dll` decompiles resolve to exactly the addresses of the recorded
  `dll-decomp` evidence files and are textually identical to them (the only difference is
  `set_forced_operand`'s callee `qfree` printed as `func_0x0001003afc60` - same address
  `0x1003afc60`, symbol resolution only).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `get_word` | `0x10007a3b0` (thunk -> `0x10006db80`) | `0x10007cc40` (thunk -> `0x10006fa30`) | 8 | WIDTH-ONLY (max_ea mask compiled out) |
| `get_sourcefile` | `0x10007a1a0` | `0x10007ca90` | 15 | WIDTH-ONLY (sourcefile element 0xc vs 0x18) |
| `get_xrefpos` | `0x1001ddff0` | `0x1001e7660` | 67 | WIDTH-ONLY (pack node 4 vs 8 bytes; 64-bit-only is_cvt64 compat branch) |
| `set_xrefpos` | `0x1001dee60` | `0x1001e8580` | 26 | WIDTH-ONLY (pack_dd vs pack_dq) |
| `get_frame_var` | `0x10024bd10` | `0x100256d80` | 4 | WIDTH-ONLY (EA param + kernel shift) |
| `get_reg_name` | `0x10021ede0` | `0x10022a030` | 2 | WIDTH-ONLY (kernel shift only) |
| `get_forced_operand` | `0x100079dd0` | `0x10007c650` | 39 | WIDTH-ONLY (max_ea mask compiled out; table stride 4 vs 8) |
| `set_forced_operand` | `0x1001de580` | `0x1001e7c70` | 46 | WIDTH-ONLY (EA param, stack/struct shrink, kernel shift) |

207 normalized diff lines total; 0 logic differences.

## Details

### get_word
Both exports are 4-instruction thunks that load the kernel context and jump to the shared body
(ida32 `0x10006db80`, ida.dll `0x10006fa30`). The bodies are the same two `get_db_byte` reads and
the same `is_big_endian`-style byte swap. Only difference: ida.dll masks the second address,
`(ea+1) & max_ea` (`MOV RDX,[ctx+0x18]; MOV RDX,[RDX+0x10]; AND RDX,R8`), while ida32 passes
`ea+1` directly - in 32-bit mode `max_ea` is `0xffffffff`, so the mask is a no-op and compiled
out. Kernel slot `+0x5a8` vs `+0x668` (the known `-0xc0` shift).

### get_sourcefile
ida32 copies one 8-byte unit (`MOV RAX,[RAX]; MOV [RBX],RAX`) and returns `[RAX+8]`; ida.dll
copies 16 bytes (`MOVUPS`) and returns `[RAX+0x10]`. Same code, `sourcefile_t` element is `0xc`
(`ea_t` 4 + `qstring` 8) in ida32 vs `0x18` (8 + 16) in ida.dll. The container sits at kernel
`+0x428` vs `+0x448` (struct layout shrink). Parameter `undefined4` vs `undefined8` EA.

### get_xrefpos
67 diff lines, dominated by width:
- `netnode_supval` buffer request 6 vs `0xb` (4+2 vs 8+3 packed bytes);
- xrefpos element is 8 bytes in ida32 (stores `dword` EA + `byte`, returns 8) vs `0x10` in
  ida.dll (stores `qword` EA + `byte`, returns `0x10`), i.e. `undefined4 *` vs `undefined8 *`
  output and EA parameter;
- the 32-bit `unpack_dd` result feeds `node2ea` directly (`0xffffffff` is already BADADDR),
  while ida.dll widens `0xffffffff` to `0xffffffffffffffff` in its 4-byte path.

**Nuance:** ida.dll additionally calls `is_cvt64` (`0x1003b6bc0`) and chooses `unpack_dq`
(`0x1003b7f90`) when clear, or `unpack_dd` (`0x1003b7e70`) when set; ida32 calls `unpack_dd`
(`0x1003a8e40`) unconditionally. This is the 64-bit build's compatibility path for reading
legacy 4-byte node values out of a 32-bit database during conversion - a data-format width
branch, not behavior missing from ida32 (ida32 always has 4-byte nodes). Classified width-only,
recorded here explicitly because F433 counted a different `is_cvt64` block as a real difference.

### set_xrefpos
`pack_dd` into a 6-byte buffer vs `pack_dq` into an 11-byte buffer; EA parameters `undefined4`
vs `undefined8`; stack layout only. Same netnode key `0x1b`/tag `0x53` write.

### get_frame_var
One-line forwarder: kernel slot `+0x5a8` vs `+0x668` and the last parameter (`undefined4` vs
`undefined8`, an EA-sized argument) before the shared callee.

### get_reg_name
The single residual difference is the kernel context load `+0x5a8` vs `+0x668`; both bodies are
otherwise instruction-for-instruction the same (52 decompiled lines each).

### get_forced_operand
ida.dll has the 64-bit EA sign-extension guard absent from ida32: after `node+delta` it checks
`ctx[3]->[0x18] == 4`, tests the high 32 bits for `-1`/`1` and masks with `max_ea`
(`AND RBX,[RCX+0x10]`). In ida32 the EA is 32 bits, so `ADD EDI,EAX` is enough. The forced-operand
table stride is 8 vs 4 bytes (`[RAX+RDI*8]` vs `[RAX+RBX*4]`), and `0xffffffffffffffff` vs
`(int)-1` is the BADADDR width.

### set_forced_operand
EA parameter `int` vs `longlong`; kernel slot `+0x5a8` vs `+0x668`; stack frame and
`xrefblk_t` layout shrink (xref `to` field read as `undefined4` at `+4` vs `undefined8` at `+8`);
one callee symbol resolution (`qfree` at `0x1003afc60`). Control flow and call sequence are the
same.

## Conclusion

Eight more `ida32.dll` exports compared (unique total 141 + 8 = 149). All eight are width-only:
4- vs 8-byte EA/node/pointer fields, the `-0xc0` kernel-global shift, struct-element shrink,
BADADDR width, and 64-bit-only max_ea/is_cvt64 guards with no 32-bit counterpart. The
logic-differing set is unchanged at five: `init_database`, `save_database`, `get_loader_name`,
`init_plugins`, `set_processor_type`.
