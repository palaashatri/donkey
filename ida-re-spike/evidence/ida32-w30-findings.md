# ida32-w30: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w30\proj` (`ida32w30`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap, decompiled by name with
`ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual addresses (image base
`0x100000000` for both builds).

## Selection check

Each name was taken from `ida32-dll-exports.txt`, intersected with the ida.dll twins that have
evidence files in `dll-decomp\`, and checked against the already-compared set (all `ida32*-findings.md`
files plus every F-entry section mentioning ida32/ida64 in the report): none of the eight appears in
that set. For each, the twin evidence file exists, and this round's own ida.dll decompilation is
body-identical to the stored evidence file (provenance column below).

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `get_dbg_byte` | `0x1000bd150` | `0x1000c09f0` | 12 | width-only | `dll_get_dbg_byte_1000c09f0.c` (body-identical) |
| `get_auto_state` | `0x1000ed160` | `0x1000f1b60` | 2 | width-only | `dll_get_auto_state_1000f1b60.c` (body-identical) |
| `set_visible_segm` | `0x100081e40` | `0x1000849e0` | 15 | width-only | `dll_set_visible_segm_1000849e0.c` (body-identical) |
| `enumerate_segments_with_selector` | `0x100081720` | `0x100084210` | 51 | width-only | `dll_enumerate_segments_with_selector_100084210.c` (body-identical) |
| `get_stroff_path` | `0x10007a280` | `0x10007cb70` | 4 | width-only | `dll_get_stroff_path_10007cb70.c` (body-identical) |
| `get_fchunk_qty` | `0x100218bc0` | `0x100223ca0` | 2 | width-only | `dll_get_fchunk_qty_100223ca0.c` (body-identical) |
| `find_regvar` | `0x10024d190` | `0x100258330` | 31 | width-only | `dll_find_regvar_100258330.c` (body-identical) |
| `del_hidden_range` | `0x1000795e0` | `0x10007bde0` | 39 | width-only | `dll_del_hidden_range_10007bde0.c` (body-identical) |

Total: 156 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), symbols
`FUN_*`/`func_0x*`/`...Ram*`/`UNK_*`/labels/`xVarN`/stack locals collapsed, metadata comments and
`//` headers dropped, whitespace collapsed. Full unified diff in
`zerg-work\ida32-w30\diff-all.txt`.

- **get_dbg_byte** (12): engine-context global `+0x5a8` vs `+0x668`; debugger object slot
  `+0x1f8` vs `+0x250`; member indices `[0x53]`/`[0x50]` vs `[0x54]`/`[0x51]`; the EAX argument is
  masked `param_2 & 0xffffffff` in ida32 vs passed whole in ida.dll. All from 32- vs 64-bit EA and
  the shifted kernel struct.
- **get_auto_state** (2): context global offset and one nested field pair (`+0x520`/`+0x50` vs
  `+0x5e0`/`+0x70`). Same single load-and-return.
- **set_visible_segm** (15): `segment_t` visibility flag at `+0x18` vs `+0x2c`; the same cache
  invalidation writes as del_hidden_range, in 4-byte fields in ida32 vs 8-byte fields in ida.dll.
  Identical control flow and `update_segm()` call.
- **enumerate_segments_with_selector** (51): context global; segment-container offsets
  (`+0x600` vs `+0x6c0`), selector-vector fields (`+0x58`/`+0x60` vs `+0x60`/`0x68`), element size 4
  vs 8 in `qvector_reserve` and the element stores, record stride `VAR[7]` vs `VAR[6]`, and
  `(int)VAR != -1` vs `VAR != -1` / `return 0xffffffff` vs `-1`. Same two loops, same callback
  invocation order.
- **get_stroff_path** (4): third argument `undefined4` vs `undefined8` (a size/count parameter) and
  the context global offset; both are one tail call into the same helper.
- **get_fchunk_qty** (2): context global offset and the container offset `+0x538` vs `+0x588`.
- **find_regvar** (31): `func_t` header field `+8` vs `+0x10` and regvar vector `+0x40` vs `+0x58`,
  count `+0x38` vs `+0x50`; `BADADDR` literal `0xffffffff` vs `0xffffffffffffffff`; regvar record
  layout makes the name/owner fields `VAR+2`/`VAR+4` (uint*) in ida32 vs `VAR[2]`/`VAR[3]`
  (ulonglong*) in ida.dll and the entry stride 8 uints (0x20) vs 5 qwords (0x28). Same guards,
  same `_stricmp` comparisons, same return paths.
- **del_hidden_range** (39): `hidden_range_t`-like record fields at `+0x4dc`/`+0x4e0`/`+0x4e8` in
  ida32 vs `+0x510`/`+0x518`/`+0x520`/`+0x528` in ida.dll (4-byte EA fields become 8-byte, one
  extra qword initializer), range-container offsets `+0x470`/`+0x488`/`+0x4b0` vs
  `+0x498`/`+0x4b8`/`+0x4e0`, EA comparisons cast to `uint` vs `ulonglong`, and the low/high dword
  read of the range start (`*(int *)(VAR + 1)` on a uint* vs `(int)VAR[1]` on a longlong*).
  Same branch structure, same callback call and same cleanup calls.

## Evidence

- Workspace: `C:\Users\palaa\code\zerg-work\ida32-w30\` (proj, decomp32, decomp64, logs,
  scripts\normalize_diff_w30.py, diff-all.txt).
- Import logs: `logs\import-ida32.log`, `logs\import-ida64.log`; decompile logs:
  `logs\decomp32.log`, `logs\decomp64.log`.
- Twin .c files under `ida-re\evidence\dll-decomp\` as listed in the table.
