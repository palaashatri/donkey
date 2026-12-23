# Plugin chain level 2: vtables of dbg, idaclang, rust and dalvik_user (swarm `plugin-chain-w4`)

Follows the interface tables of four plugin objects one level deeper than the constructor-level
entries F39/F328 (dbg), F329 (idaclang), F331 (rust) and F334 (dalvik_user): dump each table with
`DumpQwords.java`, decompile its first code slots and document what they do. Same method and output
format as `plugin-chain-w2-findings.md` (F418) and `plugin-chain-w3-findings.md` (F420).
Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `dbg.dll` | 67,584 | `631C45D4537F2E83F04CBE5CFEF77D54A4DF16A13884DF8B6B65AAACC4207A38` | `zerg-work\plugin-chain-w4\dlls\dbg.dll` |
| `idaclang.dll` | 129,536 | `4B20DA45138D4C09E0C05127207C6E792014691B451810A05D02DD54CDD97D59` | `zerg-work\plugin-chain-w4\dlls\idaclang.dll` |
| `rust.dll` | 31,232 | `54D36335D2D7674DEA86404E1EC05C4250D4EBF14EFD41DDEF912E848A8CA5D4` | `zerg-work\plugin-chain-w4\dlls\rust.dll` |
| `dalvik_user.dll` | 389,120 | `1299654D4089A8B2567A2CB2E88B0235DEBFD9079378FE5FEC355EC7E4CB115A` | `zerg-work\plugin-chain-w4\dlls\dalvik_user.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all four.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w4\project` (project `pcw4`), 8 GB heap
  (`MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and `ida-re\ghidra-project`
  were not opened or modified.
- Imports are `-noanalysis` PE imports. `.pdata` functions therefore exist only as one-instruction
  placeholders; `ProbeVtable.java` / `DecompileAt.java` remove the placeholder, disassemble the real
  flow, recreate the function and decompile it.
- Scripts in `zerg-work\plugin-chain-w4\scripts`: `DumpQwords.java` (copied from
  `ida-re\tools\ghidra-scripts`), `ProbeVtable.java` and `PrintStrings.java` (copied from
  `plugin-chain-w3`), `DecompileAt.java` (new: decompile one function address with the same
  placeholder handling). Logs in `zerg-work\plugin-chain-w4\logs`; decompiled C in
  `zerg-work\plugin-chain-w4\decomp\<dll>`.
- Representative commands:
  `analyzeHeadless <project> pcw4 -import <dll> -noanalysis -scriptPath <scripts> -postScript DumpQwords.java <table> <n> -postScript ProbeVtable.java <table> <n> <m> <outDir>`
  and, on an imported program, `analyzeHeadless <project> pcw4 -process <dll> -noanalysis -scriptPath <scripts> -postScript DecompileAt.java <fn> <outDir>`.

The table addresses are static data addresses, so no runtime was needed.

---

## 1. dbg.dll - main table `0x18000ccd8` and auxiliary table `0x18000cce8`

F39 placed the object's main table at `[0] = &PTR_FUN_18000ccd8` and the auxiliary table at
`[0xd] = &PTR_FUN_18000cce8`; F328 dumped both. This section re-dumps the region and decompiles
all four slots.

Raw qword dump (`DumpQwords.java 0x18000ccd8 8`):

```
[ 0] 18000ccd8 = 0x0000000180008c90  -> FUN_180008c90
[ 1] 18000cce0 = 0x0000000180001810  -> FUN_180001810
[ 2] 18000cce8 = 0x0000000180007380  -> FUN_180007380
[ 3] 18000ccf0 = 0x0000000180001690  -> FUN_180001690
[ 4] 18000ccf8 = 0x61656820454e2024     "$ NE header"
[ 5] 18000cd00 = 0x0000000000726564     "der\0"
[ 6] 18000cd08 = 0x6165682045502024     "$ PE header"
[ 7] 18000cd10 = 0x0000000000726564     "der\0"
```

Exactly two code slots per table, immediately followed by the two netnode names - the F328 dump is
reproduced. The base tables used by the destructors are separate:

```
0x18000c598: [0] 0x18000ba70 (data)   [1] FUN_180001730
0x18000c5a8: [2] 0x18000ba70 (data)   [3] FUN_180001910
0x18000c5b8: [4] FUN_1800016f0       [5] _guard_check_icall
```

### Slot [0] `FUN_180008c90` @ `0x180008c90` - DBG-file ingestion callback

The large callback summarised in F105 (5,911 bytes). Key flow of the decompiled body:

```c
void FUN_180008c90(longlong param_1)          // param_1 = 0x100-byte module object
{
  uStack_38 = _DAT_180011040 ^ (ulonglong)auStack_5c8;         // /GS cookie
  func_0x00018000a94c(&uStack_590,&UNK_18000dce0,0,0);         // netnode "$ dbg_params"
  uStack_5a8 = 0x53;
  lVar7 = func_0x00018000a95e(uStack_590,0,&lStack_588,0x18);  // read 0x18-byte param struct
  if (lVar7 != 0x18) { interr(0x76ff); swi(3); }               // (under_debugger fan-out)
  ...
  if (lStack_588 == 0) {                                        // no cached file handle
    lVar7 = func_0x00018000a964(uStack_590,1,auStack_438,0x400); // DBG file path (supstr idx 1)
    if (lVar7 < 1) { interr(0x7700); swi(3); }
    lVar7 = func_0x00018000aa60(auStack_438,0);                 // open_linput(path)
    ...
  }
  lVar9 = func_0x00018000aa54(lVar7);                           // file size
  iVar6 = func_0x00018000a93a(5);                               // getinf field 5 (processor id)
  if (iVar6 == 10 || iVar6 == 0xb) {
    func_0x00018000aa72(&UNK_18000dcd4,1);                      // find_plugin("dwarf",1)
    func_0x00018000aa78(uVar8,1);                               // run_plugin(..,1)
    if (iVar6 == 10) {                                         // 32-bit x86:
      /* persist linput handle into "$ dbg_params" (supset idx 0, 0x18 bytes) */
      func_0x00018000aa72(&UNK_18000d988,1);                    // find_plugin("pdb",1)
      func_0x00018000aa78(uVar8,4);                             // run_plugin(pdb,4)
    }
  }
  else if (iVar6 == 0x12 || iVar6 == 0x19) { ... find/run "dwarf" ... }
  /* signature walk: seek 0, read 2 bytes; match "DI"(0x4944), "PE"(0x4550), "NE"(0x454e);
     otherwise, when not 64-bit x86, try FUN_180005ef0; else seek 0x3c, read e_lfanew,
     validate against file size, seek there, read the next signature. */
  ...
  /* "DI" branch: seek to signature, read 0x30-byte debug header, open netnode
     "$ PE header" (UNK_18000cd08) into param_1+0x90, read 0xf8 bytes of the PE header
     stored in the database and compare size/timestamp fields against the DBG header;
     on mismatch ask "DBG and PE header information mismatch. Are you sure that DBG
     file corresponds to PE file?" (0x18000dc50) or, when absent, "No PE header in
     the database - can't check the debug file. Continue?" (0x18000dc00);
     read image base with netnode altval(-2, 'A') and store it at param_1+0x98;
     FUN_180005630(param_1,lVar7,<debug dir offset>,uStack_548);  */
}
```

Strings read with `PrintStrings.java`: `0x18000dce0 = "$ dbg_params"`, `0x18000dcf0 = "%s: %s\n"`,
`0x18000dcf8 = "Cannot find debug info signature\n"`, `0x18000dcd4 = "dwarf"`,
`0x18000d988 = "pdb"`, `0x18000dc00 = "HIDECANCEL\nNo PE header in the database - can't check the
debug file.\nContinue?"`, `0x18000dc50 = "HIDECANCEL\nDBG and PE header information mismatch.\nAre
you sure that DBG file corresponds to PE file?"`, `0x18000ccf8 = "$ NE header"`,
`0x18000cd08 = "$ PE header"`.

This is exactly F105's callback, now with the string evidence attached: it reads the DBG path from
netnode `"$ dbg_params"`, hands x86 debug info to the `dwarf` plugin and (for 32-bit) to `pdb` with
argument 4, recognises DBG/PE/NE signatures, and cross-checks the DBG header against the `"$ PE
header"` netnode (image base read as `altval(-2,'A')` into `+0x98`). Traps: `interr(0x76ff)` and
`interr(0x7700)` followed by `swi(3)`.

### Slot [1] `FUN_180001810` @ `0x180001810` - deleting destructor of the 0x100-byte object

```c
undefined8 * FUN_180001810(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18000ccd8;
  param_1[0xd] = &UNK_18000cce8;                 // +0x68 auxiliary view
  func_0x00018000a90a(param_1[0x18]);            // +0xc0
  func_0x00018000a90a(param_1[0xf]);             // +0x78
  param_1[0x1e] = 0;
  func_0x00018000aa18(_DAT_180011180);           // clr_module_data
  if (param_1[0x1b] != 0) { /* free +0xd8 pair  */ }
  if (param_1[0x14] != 0) { /* free +0xa0 pair  */ }
  param_1[0xd] = &UNK_18000c598;                 // auxiliary view -> base table
  func_0x00018000a9fa(param_1 + 0xd);
  *param_1 = &UNK_18000c5a8;                     // main -> base table
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x00018000a90a(param_1);   // operator delete
    else _guard_check_icall(param_1,0x100);                 // CFG-guarded free, 0x100 bytes
  }
  return param_1;
}
```

Frees with size `0x100`, matching F39's 0x100-byte object.

### Slot [2] `FUN_180007380` @ `0x180007380` - event handler for code `0x5f`

```c
undefined8 FUN_180007380(longlong param_1,longlong param_2)
{
  undefined8 auStackX_10 [3];

  if (param_2 == 0x5f) {
    if (*(longlong *)(param_1 + 0x20) != -1)
      func_0x00018000a94c((longlong *)(param_1 + 0x20),&UNK_18000ccf8,0,1);  // "$ NE header"
    if (*(longlong *)(param_1 + 0x28) != -1) {
      func_0x00018000a94c(auStackX_10,&UNK_18000cd08,0,0);                   // "$ PE header"
      *(undefined8 *)(param_1 + 0x28) = auStackX_10[0];
    }
  }
  return 0;
}
```

An event-listener callback (it is the first entry of the `+0x68` view): on event `0x5f` it
re-opens the `"$ NE header"` and `"$ PE header"` netnodes cached at object `+0x20` / `+0x28`, but
only when the current handle is not `-1`. So the module object keeps two live netnode handles for
the NE/PE debug headers.

### Slot [3] `FUN_180001690` @ `0x180001690` - deleting destructor seen from the `+0x68` interface

```c
undefined8 * FUN_180001690(undefined8 *param_1,ulonglong param_2)
{
  puVar1 = param_1 + -0xd;                       // recover object base: param_1 = object + 0x68
  *puVar1 = &UNK_18000ccd8;
  *param_1 = &UNK_18000cce8;
  func_0x00018000a90a(param_1[0xb]);             // 0x68+0x58 = +0xc0
  func_0x00018000a90a(param_1[2]);               // 0x68+0x10 = +0x78
  param_1[0x11] = 0;                             // 0x68+0x88 = +0xf0
  func_0x00018000aa18(_DAT_180011180);
  if (param_1[0xe] != 0) { /* free 0x68+0x70 = +0xd8 pair */ }
  if (param_1[7]  != 0) { /* free 0x68+0x38 = +0xa0 pair */ }
  *param_1 = &UNK_18000c598;
  func_0x00018000a9fa(param_1);
  *puVar1 = &UNK_18000c5a8;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x00018000a90a(puVar1);
    else _guard_check_icall(puVar1,0x100);
  }
  return puVar1;
}
```

The same teardown as slot [1] reached through the `+0x68` interior view: every field offset differs
by exactly `0x68`, and `puVar1 = param_1 - 0xd` recovers the object base - the F325 idiom,
confirming at code level that `0x18000cce8` is an interface view of the same 0x100-byte object.

Summary: F39's object size, F328's table contents and F105's callback roles are all confirmed; new
facts are the event code `0x5f` handled by the auxiliary view, its netnode cache fields `+0x20` /
`+0x28`, and the `pdb(4)` invocation on the 32-bit x86 path.

---

## 2. idaclang.dll - main table `0x1800174e0`

F329 recorded the constructor `FUN_1800011e0` without resolving the vtable assignment. Decompiling
it (`DecompileAt.java 0x1800011e0`) gives:

```
*param_1            = &UNK_1800174e0;      // +0x00 main table
param_1[0xd]        = &UNK_1800174f0;      // +0x68 auxiliary table
param_1[0xf]        = &UNK_1800174d0;      // +0x78 auxiliary table
param_1[0x11] = param_1[0x12] = param_1;   // self-linked list header at +0x88
func_0x000180014880(1,param_1 + 0xd,param_1,0);   // event listener 1 -> +0x68 view
func_0x000180014880(0,param_1 + 0xf,param_1,0);   // event listener 0 -> +0x78 view
```

and then 12 embedded records registered with
`func_0x00018001487a(&UNK_180017630 /* "idaclang" */, 1, &puStack_208, 0xc)`. The records are
0x28 bytes apart on the stack; the fields actually written in each are `name` at +0, a qword at
+8, a dword at +0x10 and a dword at +0x14 (the remaining 0x10 bytes are not initialised on the
stack). They read:

| # | Name | qword @+8 | dword @+0x10 | dword @+0x14 |
|---|---|---|---|---|
| 1 | `CLANG_APPLY_TINFO` | 0x20 | 0x40003 | 1 |
| 2 | `CLANG_PARSE_STATIC_DECLS` | 0x20 | 0x40003 | 2 |
| 3 | `CLANG_LOG_WARNINGS` | 0x24 | 0x40003 | 1 |
| 4 | `CLANG_LOG_AST` | 0x24 | 0x40003 | 2 |
| 5 | `CLANG_LOG_MACROS` | 0x24 | 0x40003 | 4 |
| 6 | `CLANG_LOG_PREDEFINED` | 0x24 | 0x40003 | 8 |
| 7 | `CLANG_LOG_UDTS` | 0x24 | 0x40003 | 0x10 |
| 8 | `CLANG_LOG_FILES` | 0x24 | 0x40003 | 0x20 |
| 9 | `CLANG_LOG_ARGV` | 0x24 | 0x40003 | 0x40 |
| 10 | `CLANG_LOG_TARGET_INFO` | 0x24 | 0x40003 | 0x80 |
| 11 | `CLANG_ARGV` | 8 | 0x3040001 | 0 |
| 12 | `CLANG_SMART_POINTERS` | 0x28 | 0x3040001 | 0 |

So F329's "long series of embedded descriptor records (many repeated stack triples)" is the
idaclang configuration-option table: twelve named CLANG_* settings, each with a second qword, a
flag word and a small index (the last ten indices are powers of two 1..0x80, suggesting option
bits). The exact registration API is unresolved (inferred: a config-option registry keyed by
plugin name).

### Table bank: main and both auxiliary tables are interior views of `0x1800174b0`

`DumpQwords.java 0x1800174b0 10`:

```
[ 0] 1800174b0 = 0x0000000180015ab0  -> (data)      <- base view 0x1800174b0
[ 1] 1800174b8 = 0x0000000180001760  -> FUN_180001760
[ 2] 1800174c0 = 0x0000000180015ab0  -> (data)      <- +0x10 view 0x1800174c0
[ 3] 1800174c8 = 0x00000001800018e0  -> FUN_1800018e0
[ 4] 1800174d0 = 0x0000000180002290  -> FUN_180002290  <- +0x20 = object +0x78
[ 5] 1800174d8 = 0x00000001800018a0  -> FUN_1800018a0
[ 6] 1800174e0 = 0x0000000180002400  -> FUN_180002400  <- +0x30 = object +0x00 (main)
[ 7] 1800174e8 = 0x00000001800017a0  -> FUN_1800017a0
[ 8] 1800174f0 = 0x00000001800021a0  -> FUN_1800021a0  <- +0x40 = object +0x68
[ 9] 1800174f8 = 0x0000000180001750  -> FUN_180001750
```

A five-view interface bank, each view a `{data-or-method, method}` pair: `+0x78 = bank+0x20`,
`+0x00 = bank+0x30`, `+0x68 = bank+0x40`. The destructor switches the views back to `0x1800174b0`
(view 0) and `0x1800174c0` (view 1), which is the same F325 interior-pointer pattern.

The qwords after the bank are inline strings: `0x180017500 = "fatal: %s\n"`,
`0x180017510 = "%a: applying tinfo for %s\n"`, then the CLANG_* names from `0x180017530` on.

### Slot main[0] `FUN_180002400` @ `0x180002400` - constant-false predicate

```c
undefined1 FUN_180002400(void)
{
  return 0;
}
```

A no-argument predicate returning 0 (the counterpart of dwarf's false predicate in F420).

### Slot main[1] `FUN_1800017a0` @ `0x1800017a0` - deleting destructor of the 0xd0-byte object

```c
undefined8 * FUN_1800017a0(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_1800174e0;
  param_1[0xd] = &UNK_1800174f0;
  func_0x0001800148c8(&DAT_180020000);
  func_0x0001800148a4(_DAT_1800201e0);            // clr_module_data
  if (param_1[0x17] != 0) { /* free +0xb8 pair */ }
  if (param_1[0x13] != 0) { /* free +0x98 pair */ }
  param_1[0xf] = &UNK_1800174b0;                  // +0x78 view -> bank base
  func_0x000180014886();
  param_1[0xd] = &UNK_1800174b0;                  // +0x68 view -> bank base
  func_0x000180014886(param_1 + 0xd);
  *param_1 = &UNK_1800174c0;                      // main -> bank + 0x10
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x00018001482c(param_1);   // operator delete
    else _guard_check_icall(param_1,0xd0);                  // CFG-guarded free, 0xd0 bytes
  }
  return param_1;
}
```

Frees with size `0xd0`, matching F329's allocation. Note the base table for the main view is
`0x1800174c0 = bank + 0x10`, not the bank start.

### Slot +0x78[0] `FUN_180002290` @ `0x180002290` - event handler for `0x56` / `0x5e` / `0x60`

```c
undefined8 FUN_180002290(longlong param_1,longlong param_2,longlong *param_3)
{
  if (param_2 == 0x56) {
    FUN_180001fb0(*(longlong *)(param_1 + 0x10) + 0x90);
  }
  else if (param_2 == 0x5e) {
    FUN_1800146f0(*param_3);
    return 0;
  }
  else if (param_2 == 0x60) {
    func_0x00018001485c(alStackX_10,&UNK_180017698,0,0);       // netnode "$ idaclang"
    if (alStackX_10[0] == *param_3 && (char)param_3[1] == 'p') {
      lVar1 = param_3[2];                                     // node index
      if (lVar1 == 0 || ((lVar1 - 1U & 0xfffffffffffffffc) == 0 && lVar1 != 2))
        func_0x00018001486e(*param_3,lVar1,param_3[3],(int)param_3[4],0x70);  // store, tag 'p'
      else if (lVar1 != 2) {
        FUN_180002410(param_3[5],&UNK_180017ac0,lVar1);      // "idaclang: wrong node index %a"
        return 0;
      }
      return 1;
    }
  }
  return 0;
}
```

Event callback on the `+0x78` view: event `0x56` touches a sub-object at `+0x10+0x90`;
`0x5e` forwards the payload to `FUN_1800146f0`; `0x60` validates that the payload names netnode
`"$ idaclang"` (`0x180017698`) and, for node indices 0/1/3, persists `{value, length}` with tag
`0x70` (`'p'`); index 2 is ignored and any other index prints
`"idaclang: wrong node index %a"` (`0x180017ac0`). The netnode operations are inferred from the
call shape (`netnode_check`, `netnode_supset/supval`) because the IDA imports are unresolved
externals in this project.

### Slot +0x78[1] `FUN_1800018a0` @ `0x1800018a0` - destructor of the 0x18-byte listener

```c
undefined8 * FUN_1800018a0(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_1800174b0;
  func_0x000180014886();
  if ((param_2 & 1) != 0) func_0x0001800149b4(param_1,0x18);
  return param_1;
}
```

An 0x18-byte listener sub-object whose table is the bank base, freed with size `0x18`.

### Slot +0x68[0] `FUN_1800021a0` @ `0x1800021a0` - event handler for `0xc` / `0x4b`

```c
undefined8 FUN_1800021a0(longlong param_1,longlong param_2)
{
  if (param_2 == 0xc) {
    auStackX_10[0] = 0xffffffffffffffff;
    func_0x00018001485c(auStackX_10,&UNK_180017698,0,1);        // netnode "$ idaclang"
    puVar2 = *(longlong *)(param_1 + 0x38) != 0 ? *(undefined **)(param_1 + 0x30) : &UNK_180017ade;
    func_0x00018001486e(auStackX_10[0],0,puVar2,0,0x70);       // idx 0: string
    puVar1 = *(longlong *)(param_1 + 0x58) != 0 ? *(undefined **)(param_1 + 0x50) : &UNK_180017ade;
    func_0x00018001486e(auStackX_10[0],3,puVar1,0,0x70);       // idx 3: string
    func_0x00018001486e(auStackX_10[0],1,param_1 + 0x48,4,0x70); // idx 1: dword
    func_0x00018001486e(auStackX_10[0],4,param_1 + 0x4c,4,0x70); // idx 4: dword
  }
  else if (param_2 == 0x4b) {
    FUN_180001fb0(param_1 + 0x28);
    return 0;
  }
  return 0;
}
```

The write side of the `"$ idaclang"` netnode: on event `0xc` it serialises four fields of the
object into node indices 0 (string at `+0x30/+0x38`), 3 (string at `+0x50/+0x58`), 1 (dword
`+0x48`) and 4 (dword `+0x4c`), all with tag `0x70`; the empty-string fallback is `0x180017ade`.
Event `0x4b` refreshes the sub-object at `+0x28`.

### Slot +0x68[1] `FUN_180001750` @ `0x180001750` - deleting destructor from the `+0x68` view

```c
undefined8 * FUN_180001750(undefined8 *param_1,ulonglong param_2)
{
  puVar1 = param_1 + -0xd;                       // param_1 = object + 0x68
  *puVar1 = &UNK_1800174e0;
  *param_1 = &UNK_1800174f0;
  /* same clr_module_data + two field pairs as slot main[1], offsets shifted by 0x68 */
  *puVar1 = &UNK_1800174c0;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x00018001482c(puVar1);
    else _guard_check_icall(puVar1,0xd0);
  }
  return puVar1;
}
```

Same 0xd0-byte object destroyed through the `+0x68` interface pointer (offset shift 0x68).

Summary: idaclang's object is a five-view interface bank at `0x1800174b0`; main view = bank+0x30
(`0x1800174e0`), auxiliary views at bank+0x20 (`+0x78`) and bank+0x40 (`+0x68`). The `+0x78` view is
the first event-listener pair (its `0x60` case is the `"$ idaclang"` netnode handler), the `+0x68`
view the second event pair + destructor, and the constructor registers 12 CLANG_* configuration
records under the name `"idaclang"`.

---

## 3. rust.dll - interface bank `0x180006500`, main table `0x180006540`

F331 recorded the main table `0x180006540 = {FUN_180002c90, FUN_180001650}` and the listener
tables at object `+0x90` / `+0xa8`. Dumping the bank shows all three are interior views:

`DumpQwords.java 0x180006500 8`:

```
[ 0] 180006500 = 0x000000018000526b  -> (data)          <- base view 0x180006500
[ 1] 180006508 = 0x0000000180001590  -> FUN_180001590
[ 2] 180006510 = 0x000000018000526b  -> (data)          <- +0x10 base of the main dtor
[ 3] 180006518 = 0x0000000180001610  -> FUN_180001610
[ 4] 180006520 = 0x0000000180002660  -> FUN_180002660    <- +0x20 = object +0x90 (listener-1)
[ 5] 180006528 = 0x00000001800015d0  -> FUN_1800015d0
[ 6] 180006530 = 0x0000000180002690  -> FUN_180002690    <- +0x30 = object +0xa8 (listener-2)
[ 7] 180006538 = 0x00000001800015d0  -> FUN_1800015d0
```

and `DumpQwords.java 0x180006520 12` (the main table region):

```
[ 4] 180006540 = 0x0000000180002c90  -> FUN_180002c90    <- +0x40 = object +0x00 (main)
[ 5] 180006548 = 0x0000000180001650  -> FUN_180001650
[ 6] 180006550 = 0x0000747375722024     "$ rust\0\0"
[ 7] 180006558 = 0x647473757262696c     "librustd"
[ 8] 180006560 = 0x2e656c676e616d65     "emangle."
[ 9] 180006568 = 0x00000000006c6c64     "dll\0"
[10] 180006570 = 0x3a474e494e524157     "WARNING:"
[11] 180006578 = 0x000000000a732520     " %s\n\0"
```

So the views are `+0x90 = bank+0x20`, `+0xa8 = bank+0x30`, `+0x00 = bank+0x40` - the same
interior-interface pattern. Inline strings after the main table: `"$ rust"`,
`"librustdemangle.dll"`, `"WARNING: %s\n"`.

### Slot main[0] `FUN_180002c90` @ `0x180002c90` - plugin run entry (mode 0/1)

```c
undefined8 FUN_180002c90(longlong param_1,int param_2)
{
  if (param_2 != 0) {
    if (param_2 == 1) { FUN_180002930(); return 1; }   // strliteral work
    return 0;
  }
  auStack_158[0] = (ushort)(*(char *)(param_1 + 0xd6) != '\0');   // demangler-enabled
  /* current demangler path from +0x68/+0x70 (or empty) */
  iVar2 = FUN_1800017f0(&UNK_1800066b0,FUN_1800020e0,auStack_158,acStack_138);  // options dialog
  while (iVar2 != 0) {
    if (func_0x0001800052b3(acStack_138,path) == 0) {             // dialog returned a path
      *(byte *)(param_1 + 0xd6) = (byte)auStack_158[0] & 1;       // store enabled flag
      /* store path: FUN_180001a20(param_1+0x68,...) or clear +0x70 */
      /* g_rust_demangle path re-initialised via FUN_180003d70(param_1+0x80,...) */
      /* on load failure: "WARNING: %s\n" via FUN_180002d00(&UNK_180006570,..)  */
    }
    iVar2 = FUN_1800017f0(&UNK_1800066b0,FUN_1800020e0,auStack_158,acStack_138);
  }
  return ...;
}
```

Mode 0 is the interactive options dialog (`FUN_1800017f0` with form descriptor `0x1800066b0` and
callback `FUN_1800020e0`): it edits the demangler-enabled byte `+0xd6` and the demangler path
`+0x68/+0x70`, re-loads the demangler through `FUN_180003d70` on `+0x80`, and warns with
`"WARNING: %s\n"` on failure. Mode 1 runs the string-literal pass `FUN_180002930`. This matches
F331's "mode 0 -> options dialog FUN_180001830, mode 1 -> strlit work FUN_180002930" (the dialog
helper chain is resolved here to `FUN_1800017f0`/`FUN_1800020e0`).

### Slot main[1] `FUN_180001650` @ `0x180001650` - deleting destructor of the 0xd8-byte object

```c
undefined8 * FUN_180001650(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_180006540;
  FUN_180003ff0(param_1 + 0x10);                   // +0x80 demangler state
  func_0x0001800040dc(_DAT_1800091a0);
  plVar1 = (longlong *)param_1[0x18];              // +0xc0 address-size helper
  if (plVar1 != 0) (**(code **)(*plVar1 + 0x20))(plVar1,1);
  param_1[0x15] = &UNK_180006500;                  // +0xa8 listener-2 -> bank base
  func_0x0001800040c4();
  param_1[0x12] = &UNK_180006500;                  // +0x90 listener-1 -> bank base
  func_0x0001800040c4();
  FUN_180003ff0(param_1 + 0x10);
  if (param_1[0xd] != 0) { /* free +0x68 path pair */ }
  *param_1 = &UNK_180006510;                       // main -> bank + 0x10
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x000180004016(param_1);   // operator delete
    else _guard_check_icall(param_1,0xd8);                  // CFG-guarded free, 0xd8 bytes
  }
  return param_1;
}
```

Frees with size `0xd8` (F331's allocation), unloads the demangler, resets both listener views to
the bank base, and calls the address-size helper's vtable slot `+0x20` with `(this, 1)`.

### Slot listener-1[0] `FUN_180002660` @ `0x180002660` - event `3`

```c
undefined8 FUN_180002660(longlong param_1,longlong param_2)
{
  if (((*(char *)(*(longlong *)(param_1 + 0x10) + 0xd5) != '\0') && (param_2 == 3)) &&
     ((*(byte *)(*(longlong *)(param_1 + 0x10) + 200) & 1) == 0))
    FUN_180002930();
  return 0;
}
```

Listener-1 is registered on event 3 (F331): when the plugin is enabled (`+0xd5` non-zero), the
event is 3, and the flags byte `+0xc8` has bit 0 clear (string literals not yet done), it runs the
string-literal pass.

### Slot listener-1[1] = listener-2[1] `FUN_1800015d0` @ `0x1800015d0` - 0x18-byte listener destructor

```c
undefined8 * FUN_1800015d0(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_180006500;
  func_0x0001800040c4();
  if ((param_2 & 1) != 0) func_0x00018000412c(param_1,0x18);
  return param_1;
}
```

Both 0x18-byte listener sub-objects share this destructor with the bank base as their table.

### Slot listener-2[0] `FUN_180002690` @ `0x180002690` - multi-event handler

A long handler switched on the event code:

- `0x5e`: `FUN_180002db0(*param_3)` - netnode/modmerge payload.
- `2` / `4` / `5` (when enabled): recompute the address size via `FUN_180002170()` into object
  `+0xd0`, then `FUN_1800021b0(obj)` - matches F331's "2/4/5 recompute address-size".
- `0x3e` (when demangler enabled and loaded): takes `{int *out, string *res, char *symbol,
  ..., int mode == 2}`, strips a trailing `_<digits>` decoration and a leading `__`, demangles the
  name through the demangler state at `+0x80` (`FUN_180003e50`), stores the result in `*res`,
  writes 1 into `*out` when the demangled name differs from the string at `0x1800064f5`
  (`func_0x1800052b3` is the strcmp-like helper), and reports through
  `FUN_180002910(&UNK_180006580,pcVar11)` for a two-character `_`-prefixed name class.
- `0x56`: `FUN_180002bb0(obj)`.

This is F331's "0x3e demangle, 0x56 reload flags" at code level, with 0x5e and 2/4/5 confirmed.

Summary: F331's main table is confirmed and extended: the three tables are views of bank
`0x180006500`; main[0] is the options/strlit run entry, main[1] the 0xd8 destructor; the two
listener sub-objects share a 0x18-byte destructor and implement events 3, 2/4/5, 0x3e, 0x56, 0x5e.

---

## 4. dalvik_user.dll - debugger_t vtable `0x18004b270` and dispatcher `0x180005650`

F334 recorded the debugger object at `plugmod+0xe0` with vtable `0x18004b270` and the dispatcher
`0x180005650`. Raw qword dump (`DumpQwords.java 0x18004b270 24`):

```
[ 0] 18004b270 = 0x000000018003dfb0  -> FUN_18003dfb0
[ 1] 18004b278 = 0x00000001800046b0  -> FUN_1800046b0
[ 2] 18004b280 = 0x00000001800046b0  -> FUN_1800046b0
[ 3] 18004b288 = 0x0000000180014620  -> FUN_180014620
[ 4] 18004b290 = 0x0000000180003d00  -> FUN_180003d00
[ 5] 18004b298 = 0x000000018003c790  -> FUN_18003c790
[ 6] 18004b2a0 = 0x000000018003ef50  -> FUN_18003ef50
[ 7] 18004b2a8 = 0x000000018003ef80  -> FUN_18003ef80
[ 8] 18004b2b0 = 0x000000018003de30  -> FUN_18003de30
[ 9] 18004b2b8 = 0x00000001800180e0  -> FUN_1800180e0
[10] 18004b2c0 = 0x000000018000e150  -> FUN_18000e150
[11] 18004b2c8 = 0x0000000180010730  -> (no symbol)
[12] 18004b2d0 = 0x0000000180010210  -> (no symbol)
[13] 18004b2d8 = 0x00000001800040a0  -> _guard_check_icall
[14] 18004b2e0 = 0x000000018000fa70  -> FUN_18000fa70
[15] 18004b2e8 = 0x0000000180010be0  -> FUN_180010be0
[16] 18004b2f0 = 0x000000018000fdf0  -> FUN_18000fdf0
[17] 18004b2f8 = 0x000000018000f6a0  -> FUN_18000f6a0
[18] 18004b300 = 0x0000000180010340  -> FUN_180010340
[19] 18004b308 = 0x000000018000fc10  -> FUN_18000fc10
[20] 18004b310 = 0x000000018000f900  -> FUN_18000f900
[21] 18004b318 = 0x00000001800046b0  -> FUN_1800046b0
[22] 18004b320 = 0x0000000180010740  -> FUN_180010740
[23] 18004b328 = 0x00000001800040a0  -> _guard_check_icall
```

`(no symbol)` entries are pointers that merely lack a symbol in the `-noanalysis` import -
`DumpQwords` prints `(data)` for any target without one, which does not mean the target is data:
`ProbeVtable.java` resolved `[6]` to a real function `FUN_18003ef50` this way. `[1] == [2] == [21]`
and `[13] == [23]` are the CFG guard thunk.

### Slots [0], [1], [3], [4], [5], [6], [7] decompiled

```c
// [0] FUN_18003dfb0 - read a method record and walk its register list
ulonglong FUN_18003dfb0(longlong *param_1,longlong param_2)
{
  uVar4 = (**(code **)(*param_1 + 0xd0))(param_1,*(undefined4 *)(param_2 + 4),1);
  if (0 < (int)uVar4) {
    iVar1 = *(int *)(param_2 + 4);
    uVar2 = (**(code **)(*param_1 + 0xa0))(param_1,param_2);
    if (0 < (int)uVar2) {
      do { iVar3 = (**(code **)(*param_1 + 0x80))(param_1,param_2,0xffffffff); } while (iVar3 == 0);
      if (iVar1 != *(int *)(param_2 + 4)) {
        if ((*(uint *)(param_2 + 0x14) & 0xfffffff) != 3)
          FUN_18003eed0(param_1,&UNK_180051490,*(int *)(param_2 + 4),iVar1);  // error message
        uVar4 = 0xffffffff;
      }
    }
  }
  return uVar4;
}

// [1]/[2]/[21] FUN_1800046b0 - constant
undefined8 FUN_1800046b0(void) { return 0; }

// [3] FUN_180014620 - reset a buffer, read an item, return its second field
longlong FUN_180014620(undefined8 param_1,longlong *param_2,undefined8 param_3)
{
  if (*param_2 != 0) { FUN_1800065e0(param_2,0); func_0x000180045b83(*param_2); *param_2 = 0; param_2[2] = 0; }
  cVar1 = FUN_180013f00(param_2,param_3);
  if (cVar1 == '\0') return 0xffffffff;
  return param_2[1];
}

// [4] FUN_180003d00 - deleting destructor of a 0x548-byte object
undefined8 FUN_180003d00(undefined8 param_1,ulonglong param_2)
{
  FUN_180002910();
  if ((param_2 & 1) != 0) func_0x000180045ed8(param_1,0x548);
  return param_1;
}

// [5] FUN_18003c790 - type/id check against the current item
bool FUN_18003c790(longlong param_1,int param_2)
{
  if (param_2 == 0) return true;
  puVar3 = *(longlong *)(param_1 + 0x1c8) != 0 ? *(undefined **)(param_1 + 0x1c0) : &UNK_18004be6d;
  lVar2 = func_0x000180045e0b(puVar3,0);
  if (lVar2 == 0) return false;
  iVar1 = func_0x000180045e6b(lVar2);
  func_0x000180045e11(lVar2);
  return iVar1 == param_2;
}

// [6] FUN_18003ef50 - linear search of 0xe-dword records by leading id
int * FUN_18003ef50(longlong param_1,int param_2)
{
  piVar1 = *(int **)(param_1 + 0x30);
  piVar2 = piVar1 + *(longlong *)(param_1 + 0x38) * 0xe;
  while (piVar1 != piVar2) { if (*piVar1 == param_2) return piVar1; piVar1 += 0xe; }
  return 0;
}

// [7] FUN_18003ef80 - resolve an id to a name string
undefined8 FUN_18003ef80(longlong *param_1,undefined4 param_2,undefined8 param_3,undefined8 param_4)
{
  lVar1 = (**(code **)(*param_1 + 0x30))();
  if (lVar1 == 0) { func_0x000180045c91(param_3,param_4,&UNK_180051164,param_2); return 0; }
  puVar2 = *(longlong *)(lVar1 + 0x10) != 0 ? *(undefined **)(lVar1 + 8) : &UNK_18004be6d;
  func_0x000180045b89(param_3,puVar2,param_4);
  return 1;
}
```

`[0]` is a method/register walker that validates a record id before and after iterating with the
`+0xd0` / `+0xa0` / `+0x80` interface slots; `[1]`/`[2]`/`[21]` are constant-zero stubs; `[3]`
resets and fills a buffer then returns field 1 (or -1); `[4]` is the 0x548-byte deleting
destructor; `[5]` compares a resolved item id with an argument; `[6]` searches the `+0x30`/`+0x38`
record array (stride 0xe dwords) by id; `[7]` formats a name for an id, falling back to a default
string.

### Dispatcher `FUN_180005650` @ `0x180005650`

A 15 KB function; abridged:

```c
longlong FUN_180005650(longlong param_1,undefined8 param_2,longlong *param_3)  // param_1 = +0x68 view
{
  if (*(int *)(*(longlong *)dbg_exref + 0x10) != *(int *)(param_1 + 0x20) ||
      *(longlong *)(*(longlong *)dbg_exref + 0x20) != *(longlong *)(param_1 + 0x30))
    return 0;                                          // wrong debugger context
  plVar16 = (longlong *)(param_1 + -0x68);              // object base
  plVar14 = (longlong *)(**(code **)(*plVar16 + 0x10))(plVar16);  // debugger interface (inferred: debugger_t)
  switch (param_2) {
  case 0:  ... FUN_1800052e0(plVar16,*param_3,(int)param_3[1],param_3[2],param_3[3]); break;
  case 1:  ... if (*(char *)(param_1 + 0x68) != 0) { /* call plVar14 vtable +0x68, +0x50 */ } break;
  case 2:  (**(code **)(*plVar14 + 0x40))(plVar14,*param_3,param_3[1]); break;
  case 3:  (**(code **)(*plVar14 + 0x78))(plVar14,...8 args...); break;
  case 4:  (**(code **)(*plVar14 + 0x88))(plVar14,...); break;
  case 5:  (**(code **)(*plVar14 + 0x70))(plVar14); break;
  case 6:  (**(code **)(*plVar14 + 0x220))(plVar14,*param_3); break;
  case 8:  ... +0x90 ...   case 9:  ... +0x98 ...   case 10: ... +0x80 ...
  case 0xb: +0xa0   case 0xc: +0xa8   case 0xd: +0xb0   case 0xe: +0xb8
  case 0xf: +0xc0   case 0x10: +0xc8  case 0x11: +0xd0  case 0x12: +0xd8
  case 0x13: +0xe0  case 0x14: +0xe8  case 0x15: +0xf8  case 0x16: +0x118
  case 0x17: +0x120 case 0x18: +0x128 case 0x1a: +0x158 case 0x1b: +0x168
  case 0x1c: +0x170 case 0x1d: +0x178 case 0x1e: +0x180 case 0x1f: +0xf0
  case 0x20: func_0x18000f500();  case 0x21: +0x198  case 0x22: +0x1a0
  case 0x23: +0x1a8  case 0x24: +0x160  case 0x25: +0x188  case 0x26: +0x200
  case 0x27: +0x208  case 0x28: +0x210  case 0x29: +0x228  case 0x2a: +0x238
  case 0x2b: +0x240  case 0x2c: (**(code **)(*plVar16 + 0x30))(plVar16,...);
  }
  return result;
}
```

This is the dalvik debugger plugin's command dispatcher: it first verifies that the current
debugger context (`dbg_exref` object, fields `+0x10` process id and `+0x20` flag word) matches the
plugin object (`param_1+0x20` / `+0x30`), resolves the `debugger_t` interface by calling the main
object's vtable slot `+0x10`, then forwards command code `0..0x2c` to `debugger_t` methods at
vtable offsets `0x28..0x240` (cases 2-0x2b) or to main-object slots `+0x28` / `+0x30` (cases 0x19 /
0x2c). Case 0 attaches through `FUN_1800052e0`, case 1 handles detach/continue with the state byte
at `+0x68`. Invalid `param_3[3]` traps with `interr(0x5f2)` + `swi(3)`. The case-to-method mapping
is factual; naming the individual IDA debugger commands is inference from shape and is not
attempted here.

Summary: F334's `debugger_t` vtable at `0x18004b270` is a 20+-entry interface whose first slots are
a register walker, two constant stubs, a buffer reader, the 0x548-byte destructor, an id check, a
record lookup and a name formatter; the dispatcher `0x180005650` maps command codes 0..0x2c onto
that interface.

---

## Relation to the report and limits

- dbg: confirms F39 (0x100-byte object), F328 (both tables exactly as dumped) and F105 (slot [0]
  is the DBG ingestion callback). New: the auxiliary view's event `0x5f` handler refreshes
  `"$ NE header"` / `"$ PE header"` netnodes cached at `+0x20`/`+0x28`; the ingestion path reads
  the PE header from the `"$ PE header"` netnode at `+0x90`, compares size/timestamp fields,
  prompts on mismatch, stores image base from `altval(-2,'A')` at `+0x98`, and for 32-bit x86 also
  runs the `pdb` plugin with argument 4.
- idaclang: extends F329 by resolving the vtable assignment: main `0x1800174e0` = bank
  `0x1800174b0`+0x30, `+0x68` = +0x40, `+0x78` = +0x20. F329's "long series of embedded
  descriptor records" is resolved to 12 named CLANG_* config records registered under
  `"idaclang"`; the 0xd0 allocation is matched by the main destructor; the two event listeners
  operate on netnode `"$ idaclang"` (tag `0x70`).
- rust: extends F331 - the main and listener tables are views of bank `0x180006500`
  (`+0x00 = +0x40`, `+0x90 = +0x20`, `+0xa8 = +0x30`); main[0] is the options/strlit entry with
  dialog chain `FUN_1800017f0`/`FUN_1800020e0`; main[1] the 0xd8 destructor; the shared 0x18-byte
  listener destructor and the event semantics of listener-1 (event 3) and listener-2
  (0x5e, 2/4/5, 0x3e, 0x56) are now at code level.
- dalvik_user: extends F334 - the `debugger_t` vtable at `0x18004b270` is dumped and its first
  eight slots documented; the dispatcher `0x180005650` is a command switch (0..0x2c) over that
  interface with a debugger-context validation guard and a `0x5f2` trap.
- Limits: static analysis only. Imported IDA API functions are unresolved externals in these
  imports, so names such as `netnode_check`/`netnode_supset`, `find_plugin`/`run_plugin`,
  `open_linput` and `clr_module_data` are inferred from call shape plus the strings/literals that
  were read; addresses, sizes, qword contents, table views and control flow are factual. Only the
  slots listed above were decompiled; the dalvik `debugger_t` table was dumped for 24 qwords and
  slots beyond [7] were not decompiled.
