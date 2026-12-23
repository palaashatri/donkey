# dbidentity corroboration note - `.i64` identity mapping (`db_info+0x7a0/+0x7a8`)

Scope: independent re-read of the evidence behind F83 (`db_info+0x7a0` = `$ nmSerN` handle,
`+0x7a8` = cached `altval(-1)`) and F86 (named netnode -> initializer). No new Ghidra run was made;
this note only corroborates or qualifies existing evidence files. The report and board are untouched.

## 1. Independently supported by the evidence

- **Slot binding (F83) is directly observed, not inferred.** The decompiled initializer
  `FUN_100206d30` (`cand-7a0-0x100206d30.c`, identical copy `netnode-init-100206d30.c`) contains:
  `lVar1 = *(param_1 + 0x668);`
  `netnode_check(lVar1 + 0x798, "$ nmSerEA", 0, 1);`
  `netnode_check(lVar1 + 0x7a0, "$ nmSerN", 0, 1);`
  `*(lVar1 + 0x7a8) = netnode_altval(*(lVar1 + 0x7a0), -1, 0x41);`
  i.e. `+0x7a0` is the `$ nmSerN` node handle and `+0x7a8` caches its alt-value at tag/index `-1`.
- **The names are real literals in `ida.dll`**: `netnode-name-vas.json` gives
  `$ nmSerN -> 0x10199c6b8`, `$ nmSerEA -> 0x10199c6c8`.
- **Both nodes exist in the real database**: `i64-all-netnode-names.txt` (62 unique `$`-prefixed
  strings) lists `$ nmSerN` and `$ nmSerEA`. So the node is persisted in a real `.i64`, not just
  referenced by code.
- **The cached value is written back at save/flush**: `caller-7a0-10020b7f0.c` (`save_database`) and
  `caller-7a0-10020b500.c` (`flush_buffers`) both read `[db_info+0x7a8]` and call
  `netnode_supset(*(db_info+0x7a0), -1, &value, 8, 0x41)`. This supports "counter cached in memory,
  persisted in the node".
- **Instruction-level corroboration**: `scan-7a0.log` shows the exact hits
  (`100206d30`: `LEA RCX,[RDI+0x7a0]`, `MOV RCX,[RDI+0x7a0]`, `MOV [RDI+0x7a8],RAX`;
  `10020b500`/`10020b7f0`: reads of `+0x7a8`/`+0x7a0`). Of 193 operand hits, these are the only
  ones in the save/flush path.
- **Second binding site**: `netnode-init-100131fa0.c` re-opens `"$ nmSerN"` and `"$ nmSerEA"` with
  `FUN_1003637b0` and stores the handles at `db_info+0x7a0`/`+0x798` after adjusting the address
  at `ctx+0x5d0` and an `inf` metadata field (`0x5e`). `netnode-init-summary.txt` lists
  `$ nmSerEA, $ nmSerN -> FUN_100131fa0`.

## 2. Claims that are only inferred

- **"Identity" is not demonstrated.** Nothing in the evidence ties `+0x7a8` (or the `$ nmSerN`
  node) to the 16-byte GUID-like database id at `.i64` header offset `0x60`
  (`i64-header-hexdump.txt`). The supported reading is *state/counter node*; "identity" is an
  interpretation. The header GUID is the only field for which an identity role is even suggested,
  and it is unrelated by evidence.
- **"altval(-1) = last used index"**: that `-1` is the "last used" index and that the value is
  monotonic is inferred from the name (`nmSerN`/`nmSerEA`, plausibly "name serial number"/"name
  serial EA") and from the write-back. No increment site has been identified.
- **Ownership of the other `+0x7a0/+0x7a8` accesses is unverified**: `scan-7a0.log` also shows
  `FUN_100063870` writing `-1` to `[RSI+0x7a0]` and `R15` to `[RSI+0x7a8]`, and `FUN_10008a540`
  reading both. Whether `RSI` is the same `db_info` object is not established.
- **Cross-check, not proof**: the same save/flush block writes `inf` indices `0x5a`/`0x5b`
  (entries 90/91, negative keys `-3`/`-4`, unnamed in `inf-field-table.txt`) right after the
  counter write-back. This supports "counter is saved database metadata", not "identity".
- **F53 prose is stale**: F53 says no name obviously belongs to the `+0x7a8` value, yet its own
  evidence file (`i64-all-netnode-names.txt`) lists `$ nmSerN` and `$ nmSerEA`; F83 already notes
  this. The earlier `i64-netnode-names.txt` subset (with offsets) contains only
  `$ PE header`, `$ loader name`, `$ patches`, `$ fixups` - it does not contradict, it is just
  incomplete.

## 3. Other `db_info` slot bindings (from `FUN_100206d30`)

| db_info slot | bound object | binding call | evidence file(s) |
|---|---|---|---|
| `+0x798` | `$ nmSerEA` netnode handle | `netnode_check` | `cand-7a0-0x100206d30.c`, `netnode-init-100206d30.c`, `scan-7a0.log`, `netnode-name-vas.json` |
| `+0x7a0` | `$ nmSerN` netnode handle | `netnode_check` | same as above; re-bound in `netnode-init-100131fa0.c` |
| `+0x7a8` | cached `altval(-1)` of `+0x7a0` | `netnode_altval` | `cand-7a0-0x100206d30.c`; written back in `caller-7a0-10020b7f0.c`, `caller-7a0-10020b500.c` |
| `+0x7c8` | `$ fixups` netnode handle | `netnode_check` | `cand-7a0-0x100206d30.c`; `netnode-name-initializers.json` (`$ fixups` -> 100099f10, 100206d30, 1015f5180) |
| `+0x788` | `$ patches` netnode handle | `FUN_100363aa0` | `cand-7a0-0x100206d30.c`; `netnode-name-initializers.json` (`$ patches` -> 100206d30, 1015f5df0) |
| `+0x738` | `$ imports` netnode handle | `FUN_100363aa0` | `cand-7a0-0x100206d30.c`; `netnode-name-initializers.json` (`$ imports` -> 100206d30, 1002fca60, 1015f5500) |

Supporting name-initializer context from `netnode-init-summary.txt`:
`$ fixups, $ refinfo handlers -> FUN_100099f10`, `$ patches -> (1015f5df0)`,
`$ imports -> (1002fca60, 1015f5500)`.

**Contradiction to resolve**: F71 states that loaded IDS modules are tracked in the netnode at
`db_info+0x738`, while F83's decompilation binds `+0x738` to `$ imports`. Both cannot be the same
slot unless `$ imports` also carries IDS-module records (tag `-2`).

## 4. Strongest remaining unknown and one concrete next query

**Unknown**: what the 8-byte value in `$ nmSerN` actually counts and how it is advanced - the
evidence proves only "cached alt-value persisted on save", not whether it is a name-serial
allocator, a netnode-number allocator, or something else.

**Next query**: decompile `FUN_10008a540` in the analyzed `ida.dll` and check whether its `RSI`
base is `ctx+0x668` (`db_info`), then trace what it does with `[RSI+0x7a0]`/`[RSI+0x7a8]`;
pair the result with `FUN_100063870`, which writes `-1` and `R15` to the same two slots
(`scan-7a0.log`). That single decompile decides whether these accesses are the counter's
increment/consume path or an unrelated object with the same displacement.
