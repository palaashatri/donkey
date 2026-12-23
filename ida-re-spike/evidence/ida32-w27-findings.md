# ida32-w27: 64-bit vs 32-bit comparison of eight more ida32.dll exports

Worker: `ida32-w27` (swarm). Own scope: comparison of eight `ida32.dll` functions against their
`ida.dll` twins. Private Ghidra 12.2 project `zerg-work\ida32-w27\proj\ida32w27` (one import each
of `ida32.dll` and `ida.dll`, `-noanalysis`, 8 GB heap `MAXMEM=8G`, JDK 25), decompiled by export
name with `ida-re\tools\ghidra-scripts\DecompileSelected.java` into `zerg-work\ida32-w27\decomp32\`
and `decomp64\`, normalized and diffed with `zerg-work\ida32-w27\scripts\normalize_diff_w27.py`
(same rules as ida32-w22..w26: image addresses, `FUN_*`/`func_0x*`/`thunk_*`, globals,
`UNK_/DAT_/PTR_`, labels and temporaries replaced; numbers, hex struct offsets and C types kept).
Full normalized diff: `zerg-work\ida32-w27\diff-all.txt`.

Provenance: every fresh `ida.dll` decompile is **body-identical** to the recorded
`dll-decomp\dll_<name>_<addr>.c` evidence file (byte comparison after dropping the 3-line header).

## Selection

Each of the eight was verified:

- present in `ida-re\evidence\ida32-dll-exports.txt`;
- **not** in the already-compared set (`zerg-work\ida32-w25\already_compared.txt`, 256 names from
  the 34 prior rounds, plus the 8 names of round w26) - also zero mentions in the
  `ida32*findings*.md` corpus for all eight;
- its `ida.dll` twin has an exact-name decompile evidence file `dll_<name>_<addr>.c` in
  `ida-re\evidence\dll-decomp`.

Chosen as core engine surface: kernel/database state accessors (`get_idp_name`,
`get_import_module_qty`, `is_loaded`), type and string contents (`get_tinfo_size`,
`get_strlit_contents`), netnode manager (`netnode_charval`, `netnode_hashnext`) and kernel
shutdown (`term_kernel`).

## Summary

| export | ida32.dll address | ida.dll address | diff lines | verdict |
|---|---|---|---|---|
| `get_idp_name` | `0x1000a1b90` | `0x1000a4eb0` | 12 | **LOGIC DIFFERENCE** (ida32 strips a trailing `32`) |
| `get_import_module_qty` | `0x1002f61a0` | `0x100302b40` | 2 | WIDTH-ONLY |
| `get_strlit_contents` | `0x10002d470` | `0x10002d5b0` | 2 | WIDTH-ONLY |
| `get_tinfo_size` | `0x1000de280` | `0x1000e1ea0` | 4 | WIDTH-ONLY |
| `is_loaded` | `0x10007a8f0` | `0x10007d1e0` | 4 | WIDTH-ONLY |
| `netnode_charval` | `0x1003591c0` | `0x100367ba0` | 12 | WIDTH-ONLY (64-bit node cache field) |
| `netnode_hashnext` | `0x100356600` | `0x100364130` | 4 | WIDTH-ONLY |
| `term_kernel` | `0x100055ae0` | `0x1000571b0` | 2 | WIDTH-ONLY (build-specific cookie global) |

**Total 42 normalized diff lines, 1 logic difference.** Running total: 245 ida32.dll exports
directly compared (237 + these 8); the logic-differing set grows from five to six:
`init_database`, `save_database`, `get_loader_name`, `init_plugins`, `set_processor_type`,
`get_idp_name`.

## Per-pair notes

### get_idp_name - 12 diff lines - LOGIC DIFFERENCE
Both builds copy the processor-module name, cut it at the first `'.'` and lower-case the result.
ida32 then applies an extra second truncation that ida.dll does not have (raw decompile,
`decomp32\dll_get_idp_name_1000a1b90.c` lines 19-23):

```c
pcVar3 = (char *)func_0x0001015e16a8(param_1,0x2e);      /* strchr(param_1, '.') */
if ((((pcVar3 != (char *)0x0) && (*pcVar3 = '\0', param_1 + 2 < pcVar3)) && (pcVar3[-2] == '3'))
   && (pcVar3[-1] == '2')) {
  pcVar3[-2] = '\0';
}
```

ida.dll (`decomp64\dll_get_idp_name_1000a4eb0.c` lines 20-23) only does `*puVar4 = 0`. So for a
processor module whose base name ends in `32` before the extension (e.g. `foo32.dll`), ida32
reports `foo` while ida.dll reports `foo32`; the `param_1 + 2 < pcVar3` guard keeps names such as
`32.dll` unchanged. This is the same `32`-suffix-strip pattern already recorded for
`get_loader_name` (F404). Kernel offsets differ as usual: `+0x5a8`/`+0x518` (ida32) vs
`+0x668`/`+0x5d8` (ida64).

### get_import_module_qty - 2 diff lines
Single kernel read; only the kernel struct offsets differ (`+0x5a8`/`+0x728` vs
`+0x668`/`+0x780`). No logic difference.

### get_strlit_contents - 2 diff lines
Thin forwarder to the internal strlit helper. Only the second parameter type differs,
`undefined4` vs `undefined8` (EA width). No logic difference.

### get_tinfo_size - 4 diff lines
Type-descriptor lookup through the kernel type table; only the kernel global field offsets
differ (`+0x640` vs `+0x700`, the same field shifted by the 0xc0 kernel-struct difference).
All subsequent type logic is line-identical. No logic difference.

### is_loaded - 4 diff lines
Parameter is `undefined4` (EA) in ida32 vs `undefined8` in ida64, plus the kernel offset
`+0x5a8` vs `+0x668`. Same call and same masked return expression. No logic difference.

### netnode_charval - 12 diff lines
Widths only: node number `int` vs `longlong`, EA parameter `undefined4` vs `undefined8`, global
`+0x5e8` vs `+0x6a8`. The one structural diff is the 64-bit node cache: ida64 loads
`plVar1[1]` and falls back to `*plVar1` when it is null, then reads the tag string at struct
offset `+0x35`; ida32 has no cache field and reads `*puVar1` with the tag at `+0x2d`
(exactly one pointer-width earlier). Same operation, layout consequence only.

### netnode_hashnext - 4 diff lines
Forwarder into the hash manager. Node number `undefined4` vs `undefined8` and global
`+0x5e8` vs `+0x6a8`. No logic difference.

### term_kernel - 2 diff lines
Line-for-line identical shutdown sequence (netnode/plugin/type/undo teardown, temp-file
directory cleanup, qvector bookkeeping). The only diff is the stack-protector cookie global:
`_DAT_101f9c240` (ida32) vs `_DAT_101fb7140` (ida64), both XORed with the stack slot and
checked by the same `__security_check_cookie` tail. Build-specific global, no logic difference.
