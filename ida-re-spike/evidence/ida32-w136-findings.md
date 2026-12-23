# ida32-w136: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: ida32-w136 (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Nothing else was touched; the shared Ghidra projects were not used.

## Selection

Each of the eight was checked against the already-compared list in the report and against every
`ida-re\evidence\ida32-w1*-findings.md` file present at pick time (plus the older
ida32core/ida32next/ida32next2/ida32more/ida32-verdicts files), and the swarm board:

- present in `ida-re\evidence\ida32-dll-exports.txt` (and in `ida-dll-exports.txt`, so a twin exists);
- no comparison context anywhere in that corpus (word-boundary grep): `openR`, `openRT`,
  `readbytes`, `writebytes` have zero mentions; `serialize_tinfo` is only noted by ida32-w61 as
  having had no ida.dll evidence file (never compared); `qcopyfile`, `qrename`, `qsplitfile` only
  appear once each as callees in the narrative of other functions in the report;
- names starting with d, e, f or g were excluded (ida32-w127's slice).

Chosen: `openR`, `openRT`, `readbytes`, `writebytes`, `serialize_tinfo`, `qcopyfile`, `qrename`,
`qsplitfile`.

## Method

1. `ida32.dll` and `ida.dll` (IDA Professional 9.3) imported once each into the private Ghidra 12.2
   project `C:\Users\palaa\code\zerg-work\ida32-w136\proj` (project `ida32w136`) with
   `-noanalysis`, `GHIDRA_HEADLESS_MAXMEM=8G`, JAVA_HOME =
   `C:\Program Files\Microsoft\jdk-25.0.5.103-hotspot`.
2. One `-process` run per program with `ida-re\tools\ghidra-scripts\DecompileSelected.java`
   decompiled all eight names by export name into `zerg-work\ida32-w136\decomp32\` and
   `decomp64\`.
3. Each pair diffed with `zerg-work\ida32-w136\diff_pairs.py`, using the same normalization rules
   as ida32core/ida32-w1/ida32-w135: image addresses (`0x1XXXXXXXX`), `FUN/LAB/UNK/SUB/thunk_`,
   `func_0x...`, `uRam/lRam/...` globals, `_?DAT_`, `code_r0x` labels and `(ram,0x1...)` become
   `ADDR` placeholders; the 3-line file header is dropped. Full diffs: `diff-all.txt`.
   A second pass (`residual.py`) additionally normalizes the `/* 0xADDR  ordinal  name */`
   address comment so only real code differences remain.
4. Every residual line was adjudicated by reading the surrounding decompiled code.

## Summary

| export | ida32.dll address | ida.dll address | normalized-equal | diff lines (raw) | code diff lines after comment normalization | verdict |
|---|---|---|---|---|---|---|
| `openR` | `0x1003abdb0` | `0x1003badd0` | no | 2 (8) | 0 | identical code; only the address comment differs |
| `openRT` | `0x1003abe00` | `0x1003bae20` | no | 2 (8) | 0 | identical code; only the address comment differs |
| `readbytes` | `0x101927f50` | `0x10193f910` | no | 2 (2) | 0 | identical code; only the address comment differs |
| `writebytes` | `0x101927fb0` | `0x10193f970` | no | 2 (2) | 0 | identical code; only the address comment differs |
| `serialize_tinfo` | `0x1000de840` | `0x1000e2460` | no | 4 (4) | 2 | width only |
| `qcopyfile` | `0x1003ac710` | `0x1003bb730` | no | 2 (58) | 0 | identical code; only the address comment differs |
| `qrename` | `0x1003ac370` | `0x1003bb390` | no | 2 (16) | 0 | identical code; only the address comment differs |
| `qsplitfile` | `0x1003a5fe0` | `0x1003b5000` | no | 2 (4) | 0 | identical code; only the address comment differs |

Total: 18 normalized diff lines (raw 102); 2 residual code lines, both in `serialize_tinfo`.

## Per-export notes

- `openR` (`0x1003abdb0` vs `0x1003badd0`): body is the same `FUN(param_1, &UNK, 0x40)` open
  helper with the same null check; the only diff line is the decompiler's
  `/* 0x3abdb0  1254  openR */` vs `/* 0x3badd0  1255  openR */` comment (address and export
  ordinal).
- `openRT` (`0x1003abe00` vs `0x1003bae20`): same shape as `openR` (`FUN(param_1, &UNK, 0x40)`,
  same branch), only the address/ordinal comment differs.
- `readbytes` (`0x101927f50` vs `0x10193f910`): one forwarding call `qread(param_1, param_2,
  (longlong)param_3)` with the same short-read test `iVar2 != param_3` in both; only the comment
  differs.
- `writebytes` (`0x101927fb0` vs `0x10193f970`): same stack buffer `auStackX_10[6]`,
  `auStackX_10[0] = param_2`, same `param_4 != '\0'` branch; only the comment differs.
- `serialize_tinfo` (`0x1000de840` vs `0x1000e2460`): one forwarding call
  `FUN(*(kernel + off), param_1..param_5)`; the kernel global field is `+0x5a8` in ida32.dll vs
  `+0x668` in ida.dll - the standard `-0xc0` database-object shift seen in every earlier ida32
  round - plus the address comment. Width only.
- `qcopyfile` (`0x1003ac710` vs `0x1003bb730`): identical after normalization (the 58 raw diff
  lines are all address/name-placeholder lines); same local `uStack_30 = &UNK` and the same
  `FUN()` call sequence.
- `qrename` (`0x1003ac370` vs `0x1003bb390`): identical after normalization; same
  `uVar4 = 0xffffffff` initialization and `FUN(&lStack_20, param_1)` call.
- `qsplitfile` (`0x1003a5fe0` vs `0x1003b5000`): identical after normalization; same
  `func(param_1, 0x2e)` ('.' scan) and null test.

## Cross-export note

No logic difference was found in any of the eight. Seven pairs are code-identical once addresses
and the address comment are normalized; `serialize_tinfo` shows only the usual `-0xc0` kernel
field shift caused by 32-bit EAs. This keeps the logic-differing set at seven exports
(init_database, save_database, get_loader_name, init_plugins, set_processor_type, get_idp_name,
get_loader_name_from_dll).

## Evidence

- Decompiles: `zerg-work\ida32-w136\decomp32\` (ida32.dll), `zerg-work\ida32-w136\decomp64\`
  (ida.dll) - one `.c` file per export per build, named with the resolved address.
- Diffs: `zerg-work\ida32-w136\diff-all.txt`; scripts `diff_pairs.py`, `residual.py`;
  candidate verification `verify8.py`, `candidates2.txt`.

[done] eight exports (openR, openRT, readbytes, writebytes, serialize_tinfo, qcopyfile, qrename, qsplitfile) compared: 7 code-identical after normalization, serialize_tinfo width-only (kernel +0x5a8 vs +0x668); no logic difference
