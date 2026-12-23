# ida32-w38: eight more ida32.dll functions vs their ida.dll twins

Scope: comparison of eight core `ida32.dll` exports against their `ida.dll` counterparts.
Private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\ida32-w38\proj` (`ida32w38`), one import
each of `ida32.dll` and `ida.dll` with `-noanalysis`, 8 GB heap (`GHIDRA_HEADLESS_MAXMEM=8G`),
decompiled by name with `ida-re\tools\ghidra-scripts\DecompileSelected.java`. Addresses are virtual
addresses (image base `0x100000000` for both builds).

## Selection check

Pool: `ida32-dll-exports.txt` (1,896 exports), restricted to names with an ida.dll twin evidence
file `dll_<name>_<addr>.c` in `dll-decomp\` (1,772 names). Each pool name was then checked against
the already-compared set (all `ida32*.md` findings files plus the full report text, whole-word
matched): 57 names remain unmentioned. Each of the eight chosen names was additionally verified by
a whole-word search across every `.md`/`.txt` in `ida-re\evidence`: the only hits are the export
tables (`ida-dll-exports.txt`, `ida32-dll-exports.txt`, `gmcp-imports.txt`) and the string dump
(`ida-dll-strings.txt`) - i.e. **no comparison document mentions any of them**. Names chosen
(remaining core SDK surface - location types and the location-history container):
`idaplace_t__equals`, `idaplace_t__serialize`, `idaplace_t__deserialize`,
`simpleline_place_t__compare`, `simpleline_place_t__generate`, `tiplace_t__equals`,
`tiplace_t__serialize`, `lochist_t_size`.

## Results

| export | ida32 addr | ida.dll addr | diff lines | verdict | twin evidence |
|---|---|---|---|---|---|
| `idaplace_t__equals` | `0x1000a23e0` | `0x1000a5760` | 4 | width-only (`uint` vs `ulonglong` field at +0x10) | `dll_idaplace_t__equals_1000a5760.c` (body-identical) |
| `idaplace_t__serialize` | `0x1000a2880` | `0x1000a5c10` | 6 | width-only (`pack_dd`/4-byte field vs `pack_dq`/8-byte field, stack buffer sizes) | `dll_idaplace_t__serialize_1000a5c10.c` (body-identical) |
| `idaplace_t__deserialize` | `0x1000a2220` | `0x1000a5560` | 24 | width-only (EA 4 vs 8 bytes; ida.dll-only `is_cvt64` compat branch + `max_ea` mask) | `dll_idaplace_t__deserialize_1000a5560.c` (body-identical) |
| `simpleline_place_t__compare` | `0x100117470` | `0x10011d7d0` | 0 | identical (alias of `simpleline_place_t__compare2` in both) | `dll_simpleline_place_t__compare_10011d7d0.c` (body-identical) |
| `simpleline_place_t__generate` | `0x100117870` | `0x10011dbe0` | 0 | identical (one callee address differs) | `dll_simpleline_place_t__generate_10011dbe0.c` (body-identical) |
| `tiplace_t__equals` | `0x100120e90` | `0x100127390` | 0 | identical (one-line wrapper over `tiplace_t__compare2`) | `dll_tiplace_t__equals_100127390.c` (body-identical) |
| `tiplace_t__serialize` | `0x1001215b0` | `0x100127aa0` | 0 | identical (same `pack_dq` of the 8-byte field at +0x18 in both) | `dll_tiplace_t__serialize_100127aa0.c` (body-identical) |
| `lochist_t_size` | `0x100048e20` | `0x100049680` | 0 | identical (ICF-shared `is_control_tty` no-op stub `return 0;` in both) | `dll_lochist_t_size_100049680.c` (body-identical) |

Total: 34 normalized diff lines, **0 logic differences**. No new logic-differing export; the
six-export set (init_database, save_database, get_loader_name, init_plugins, set_processor_type,
get_idp_name) is unchanged. Unique ida32 exports compared: 325 + 8 = 333.

## Per-export adjudication

Normalization: addresses `0x1........` -> `ADDR` (0x100000000 kept as `LIMIT`), `FUN_*`/
`func_0x*`/`UNK_*`/`DAT_*`/`LAB_*`/`*Ram*` and `_DAT_*` names collapsed, `xVarN`/`param_N`/
stack locals renamed, comments and `//` headers dropped, whitespace and statement layout collapsed.
Full unified diffs in `C:\Users\palaa\code\zerg-work\ida32-w38\diffs\`; script
`C:\Users\palaa\code\zerg-work\ida32-w38\normdiff.ps1`.

- **idaplace_t__equals** (4): both builds compare the field at `+0x10` with `==` then `<` and return
  the same `1` / `0xffffffff` / `0` triple; the field is read as `uint` in ida32 and `ulonglong` in
  ida64 (EA width). Same control flow, same constants.
- **idaplace_t__serialize** (6): same `FUN_10004b530(out, *(u32 *)(param_1 + 8))` prefix and the same
  overflow-guarded `qvector` append; the EA field at `+0x10` is packed with `pack_dd` in ida32 and
  `pack_dq` in ida64, and the two stack arrays shrink from 10/6 to 5/3 bytes to match (4- vs 8-byte
  packed EA). Same pack library, same append logic.
- **idaplace_t__deserialize** (24): ida32 reads two `unpack_dd` values and stores 4-byte fields at
  `+8`/`+0x10`. ida.dll has the same skeleton plus its 64-bit compatibility path: `is_cvt64`
  (`func_0x1003b6bc0` - the same address cited in F433/F436) selects `unpack_dq` or a sign-extended
  `unpack_dd` (`0xffffffff` -> `-1`), the result is masked with `max_ea` (`ctx[+0x668] -> [+0x18]
  -> [+0x10]`) and normalized to BADADDR, then stored as 8 bytes. This is the 64-bit build's
  legacy-4-byte-node/32-bit-database conversion path, which ida32 never needs because its nodes and
  EAs are always 4 bytes - the same width-only adjudication as `get_xrefpos`/`get_forced_operand`
  in ida32-w15. No behavior is missing from ida32.
- **simpleline_place_t__compare** (0): same two comparisons on the 4-byte field at `+0x10`,
  returning `0xffffffff` / `0` / `1`. Twice-named alias (`compare` = `compare2`) in both builds.
- **simpleline_place_t__generate** (0): identical body - same bounds check against the line vector,
  same `qalloc_or_throw` + copy of the line text, same 0x18-byte `qvector` element fields
  (ptr/len/len), same `\x04` default colored-address byte, same `+0x1c` address store. Only the
  `memcpy` callee address differs between builds.
- **tiplace_t__equals** (0): one-line wrapper `return tiplace_t__compare2() == 0;` in both.
- **tiplace_t__serialize** (0): same two `FUN_10004b530` writes and the same `pack_dq` of the
  8-byte field at `+0x18` - in this function both builds already use the 8-byte pack, so the pair is
  fully identical, not merely width-equivalent.
- **lochist_t_size** (0): both resolve to the same ICF-shared no-op stub (`is_control_tty` /
  `qwait_timed` / `lochist_t_*` aliases at one address) whose only statement is `return 0;`. Same
  aliasing pattern in both builds, with export ordinals shifted by +1 in the 64-bit build.

## Provenance

My ida.dll decompilations match the stored `dll-decomp` evidence after normalization with
**0 diff lines for all eight** (checked file-by-file; diffs under `zerg-work\ida32-w38\prov\`).
Raw output is in `zerg-work\ida32-w38\decomp32` / `decomp64`, headless logs in `logs\`.

[done]
