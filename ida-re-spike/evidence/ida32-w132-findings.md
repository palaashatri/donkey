# ida32-w132: eight more ida32.dll exports compared against their ida.dll twins

Worker: ida32-w132 (swarm worker). Private Ghidra 12.2 project at
`zerg-work/ida32-w132/proj/ida32w132`, ONE import each of `ida32.dll` and `ida.dll`
with `-noanalysis` (8 GB heap via `MAXMEM=8G`, JAVA_HOME jdk-25.0.5.103-hotspot),
both decompiled by name with `ida-re/tools/ghidra-scripts/DecompileSelected.java`.
`ida32.dll` has 1,896 named exports, `ida.dll` 1,897.

## Selection check (against the already-compared record)

Candidates were restricted to exports present in BOTH builds whose names start with
a-c or h-z (d-g belongs to ida32-w127). The compared set was rebuilt from the report's
`### F<n>.` blocks: only blocks that mention ida32 at all were treated as comparison
records, and a candidate counts as compared if its exact name token appears in any of
them (174 such blocks). Every `ida32*.md` findings file under `ida-re/evidence`
(136 files, including all `ida32-w1*` files present: w1, w10-w19, w100-w131) was
searched as a whole token for every candidate name; any mention excludes the name.
424 names survived.

The eight chosen were then re-checked individually:

- Their `ida32.dll` addresses (`0x100117c90`, `0x100049e00`, `0x1001179f0`,
  `0x100119500`, `0x100117bc0`, `0x1001193f0`, `0x10004b3d0`, `0x10004b690`) have
  ZERO occurrences in all `ida32*.md` evidence files and the report.
- Each name appears exactly ONCE in the report - the ida.dll-side documentation lines
  (`hexplace_t` methods decompiled from the shared ida.dll project, report lines
  2728-2734) - and never in an ida32-vs-ida64 F block. The names have ZERO hits in
  `swarm-board.md`.
- None is in the seven-name logic-differing set (`init_database`, `save_database`,
  `get_loader_name`, `init_plugins`, `set_processor_type`, `get_idp_name`,
  `get_loader_name_from_dll`).

## Method

1. Two `-process` runs with `DecompileSelected.java` decompiled the same eight names
   from each build into `decomp32/` and `decomp64/`. All 16 names resolved.
2. Normalized unified diff (`work/diff_pairs.py`), same normalization as the
   preceding ida32 rounds: `lRam/puRam/uRam00000001XXXXXXXX`, `func_0x...`,
   `FUN/LAB/UNK/SUB/thunk_1XXXXXXXX`, `_?DAT_1...`, `code_r0x0*1...`, `(ram,0x1...)`
   and bare `0x1...` address literals -> ADDR; request header dropped. "Raw" = +/-
   lines of the full decompiled text before normalization (so it includes the one
   differing `// resolved:` header line per pair); "Norm" = +/- lines after
   normalization (diff headers excluded).
3. Provenance (`work/crosscheck64.py`): the eight fresh ida.dll decompiles re-diffed
   against the stored `dll-decomp` evidence. 6/8 at 0 residual; `hexplace_t__ea2str`
   differs only by a symbol rendering (`ADDR` vs `get_segm_para`) and
   `hexplace_t__rebase` only by `ADDR` vs `correct_address` - both are unresolved
   thunk names in the fresh `-noanalysis` import, same calls and arguments.

## Summary

| export | ida32.dll address | ida.dll address | raw | norm | verdict |
|---|---|---|---|---|---|
| hexplace_t__ea2str | 0x100117c90 | 0x10011e070 | 74 | 72 | width only (EA text formatting + 64-bit-only max-EA mask) |
| hexplace_t__enter | 0x100049e00 | 0x10004a660 | 50 | 46 | width only |
| hexplace_t__adjust | 0x1001179f0 | 0x10011dd60 | 51 | 49 | width only (64-bit-only max-EA clamp) |
| hexplace_t__print | 0x100119500 | 0x10011f970 | 14 | 8 | width only |
| hexplace_t__deserialize | 0x100117bc0 | 0x10011df60 | 23 | 21 | width only (is_cvt64 compat branch) |
| hexplace_t__next | 0x1001193f0 | 0x10011f850 | 30 | 28 | width only |
| hexplace_t__leave | 0x10004b3d0 | 0x10004bc60 | 24 | 14 | width only |
| hexplace_t__rebase | 0x10004b690 | 0x10004bf20 | 28 | 24 | width only |

Total 294 raw / 262 normalized diff lines; **0 new logic differences**. Every residual
is pointer/EA width, the struct layout it implies, or a 64-bit-only address-space guard.

## Per-export notes

All eight are `hexplace_t` location methods: the EA member at `+0x10`/`+0x18` is
`uint`/`int` in ida32 vs `ulonglong`/`longlong` in ida.dll, and the `-1` sentinel is
`0xffffffff` vs `0xffffffffffffffff`. The host is AMD64 in both builds, so pointers
stay 8 bytes; only `ea_t`-sized members shrink.

- **hexplace_t__ea2str** (0x100117c90 vs 0x10011e070) - same structure: segment/para
  lookup through the `+0x4f0/+0x538` container, `b2a32` vs `b2a64` text rendering,
  same `interr(0x206)`/`swi(3)` overflow path guarded by `under_debugger`, same `0x3a`
  separator write. Widths: kernel `+0x5a8` vs `+0x668`, tree `+0x4f0` vs `+0x538`,
  segment field `+0x17` vs `+0x2b`; ida.dll additionally masks `para*0x10` with the
  max-EA value (`*(...+0x18)+0x18 == 8` check), which cannot trigger in the 32-bit
  address space.
- **hexplace_t__enter** (0x100049e00 vs 0x10004a660) - same three-step body (segment
  hidden-flag clear + `update_segm`, second segment container, name-node flag set),
  same `*param_2 |= 1/2/4` handshake and same `-1` test. Widths: the `-1` accumulator
  is `int` vs `longlong`, kernel `+0x5a8` vs `+0x668`, netnode handle indices
  `+0x9e/+0xa7` vs `+0xa7/+0xb1` qwords (byte fields `+0x4f0/+0x538` vs
  `+0x538/+0x588` - each shifted by the 0x48 container growth), segment flags
  `+0x18` vs `+0x2c`, the name-node byte `+0x20` vs `+0x28`, and the EA stored into
  the place at `+0x10` is 4 vs 8 bytes.
- **hexplace_t__adjust** (0x1001179f0 vs 0x10011dd60) - same lookup/fallback sequence
  (`FUN_100070980`, `FUN_100073ac0`, `FUN_1000750e0`) and same
  `*(... + 0x18) = *(...+0x10) = -iVar & uVar5` stores. Widths: EA `uint` vs
  `ulonglong`, kernel `+0x5a8` vs `+0x668`, sentinel width; ida.dll has the extra
  max-EA clamp (`if (ea == max_ea) ea = BADADDR;`) compiled out of the 32-bit build.
- **hexplace_t__print** (0x100119500 vs 0x10011f970) - same formatter call, same
  `qvsnprintf` size-then-emit with `qvector_reserve`. Only the EA read is `*(uint *)`
  vs `*(undefined8 *)` and the kernel offset shifts by 0xc0.
- **hexplace_t__deserialize** (0x100117bc0 vs 0x10011df60) - same
  `idaplace_t__deserialize()` base call and same length check. ida.dll adds the
  recurring is_cvt64 branch: if not cvt64, `unpack_dq` into the 8-byte EA; else
  `unpack_dd` with `0xffffffff -> BADADDR` sign extension. ida32 has only the
  `unpack_dd` path (its EA is 4 bytes), i.e. the 64-bit-only data-format
  compatibility path.
- **hexplace_t__next** (0x1001193f0 vs 0x10011f850) - same two vtable calls
  (`+0x48` seek, `+0x40` get), same `next_addr()` walk and same
  `-iVar & uVar3` store with `CONCAT71(...,1)` return. Widths only (EA, sentinel,
  kernel object).
- **hexplace_t__leave** (0x10004b3d0 vs 0x10004bc60) - same three flag-driven undo
  actions (`&2` segment container restore, `&1` hidden-flag set + `update_segm`,
  `&4` name-node byte clear). Widths: EA `undefined4` vs `undefined8`, kernel
  `+0x5a8` vs `+0x668`, segment container `+0x4f0` vs `+0x538`, flags `+0x18` vs
  `+0x2c`, name byte `+0x20` vs `+0x28`.
- **hexplace_t__rebase** (0x10004b690 vs 0x10004bf20) - same linear scan over the
  rebase vector (`start <= ea < start + size` then `correct_address(ea,start,delta,
  size,0)` and the same `return 1`), same dead `puVar4 == NULL` test. Widths: EA
  `uint` vs `ulonglong`, return type `undefined4` vs `undefined8`; the record is
  three address-sized fields, stride 16 bytes in ida32 (4 uints) vs 24 in ida.dll
  (3 qwords) - fields at +0/+4/+8 vs +0/+8/+0x10.

## Cross-export notes

Every pair that reaches the kernel singleton shows the established 0xc0 growth of
the 64-bit object (`+0x5a8` vs `+0x668`). The segment container appears at `+0x4f0`
vs `+0x538` (0x48 growth) in ea2str/leave, and enter's two netnode-handle indices
shift by the same 0x48 (`+0x9e/+0xa7` -> `+0xa7/+0xb1` qwords). The `hexplace_t` EA member is the
only address-sized value in the object; the family therefore behaves exactly like
the `place_t` family of F513/F516/F533/F536/F540/F542/F545 - the location
abstraction is address-size-agnostic apart from the EA itself. Two 64-bit-only
guards were seen again (max-EA clamp in adjust/ea2str, is_cvt64 in deserialize).

## Contribution to the running total

8 new unique exports. The coordinator maintains the authoritative total (context:
1,067 after ida32-w131; ida32-w127 is still in flight). The logic-differing set
stays at seven.

## Evidence

Under `zerg-work/ida32-w132/`: `decomp32/*_ida32.dll.c`, `decomp64/*_ida.dll.c`,
`work/diffs/*.diff.txt`, `work/diff-summary.json`, `work/crosscheck64.json`,
`work/diff_pairs.py`, `work/crosscheck64.py`, `work/get_exports.py`,
`work/import.log`, `work/decompile.log`, Ghidra project `proj/ida32w132`.

[done] eight hexplace_t exports (ea2str, enter, adjust, print, deserialize, next, leave, rebase) compared: all width-only, 294 raw / 262 normalized diff lines, no new logic difference
