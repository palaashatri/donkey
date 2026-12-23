# Plugin chain level 2: main vtables of eh34, golang and objc (swarm `plugin-chain-w2`)

Follows the main vtable (pointer at object `+0x00`) of three plugin state objects one level deeper than
the constructor-level entries F312/F313 (golang), F317 (objc) and F318 (eh34):
dump the table, then decompile its first code slots. Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `eh34.dll` | 449,024 | `920755ED553459B628728AD56691B40FA7BF28CF4BB2878E5C0EE2127CD44114` | `zerg-work\plugin-chain-w2\dlls\eh34.dll` |
| `golang.dll` | 134,656 | `9E2632E3292B53BA32E9B6744162D4A14595441905EBD442E6E38CEA2D3D90FC` | `zerg-work\plugin-chain-w2\dlls\golang.dll` |
| `objc.dll` | 188,928 | `026E9888351D8B353A87249650DBED75F68BE47563D8781660BC0F64C820B2E8` | `zerg-work\plugin-chain-w2\dlls\objc.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all three.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w2\project` (project `pcw2`), 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and
  `ida-re\ghidra-project` were not opened or modified.
- Imports are `-noanalysis` PE imports. Because of that, functions described by `.pdata` exist only as
  one-instruction placeholders; `ProbeVtable.java` therefore removes the placeholder, disassembles the
  real flow with `DisassembleCommand`, recreates the function and decompiles it.
- Scripts (in `zerg-work\plugin-chain-w2\scripts`): `DumpQwords.java` (table dump, from
  `ida-re\tools\ghidra-scripts`), `ProbeVtable.java` (dump + targeted decompile), `PrintStrings.java`,
  `DebugFn.java`. Raw logs in `zerg-work\plugin-chain-w2\logs`.
- Representative command:
  `analyzeHeadless <project> pcw2 -import <dll> -noanalysis -scriptPath <scripts> -postScript DumpQwords.java <vtable> <n> -postScript ProbeVtable.java <vtable> <n> <m>`

The vtable addresses are static data addresses, so no runtime was needed.

---

## 1. eh34.dll - main vtable `UNK_18005fa10` @ `0x18005fa10`

This is the pointer stored at object `+0x00` by the constructor `FUN_1800533f0` (F318).

Raw qword dump (16 qwords, `DumpQwords.java`):

```
[ 0] 18005fa10 = 0x0000000180005e20
[ 1] 18005fa18 = 0x00000001800542f0
[ 2] 18005fa20 = 0x0000343678786568
[ 3] 18005fa28 = 0x706d6f63203a6125
[ 4] 18005fa30 = 0x656d69742d656c69
[ 5] 18005fa38 = 0x6973736f706d6920
[ 6] 18005fa40 = 0x00007974696c6962
[ 7] 18005fa48 = 0x000000018005fca8
[ 8] 18005fa50 = 0x0000000180055128
[ 9] 18005fa58 = 0x0000000000000000
[10] 18005fa60 = 0x000000018005fd20
[11] 18005fa68 = 0x0000000180004870
[12] 18005fa70 = 0x0000000180009290
[13] 18005fa78 = 0x000000018005fe78
[14] 18005fa80 = 0x0000000180004870
[15] 18005fa88 = 0x0000000180009290
```

Interpretation: this is not a pure vtable. Only `[0]` and `[1]` are interface slots; `[2]..[6]` is inline
string data (`"hexx64: %a: compile-time impossibility"`, little-endian qwords), and from `[7]` onward the
region holds repeating groups of a data pointer followed by one or two code pointers (e.g. `[7] data,
[8] FUN_180055128`; `[13] 0x18005fe78, [14] FUN_180004870, [15] FUN_180009290`), i.e. several small
interface records packed into one table area.
`[8]` itself is the vtable of a 0x18-byte sub-object: the destructor at `[8]` stores `0x18005fa50`, which is
`0x18005fa10 + 0x40` - the interior-interface-pointer pattern recorded in F325.

### Slot [0] `FUN_180005e20` @ `0x180005e20` - availability predicate

```c
undefined1 FUN_180005e20(void)
{
  return 1;
}
```

Returns 1 unconditionally (the "plugin usable" predicate). Matches the constructor-level note in
`eh34-plugin-findings.md` §2.4.

### Slot [1] `FUN_1800542f0` @ `0x1800542f0` - deleting destructor of the 0xdb0-byte plugin object

```c
undefined8 * FUN_1800542f0(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18005fa10;
  FUN_18000aa20(param_1 + 0xd);
  func_0x0001800550d2(_DAT_18006b280);
  FUN_180053770(param_1 + 0xd);
  *param_1 = &UNK_18005f200;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180054ee6(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0xdb0);
  }
  return param_1;
}
```

Reinstalls the main vtable, tears down the embedded sub-object at `+0xd`, clears the module data at
`DAT_18006b280` (the `set_module_data` target of init), swaps the vptr to `UNK_18005f200` (base class),
and frees with size `0xdb0` when flag bit 0 is set (`param_2 & 4` selects the CFG-guarded free path).

### Slot [8] `FUN_180055128` @ `0x180055128` - destructor of a 0x18-byte sub-object

```c
undefined8 * FUN_180055128(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18005fa50;
  if ((param_2 & 1) != 0) {
    func_0x0001800550e4(param_1,0x18);
  }
  return param_1;
}
```

Stores the interior table pointer `0x18005fa50` (= main table + 0x40) and frees 0x18 bytes. Shows the
main table doubles as a set of interface views at offsets 0x00 and 0x40 (F325 idiom).

Summary: the eh34 main interface is minimal - one predicate and one destructor - with the plugin's real
work living in the sub-objects and the hexx64 decompiler callbacks (F318). No new report claim to correct.

---

## 2. golang.dll - main vtable `UNK_180019448` @ `0x180019448`

This is the pointer stored at object `+0x00` by the constructor `FUN_180001d30` (F312).

Raw qword dump (26 qwords):

```
[ 0] 180019448 = 0x0000000180013ac0
[ 1] 180019450 = 0x0000000180002f70
[ 2] 180019458 = 0x643a676e616c6f67     "golang:d"
[ 3] 180019460 = 0x6e615f7463657465     "etect_an"
[ 4] 180019468 = 0x0065737261705f64     "d_parse\0"
[ 5] 180019470 = 0x6120746365746564     "detect a"
[ 6] 180019478 = 0x657372617020646e     "nd parse"
[ 7] 180019480 = 0x20676e616c6f6720     " golang "
[ 8] 180019488 = 0x617461646174656d     "metadata"
[ 9] 180019490 = 0x0000000000000000
[10] 180019498 = 0x68744f2f74696445     "Edit/Oth"
[11] 1800194a0 = 0x6c67676f542f7265     "er/Toggl"
[12] 1800194a8 = 0x726564726f622065     "e border"   (full strings below)
[13] 1800194b0 = 0x0000000000000000
[14] 1800194b8 = 0x0003000200010000
[15] 1800194c0 = 0x0007000600050004
[16] 1800194c8 = 0xffffffff00010000
[17] 1800194d0 = 0xffffffffffffffff
[18] 1800194d8 = 0xffff01ff00010000
[19] 1800194e0 = 0xffffffffffffffff
[20] 1800194e8 = 0xffffffff00010000
[21] 1800194f0 = 0xffffffffffffffff
[22] 1800194f8 = 0xffff000300010000
[23] 180019500 = 0xffffffffffffffff
[24] 180019508 = 0x0100000300010000
[25] 180019510 = 0xffffffffffffffff
```

Strings read at those addresses (`PrintStrings.java`):

```
0x180019458 = "golang:detect_and_parse"
0x180019470 = "detect and parse golang metadata"
0x180019498 = "Edit/Other/Toggle border"
```

Exactly two code slots, then strings and a small dword descriptor array - this independently confirms
F326's reading of `UNK_180019448`.

### Slot [0] `FUN_180013ac0` @ `0x180013ac0` - action entry

```c
undefined1 FUN_180013ac0(undefined8 param_1,ulonglong param_2)
{
  FUN_180013b60();
  if (param_2 != 0) {
    FUN_180013c10(param_1,param_2 & 0xffffffff);
  }
  return 1;
}
```

Takes the plugin object and an integer argument, always runs the setup helper, applies the argument when
non-zero, returns 1. The two helpers give it meaning:

- `FUN_180013b60` @ `0x180013b60` builds a 0x10-byte IDA `inf` block on the stack via an imported API
  (`0x62`, 16 bytes), patches it from `getinf_flag(3,4)` and `FUN_180007c80()`, and writes it back with a
  second imported API (`func_0x1800142f1(&buf,1,0)`).
- `FUN_180013c10` @ `0x180013c10` opens the netnode named `"$ golang"` (`UNK_180018400`, string read from
  the DLL), stores the 8-byte argument and the dword at object `+0x1f0` into it (tag `0x41`), sets the
  once-only global `DAT_180022254` when the argument is 0, sets object byte `+0x204 = 1`, and calls an IDA
  API with `(99, FUN_180007c80())` - field 99 being the register-width property that eh34's init also
  inspects (F318).

The imported IDA functions are unresolved externals in this import (IDA.DLL is not in the project), so the
`inf`/netnode reading is inferred from call shape and the `"$ golang"` name; the netnode name and field
numbers are factual.

### Slot [1] `FUN_180002f70` @ `0x180002f70` - deleting destructor of the 0x220-byte plugin object

```c
undefined8 * FUN_180002f70(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_180019448;
  func_0x0001800142c1(_DAT_180022250);
  if (*(int *)(param_1 + 0x3d) != -1) {
    func_0x000180014189();
  }
  if (*(int *)((longlong)param_1 + 0x1ec) != -1) {
    func_0x000180014189();
  }
  FUN_180001680(param_1 + 0x26,param_1 + 0x26,*(undefined8 *)(param_1[0x26] + 8));
  func_0x000180014408(param_1[0x26],0x30);
  FUN_180002530(param_1 + 0x22);
  param_1[0x15] = &UNK_1800183c8;
  param_1[0x13] = &UNK_1800183b0;
  param_1[0x10] = &UNK_1800183e0;
  func_0x0001800142a3();
  param_1[0xd] = &UNK_1800183e0;
  func_0x0001800142a3();
  *param_1 = &UNK_1800183f0;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180014129(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0x220);
  }
  return param_1;
}
```

Destructor: reinstalls the main table, releases resources (two `-1`-guarded handles at `+0x1e8`/`+0x1ec`,
the list at `+0x130`, `+0x110`), resets the sub-interface pointers (`+0x68`, `+0x98`, `+0x80`, `+0xa8`),
switches the vptr to a base table `UNK_1800183f0`, and frees with size `0x220` (matches F312's 0x220-byte
allocation) under the same flag/CFG-guard convention.

---

## 3. objc.dll - main vtable `UNK_1800249d8` @ `0x1800249d8`

This is the pointer stored at object `+0x00` by the constructor `FUN_180001310` (F317).

Raw qword dump (16 qwords):

```
[ 0] 1800249d8 = 0x0000000180004760
[ 1] 1800249e0 = 0x00000001800022a0
[ 2] 1800249e8 = 0x00000001800021b0
[ 3] 1800249f0 = 0x0000000180003a30
[ 4] 1800249f8 = 0x000000018001fc90
[ 5] 180024a00 = 0x0000000180003a30
[ 6] 180024a08 = 0x0000000180003a30
[ 7] 180024a10 = 0x0000000180002300
[ 8] 180024a18 = 0x000000018001fe80
[ 9] 180024a20 = 0x696669746e656449     "Identifi"
[10] 180024a28 = 0x63656a624f206465     "ed Objec"
[11] 180024a30 = 0x7220432d65766974     "tive-C r"
[12] 180024a38 = 0x7620656d69746e75     "untime v"
[13] 180024a40 = 0x3e206e6f69737265     "ersion >"
[14] 180024a48 = 0x00000a302e32203d     "= 2.0\n\0"
```

Nine code slots `[0]..[8]` followed by inline strings starting `"Identified Objective-C runtime version >= 2.0\n"`.
Slots `[3]`, `[5]`, `[6]` share `FUN_180003a30`; `[4]` = `FUN_18001fc90`; `[7]` = `FUN_180002300`;
`[8]` = `FUN_18001fe80` (not decompiled here - beyond the required first three).

### Slot [0] `FUN_180004760` @ `0x180004760` - run-code dispatcher

The first slot is the plugin's command entry: a large function `(longlong obj, ulonglong code)` with a
`switch ((int)code)` on 0..8. Abridged:

```c
void FUN_180004760(longlong param_1,ulonglong param_2)
{
  ...
  switch((int)param_2) {
  case 0:   // "Objective-C Options" dialog: reads flags at +0x720 and the 10000 limit at +0x724,
            // runs FUN_180002de0(&UNK_180024c00,...), writes the edited flags back and mirrors
            // them into *(*(obj+0x718)+0x8a8) / +0x8a0.
  case 1:   // takes a string (FUN_180004070), loads/resolves it, updates +0x710, writes a
            // 0x52-tagged item to the stream at +0x68.
  case 2:   // calls the vtable at obj+0x848, slot 0.
  case 3:   // reads a module path from the stream and calls (*(obj+0x818)+0x50)(obj+0x818, path);
            // on a short read: FUN_1800051d0(&UNK_180025540,...) =
            //   "Error: run code %zu requires argument 'const char *module_path' ... netnode(%s).supset(1, module_path, '%c')"
  case 4:   // FUN_18001d430(obj+0x728, kernel handle at +8)
  case 5:   // FUN_18001d990(obj+0x7a0, stream item)
  case 6:   // drains FUN_18001e570 on both +0x728 and +0x7a0
  case 7:   // FUN_180011940(obj)
  case 8:   // FUN_180003780(obj)
  default:  // FUN_1800051d0(&UNK_1800255e8, code) = "unknown run code: %d"
  }
  ...
  func_0x000180020b8e(*(undefined8 *)(param_1 + 0x68),0x52);   // stream/tag cleanup
}
```

Strings read: `0x180024c00 = "Objective-C Options"`, `0x18002549c = "$ objc"`,
`0x180025540 = "Error: run code %zu requires argument 'const char *module_path' ..."`,
`0x1800255e8 = "unknown run code: %d"`. This is the `run()`-style interface behind the Objective-C
plugin actions, and the 10000 limit at `+0x724` recorded in F317 is the options-dialog bound used by
case 0.

### Slot [1] `FUN_1800022a0` @ `0x1800022a0` - deleting destructor of the 0xB58-byte plugin object

```c
undefined8 FUN_1800022a0(undefined8 param_1,ulonglong param_2)
{
  FUN_180001b40();
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180020b22(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0xb58);
  }
  return param_1;
}
```

Runs the teardown `FUN_180001b40`, then frees the object with size `0xb58` (matches F317's 0xB58-byte
allocation) under the same flag/CFG-guard convention as the other plugins.

### Slot [2] `FUN_1800021b0` @ `0x1800021b0` - deleting destructor of a 0x50-byte sub-object

```c
undefined8 * FUN_1800021b0(undefined8 *param_1,ulonglong param_2)
{
  code *pcVar1;
  *param_1 = &UNK_180024880;
  if (param_1[5] != 0) {
    param_1[6] = 0;
    func_0x000180020b22();
    param_1[5] = 0;
    param_1[7] = 0;
  }
  if (param_1[2] != 0) {
    param_1[3] = 0;
    func_0x000180020b22();
    param_1[2] = 0;
    param_1[4] = 0;
  }
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      pcVar1 = (code *)func_0x180020bf4();
      (*pcVar1)(0x82,param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0x50);
  }
  return param_1;
}
```

Destructor for an embedded 0x50-byte sub-object with its own table `UNK_180024880`: frees two
length/data pairs (at `+0x10/+0x18` and `+0x28/+0x30`), then, if requested, releases the object through
the allocator's free callback with size 0x50.

---

## Relation to the report and limits

- Independent confirmation of F326: the golang main table really is 2 code slots + strings
  (`golang:detect_and_parse`, `detect and parse golang metadata`, `Edit/Other/Toggle border`).
- Independent confirmation of F318's eh34 table contents (predicate, destructor, inline string), and the
  F325 interior-pointer idiom is visible again at eh34 `[8]` (`0x18005fa50 = 0x18005fa10 + 0x40`).
- Independent confirmation of F317's objc main table at `+0x00`; its slot 0 is the run-code dispatcher
  and its slots 1/2 are deleting destructors.
- Limits: static analysis only. Imported IDA API functions are unresolved externals in these imports, so
  names such as `getinf`/`setinf`/netnode operations are inferred from call shape, not proven. Tables are
  mixed vtable/data regions, and the code slots beyond the first three per plugin were not decompiled.
