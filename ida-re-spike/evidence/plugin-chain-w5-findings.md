# Plugin chain level 2: main vtables of the four debugger plugins win32_user, windbg_user, gdb_user and xnu_user (swarm `plugin-chain-w5`)

Follows the interface tables of the four debugger plugin objects one level deeper than the
constructor-level entries F319 (xnu_user), F320 (win32_user), F321 (windbg_user) and F322
(gdb_user): locate the main vtable pointer written at object `+0x00` by each init, dump the table
with `DumpQwords.java`, decompile the first code slots and document what they do. Same method and
output format as `plugin-chain-w2-findings.md` (F418), `plugin-chain-w3-findings.md` (F420) and
`plugin-chain-w4-findings.md` (F426).
Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `win32_user.dll` | 191,488 | `024147C5583B09CF2A38A12AA2E116F51EDB4A8E152B62B3CFB76A25F8F60C51` | `zerg-work\plugin-chain-w5\dlls\win32_user.dll` |
| `windbg_user.dll` | 207,360 | `DB34FC01834528C95B26AA1B448A3153C25CC2C0775C47D5A215BE7AAC947147` | `zerg-work\plugin-chain-w5\dlls\windbg_user.dll` |
| `gdb_user.dll` | 318,464 | `819E152ACB88FC21B2C26B9FF48CB7E30868D96CF4532D185446137B8B366A94` | `zerg-work\plugin-chain-w5\dlls\gdb_user.dll` |
| `xnu_user.dll` | 440,320 | `7F94937D54794C6ECCBDB7690CD34E233D837A15E38A682C4C99B329BF4D8C5A` | `zerg-work\plugin-chain-w5\dlls\xnu_user.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all four.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w5\project` (project `pcw5`), 8 GB heap
  (`MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and `ida-re\ghidra-project`
  were not opened or modified.
- Imports are `-noanalysis` PE imports. `.pdata` functions therefore exist only as one-instruction
  placeholders; `ProbeVtable.java` / `DecompileAt.java` remove the placeholder, disassemble the real
  flow, recreate the function and decompile it.
- Scripts in `zerg-work\plugin-chain-w5\scripts`: `DumpQwords.java` (from `ida-re\tools\ghidra-scripts`),
  `ProbeVtable.java`, `DecompileAt.java`, `PrintStrings.java`, `DebugFn.java` (from `plugin-chain-w4`).
  Logs in `zerg-work\plugin-chain-w5\logs`; decompiled C in `zerg-work\plugin-chain-w5\decomp\<dll>`.
- Representative commands:
  `analyzeHeadless <project> pcw5 -process <dll> -noanalysis -scriptPath <scripts> -postScript DecompileAt.java <init> <outDir>`
  and `-postScript ProbeVtable.java <table> <count> <maxCodeSlots> <outDir>`.

The table addresses are static data addresses, so no runtime was needed.

---

## 1. win32_user.dll - main table `UNK_180023ee8` @ `0x180023ee8`

Init `FUN_180001310` @ `0x180001310` (F320) allocates the 0x630-byte object
(`func_0x000180020550(0x630)`), installs the three API handles at `+8`/`+0x10`/`+0x18`, fills the
embedded config record, and writes the interface tables:

```
*puVar7      = &UNK_180023ee8;      // +0x00 main table
puVar7[0xd]  = &UNK_180023f20;      // +0x68 auxiliary view
...
plVar9 = (longlong *)func_0x0001800205d4(&DAT_18002dca0,puVar7);   // register with debugger core
...
func_0x0001800205b6(8,plVar9 + 0xd,plVar9,0);   // event 8 -> listener at +0x68, user data = object
*(longlong **)dbg_exref = plVar9 + 0xf;         // debugger core slot points at object +0x78
```

Raw qword dump (`DumpQwords.java 0x180023ee8 16`):

```
[ 0] 180023ee8 = 0x0000000180004d80  -> FUN_180004d80      <- main [0]
[ 1] 180023ef0 = 0x0000000180003160  -> FUN_180003160      <- main [1]
[ 2] 180023ef8 = 0x0000000180003660  -> FUN_180003660      <- main [2]
[ 3] 180023f00 = 0x0000000180003480  -> _guard_check_icall  <- main [3]
[ 4] 180023f08 = 0x0000000180003480  -> _guard_check_icall  <- main [4]
[ 5] 180023f10 = 0x0000000180003610  -> FUN_180003610      <- main [5]
[ 6] 180023f18 = 0x0000000180003560  -> FUN_180003560      <- main [6]
[ 7] 180023f20 = 0x0000000180003ac0  -> FUN_180003ac0      <- aux [0] (+0x68 view)
[ 8] 180023f28 = 0x00000001800030d0  -> FUN_1800030d0      <- aux [1]
[ 9] 180023f30 = 0x0000000180023f80  -> (data)
[10] 180023f38 = 0x0000000180003770  -> FUN_180003770
[11] 180023f40 = 0x00000001800236c8  -> (data)
[12] 180023f48 = 0x0000000000000000
[13] 180023f50 = 0x0000000000000000
[14] 180023f58 = 0x0000000180023f90  -> (data)
[15] 180023f60 = 0x0000000180003810  -> FUN_180003810
```

The main view is 7 slots (`0x180023ee8..0x180023f18`); the `+0x68` view starts at `0x180023f20`.
`_guard_check_icall` (`0x180003480`) is a one-instruction `RET` stub in this build (checked with
`DebugFn.java`), so main [3]/[4] are inert entries. After the aux view's first records the region
continues with mixed data/code pointer groups (the packed-interface-records pattern of eh34, F418);
`0x180023f30` is the 5-qword record array iterated (at most two entries) by the detach path
(case 1) below.

### Slot [0] `FUN_180004d80` @ `0x180004d80` - run trampoline

```c
undefined8 FUN_180004d80(longlong *param_1)
{
  (**(code **)(*param_1 + 0x20))();   // CALL qword ptr [RAX + 0x20], RAX = *param_1
  return 1;
}
```

Real instructions: `SUB RSP,0x28; MOV RAX,[RCX]; CALL [RAX+0x20]; MOV AL,1; ADD RSP,0x28; RET`.
The plugin run entry is a thin trampoline into the object's vtable entry at byte offset `+0x20`
(qword [4], the `RET` guard stub in the static table), then reports success. Effective behaviour in
the shipped build: a no-op call returning 1.

### Slot [1] `FUN_180003160` @ `0x180003160` - deleting destructor of the 0x630-byte object

```c
undefined8 * FUN_180003160(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_180023ee8;
  param_1[0xd] = &UNK_180023f20;
  if ((*(uint *)debug_exref & 0x10000) != 0) {          // debug diagnostics enabled
    /* format "<prefix>: %s\n" via FUN_180004e70(&...,&UNK_180023710,<version>,
       <name at 0x1800236a7 or 0x180023708>, ...) and emit with FUN_180003730(&UNK_180024008,...) */
  }
  FUN_180017770();
  if (*(undefined8 **)dbg_exref == param_1 + 0xf)      // core slot still points at +0x78
    *(undefined8 *)dbg_exref = 0;
  func_0x0001800205da(_DAT_18002dca0);
  FUN_180002cd0(param_1 + 0x1c);                        // destroy sub-object at +0xe0
  param_1[0xd] = &UNK_1800236e8;                        // +0x68 view -> base table
  func_0x0001800205bc(param_1 + 0xd);
  *param_1 = &UNK_1800236f8;                            // main -> base table
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) func_0x000180020544(param_1);   // operator delete
    else _guard_check_icall(param_1,0x630);                 // CFG-guarded free, 0x630 bytes
  }
  return param_1;
}
```

The free size `0x630` matches F320's state size exactly. The destructor also clears the debugger
core pointer when it still references `object + 0x78` and destroys the sub-object at `+0xe0` (the
one returned by slot [2]).

### Slot [2] `FUN_180003660` @ `0x180003660` - get debugger interface

```c
longlong FUN_180003660(longlong param_1) { return param_1 + 0xe0; }
```

Returns the embedded debugger interface object at `+0xe0`. The `+0x68` event dispatcher calls this
through vtable byte offset `+0x10` (`(**(code **)(*plVar17 + 0x10))(plVar17)`) and treats the result
as the `debugger_t`-shaped interface (see aux [0] below).

### Aux slot [0] `FUN_180003ac0` @ `0x180003ac0` - event-8 debugger command dispatcher

Registered by init as the event-8 listener on the `+0x68` view. Abridged head:

```c
longlong FUN_180003ac0(longlong param_1,undefined8 param_2,longlong *param_3)  // param_1 = object + 0x68
{
  if ((*(int *)(*(longlong *)dbg_exref + 0x10) != *(int *)(param_1 + 0x20)) ||
      (*(longlong *)(*(longlong *)dbg_exref + 0x20) != *(longlong *)(param_1 + 0x30)))
    return 0;                                        // current debugger context mismatch
  plVar19 = (longlong *)(param_1 + -0x68);            // recover object base
  plVar17 = (longlong *)(**(code **)(*plVar19 + 0x10))(plVar19);   // main[2] -> debugger_t at +0xe0
  switch(param_2) {
  case 0:  /* attach/start: trap interr(0x5f2)+swi(3) when param_3[3]==0 and not under debugger;
              FUN_180003880(base,pid,arg,path,flags); fills debugger_t fields
              [0x4f]/[0x50]/[0x51]/[0x53]/[0x54]/[0x56]; on success sets attached byte +0xd0=1
              and calls base vtable +0x18 */
  case 1:  /* detach/exit: if attached byte +0xd0 set, clear it, iterate at most two 5-qword
              records at 0x180023f30, call debugger_t +0x68 then +0x50 */
  case 2:  debugger_t +0x40   case 3:  +0x78    case 4:  +0x88    case 5:  +0x70
  case 6:  +0x220            case 8:  +0x90    case 9:  +0x98    case 10: +0x80
  case 0xb:+0xa0   case 0xc: +0xa8   case 0xd: +0xb0   case 0xe: +0xb8   case 0xf: +0xc0
  case 0x10:+0xc8  case 0x11:+0xd0  case 0x12:+0xd8  case 0x13:+0xe0  case 0x14:+0xe8
  case 0x15:+0xf8  case 0x16:+0x118 case 0x17:+0x120 case 0x18:+0x128 case 0x1a:+0x158
  case 0x1b:+0x168 case 0x1c:+0x170 case 0x1d:+0x178 case 0x1e:+0x180 case 0x1f:+0xf0
  case 0x20: func_0x000180015880()   case 0x21:+0x198 case 0x22:+0x1a0 case 0x23:+0x1a8
  case 0x24:+0x160 case 0x25:+0x188 case 0x26:+0x200 case 0x27:+0x208 case 0x28:+0x210
  case 0x29:+0x228 case 0x2a:+0x238 case 0x2b:+0x240
  case 0x19: /* module enumeration: walks 0x38-byte records, resolves each through the
                debugger core, second trap interr(0xd0d)+swi(3) on failed lookup, falls back
                to base vtable +0x28 */
  case 0x2c: /* base vtable +0x30 */
  }
  return ...;
}
```

This is the plugin's debugger event loop: the debugger core delivers command codes `0..0x2c`
through event 8, and the handler forwards them to the embedded `debugger_t` interface at `+0xe0`
(plus two base-object slots for cases 0x19/0x2c). Case 0 is the attach/start path (sets the
attached byte at object `+0xd0`), case 1 the detach path. Invalid state traps with
`interr(0x5f2)` + `swi(3)`.

---

## 2. windbg_user.dll - main table `UNK_180025cf8` @ `0x180025cf8`

Init `FUN_180001330` @ `0x180001330` (F321) allocates the 0x1078-byte object
(`func_0x000180020c60(0x1078)`) and writes:

```
*puVar5      = &UNK_180025cf8;      // +0x00 main table
puVar5[0xd]  = &UNK_180025d30;      // +0x68 auxiliary view
puVar5[0x1e7]= &UNK_1800257b0;      // +0xf38
puVar5[0x1ea]= &UNK_180025ce8;      // +0xf50
...
plVar7 = (longlong *)func_0x000180020d20(&DAT_180030f70,puVar5);   // register with debugger core
plVar8 = plVar7 + 0xd;
func_0x000180020d02(8,plVar8,plVar7,0);   // event 8 -> listener at +0x68
*(longlong **)dbg_exref = plVar7 + 0xf;   // core slot -> object +0x78
return plVar7;
```

Raw qword dump (`DumpQwords.java 0x180025cf8 16`):

```
[ 0] 180025cf8 = 0x0000000180004c60  -> FUN_180004c60      <- main [0]
[ 1] 180025d00 = 0x0000000180002140  -> FUN_180002140      <- main [1]
[ 2] 180025d08 = 0x00000001800027e0  -> FUN_1800027e0      <- main [2]
[ 3] 180025d10 = 0x0000000180002da0  -> FUN_180002da0      <- main [3]
[ 4] 180025d18 = 0x0000000180004810  -> FUN_180004810      <- main [4]
[ 5] 180025d20 = 0x00000001800026b0  -> FUN_1800026b0      <- main [5]
[ 6] 180025d28 = 0x0000000180004e20  -> FUN_180004e20      <- main [6]
[ 7] 180025d30 = 0x00000001800036f0  -> FUN_1800036f0      <- aux [0] (+0x68 view)
[ 8] 180025d38 = 0x0000000180002130  -> FUN_180002130      <- aux [1]
[ 9] 180025d40 = 0x6762646e69772024     "$ windbg"
[10] 180025d48 = 0x00736d617261705f     "_params\0"
[11] 180025d50 = 0x72756769666e6f43     "Configur"
[12] 180025d58 = 0x250a0a6e6f697461     "ation\n\n%"
[13] 180025d60 = 0x696767756265442f     "/Debuggi"
[14] 180025d68 = 0x3a65646f6d20676e     "ng mode:"
[15] 180025d70 = 0x6c62616e45233c0a     "\n<#Enabl"
```

Main view 7 slots; aux view at `0x180025d30` (dispatcher + destructor) immediately followed by
inline strings, starting with the netnode name `"$ windbg_params"`. Unlike win32_user there is no
guard stub in the main table - [3] and [4] are real functions.

### Slot [0] `FUN_180004c60` @ `0x180004c60` - run trampoline

```c
undefined8 FUN_180004c60(longlong *param_1)
{
  (**(code **)(*param_1 + 0x20))();
  return 1;
}
```

Identical to win32_user slot [0] (same trampoline shape into vtable `+0x20`, returns 1).

### Slot [1] `FUN_180002140` @ `0x180002140` - deleting destructor of the 0x1078-byte object

Same template as win32_user slot [1]: reinstalls `UNK_180025cf8` / `UNK_180025d30`, emits the
debug diagnostic when `debug_exref & 0x10000`, calls `FUN_180004c80(param_1)`, clears
`dbg_exref` if it equals `param_1 + 0xf`, releases `_DAT_180030f70`, then resets the two extra
views `[0x1ea]` and `[0x1e7]` to `UNK_180025790`, destroys the sub-object at `+0xe0`
(`FUN_180009940(param_1 + 0x1c)`), resets `+0x68` to `UNK_180025790` and main to
`UNK_1800257a0`, and frees with `_guard_check_icall(param_1,0x1078)` when bit 0 is set.

The free size `0x1078` matches F321's state size exactly.

### Slot [2] `FUN_1800027e0` @ `0x1800027e0` - get debugger interface

```c
longlong FUN_1800027e0(longlong param_1) { return param_1 + 0xe0; }
```

Same accessor as win32_user: the debugger interface sits at `+0xe0`.

### Aux slot [0] `FUN_1800036f0` @ `0x1800036f0` - event-8 debugger command dispatcher

The same dispatcher template as win32_user's: context guard on `dbg_exref` (`+0x10` pid,
`+0x20` flag word) against `param_1+0x20` / `param_1+0x30`, `param_1 + -0x68` to recover the object,
`main[2]` to get the `debugger_t` at `+0xe0`, then the same `switch(param_2)` over cases `0..0x2c`
(attach path with `interr(0x5f2)` trap and attached byte at `+0xd0`; detach path; forwarding to
`debugger_t` offsets `0x40..0x240`; case 0x19 module enumeration with the `interr(0xd0d)` trap;
case 0x2c to base `+0x30`). No case `0x20` here (win32_user is the only one of the four with it).

---

## 3. gdb_user.dll - main table `UNK_18003d398` @ `0x18003d398`

Init `FUN_1800011e0` @ `0x1800011e0` (F322) allocates the 0x898-byte object
(`func_0x000180038a95(0x898)`) and writes:

```
*puVar5       = &UNK_18003d398;     // +0x00 main table
puVar5[0xd]   = &UNK_18003d3d0;     // +0x68 auxiliary view (event 8)
puVar5[0x1c]  = &UNK_18003ccb8;     // +0xe0
puVar5[0xe9]  = &UNK_18003ccf0;     // +0x748
puVar5[0x110] = &UNK_18003cc88;     // +0x880 (event 1 view)
...
plVar8 = (longlong *)func_0x000180038b85(&DAT_18004c1f0,puVar5);   // register with debugger core
func_0x000180038b67(1,plVar8 + 0x110,plVar8,0);   // event 1 -> listener at +0x880
func_0x000180038b67(8,plVar8 + 0xd,plVar8,0);     // event 8 -> listener at +0x68
```

Raw qword dump (`DumpQwords.java 0x18003d398 16`):

```
[ 0] 18003d398 = 0x0000000180004980  -> FUN_180004980      <- main [0]
[ 1] 18003d3a0 = 0x00000001800024f0  -> FUN_1800024f0      <- main [1]
[ 2] 18003d3a8 = 0x0000000180002ea0  -> FUN_180002ea0      <- main [2]
[ 3] 18003d3b0 = 0x00000001800028c0  -> _guard_check_icall  <- main [3] (RET stub)
[ 4] 18003d3b8 = 0x00000001800028c0  -> _guard_check_icall  <- main [4] (RET stub)
[ 5] 18003d3c0 = 0x0000000180002de0  -> FUN_180002de0      <- main [5]
[ 6] 18003d3c8 = 0x0000000180004a30  -> FUN_180004a30      <- main [6]
[ 7] 18003d3d0 = 0x0000000180002fd0  -> FUN_180002fd0      <- aux [0] (+0x68 view)
[ 8] 18003d3d8 = 0x0000000180002418  -> FUN_180002418      <- aux [1]
[ 9] 18003d3e0 = 0x0000000180002dc0  -> FUN_180002dc0
[10] 18003d3e8 = 0x00000001800026b0  -> FUN_1800026b0
[11] 18003d3f0 = 0x5f676264203a7325     "%s: dbg_"
[12] 18003d3f8 = 0x5f646f6d67756c70     "plugmod_"
[13] 18003d400 = 0x6574616572632074     "t create"
[14] 18003d408 = 0x0000000000000a64     "d\n\0"
[15] 18003d410 = 0x74696e69203a7325     "%s: init"
```

Main view 7 slots; aux view at `0x18003d3d0`, followed by `"%s: dbg_plugmod_t created\n"` and
`"%s: init..."` format strings. This is the `0x18003d398` table named in F116.

### Slot [0] `FUN_180004980` @ `0x180004980` - run trampoline (F116's "trampoline")

```c
undefined8 FUN_180004980(longlong *param_1)
{
  (**(code **)(*param_1 + 0x20))();
  return 1;
}
```

Confirms F116's "trampoline 0x180004980 -> vtable+0x20" and extends it: the trampoline returns 1
and the `+0x20` target is the `RET` guard stub in the static table (same as win32_user).

### Slot [1] `FUN_1800024f0` @ `0x1800024f0` - deleting destructor of the 0x898-byte object

Same template: reinstalls main/aux tables, optional debug diagnostic (`"%s: dbg_plugmod_t
created\n"` family), `FUN_1800091b0()`, clears `dbg_exref` if it equals `param_1 + 0xf`,
`func_0x000180038b8b(_DAT_18004c1f0)`, resets `[0x110]` to `UNK_18003cc60`, destroys `[0xe9]`
(`FUN_180002230`), `[0x3d]` (`FUN_1800113a0` = the `+0x1e8` sub-object), `[0x1c]`
(`FUN_180029060`/`FUN_180023e80` on the `+0xe0` sub-object), then resets `+0x68` to
`UNK_18003cc60` and main to `UNK_18003cc70`, and frees `_guard_check_icall(param_1,0x898)`.

The free size `0x898` matches F322's state size exactly.

### Slot [2] `FUN_180002ea0` @ `0x180002ea0` - get debugger interface

```c
longlong FUN_180002ea0(longlong param_1) { return param_1 + 0x1e8; }
```

Different from the two Windows debuggers: the interface returned to the dispatcher is at `+0x1e8`
(and the destructor destroys exactly that sub-object at `[0x3d]`).

### Aux slot [0] `FUN_180002fd0` @ `0x180002fd0` - event-8 debugger command dispatcher

Same dispatcher template, e.g.:

```c
longlong FUN_180002fd0(longlong param_1,undefined8 param_2,longlong *param_3)
{
  if ((*(int *)(*(longlong *)dbg_exref + 0x10) != *(int *)(param_1 + 0x20)) ||
      (*(longlong *)(*(longlong *)dbg_exref + 0x20) != *(longlong *)(param_1 + 0x30)))
    return 0;
  plVar17 = (longlong *)(param_1 + -0x68);
  plVar14 = (longlong *)(**(code **)(*plVar17 + 0x10))(plVar17);   // main[2] -> debugger_t at +0x1e8
  switch(param_2) {
  case 0: /* attach: interr(0x5f2)+swi(3) trap; debugger_t +0x58/+0x48/+0x60; sets +0xd0 = 1 */
  case 1: /* detach: clears +0xd0; debugger_t +0x68 then +0x50 */
  case 2: +0x40  ... case 0x2b: +0x240   case 0x19: module walk + base +0x28
  case 0x2c: base +0x30
  }
}
```

The case-to-offset map is identical to win32_user's (0x40, 0x78, 0x88, 0x70, 0x220, 0x90, 0x98,
0x80, 0xa0, 0xa8, 0xb0, 0xb8, 0xc0, 0xc8, 0xd0, 0xd8, 0xe0, 0xe8, 0xf8, 0x118, 0x120, 0x128,
0x158, 0x168, 0x170, 0x178, 0x180, 0xf0, 0x198, 0x1a0, 0x1a8, 0x160, 0x188, 0x200, 0x208,
0x210, 0x228, 0x238, 0x240), minus win32_user's case 0x20.

---

## 4. xnu_user.dll - main table `UNK_180055508` @ `0x180055508`

Init `FUN_1800011a0` @ `0x1800011a0` (F319) allocates the 0x9f8-byte object
(`func_0x00018004fee5(0x9f8)`) and writes:

```
*puVar5       = &UNK_180055508;     // +0x00 main table
puVar5[0xd]   = &UNK_180055540;     // +0x68 auxiliary view (event 8)
puVar5[0x1c]  = &UNK_180054dd8;     // +0xe0
puVar5[0x115] = &UNK_180054e60;     // +0x8a8
puVar5[0x13c] = &UNK_180054da8;     // +0x9e0 (event 1 view)
...
plVar8 = (longlong *)func_0x00018004ffd5(&DAT_1800691f0,puVar5);   // register with debugger core
func_0x00018004ffb7(1,plVar8 + 0x13c,plVar8,0);   // event 1 -> listener at +0x9e0
func_0x00018004ffb7(8,plVar8 + 0xd,plVar8,0);     // event 8 -> listener at +0x68
```

Raw qword dump (`DumpQwords.java 0x180055508 16`):

```
[ 0] 180055508 = 0x00000001800051c0  -> FUN_1800051c0      <- main [0]
[ 1] 180055510 = 0x0000000180002a50  -> FUN_180002a50      <- main [1]
[ 2] 180055518 = 0x00000001800034d0  -> FUN_1800034d0      <- main [2]
[ 3] 180055520 = 0x0000000180002ed0  -> _guard_check_icall  <- main [3] (RET stub)
[ 4] 180055528 = 0x0000000180002ed0  -> _guard_check_icall  <- main [4] (RET stub)
[ 5] 180055530 = 0x0000000180003410  -> FUN_180003410      <- main [5]
[ 6] 180055538 = 0x0000000180005270  -> FUN_180005270      <- main [6]
[ 7] 180055540 = 0x0000000180003600  -> FUN_180003600      <- aux [0] (+0x68 view)
[ 8] 180055548 = 0x00000001800029f4  -> FUN_1800029f4      <- aux [1]
[ 9] 180055550 = 0x00000001800033f0  -> FUN_1800033f0
[10] 180055558 = 0x0000000180002c10  -> FUN_180002c10
[11] 180055560 = 0x5f676264203a7325     "%s: dbg_"
[12] 180055568 = 0x5f646f6d67756c70     "plugmod_"
[13] 180055570 = 0x6574616572632074     "t create"
[14] 180055578 = 0x0000000000000a64     "d\n\0"
[15] 180055580 = 0x74696e69203a7325     "%s: init"
```

Main view 7 slots; aux view at `0x180055540`, followed by the same `"%s: dbg_plugmod_t
created\n"` / `"%s: init..."` strings as gdb_user.

### Slot [0] `FUN_1800051c0` @ `0x1800051c0` - run trampoline

```c
undefined8 FUN_1800051c0(longlong *param_1)
{
  (**(code **)(*param_1 + 0x20))();
  return 1;
}
```

Same trampoline as the other three.

### Slot [1] `FUN_180002a50` @ `0x180002a50` - deleting destructor of the 0x9f8-byte object

Same template: reinstalls main/aux tables, optional debug diagnostic, `FUN_1800127a0()`, clears
`dbg_exref` if it equals `param_1 + 0xf`, `func_0x00018004ffdb(_DAT_1800691f0)`, resets `[0x13c]`
to `UNK_180054d80`, destroys `[0x115]` (`FUN_180002420`), `[0x3d]` (`FUN_180002710` = the `+0x1e8`
sub-object), `[0x1c]` (`FUN_1800430c0`/`FUN_18003e570` on `+0xe0`), resets `+0x68` to
`UNK_180054d80`, main to `UNK_180054d90`, and frees `_guard_check_icall(param_1,0x9f8)`.

The free size `0x9f8` matches F319's state size exactly.

### Slot [2] `FUN_1800034d0` @ `0x1800034d0` - get debugger interface

```c
longlong FUN_1800034d0(longlong param_1) { return param_1 + 0x1e8; }
```

Same as gdb_user: the dispatcher's `debugger_t` is at `+0x1e8`.

### Aux slot [0] `FUN_180003600` @ `0x180003600` - event-8 debugger command dispatcher

The same dispatcher template as gdb_user's (context guard on `dbg_exref`, object base recovery,
`main[2]` interface at `+0x1e8`, `switch` over cases `0..0x2c` with the same `debugger_t` offset
map, attach trap `interr(0x5f2)` + `swi(3)`, attached byte at object `+0xd0`, case 0x19 module walk
with the `interr(0xd0d)` trap, case 0x2c to base `+0x30`).

---

## Cross-plugin observations

- **Main-table shape is uniform.** All four objects begin with a 7-slot main table
  (`[0]` run trampoline, `[1]` deleting destructor, `[2]` get-debugger-interface, then four more
  entries) and a `+0x68` auxiliary view whose slot `[0]` is the event-8 command dispatcher.
- **Run entry is identical everywhere**: `CALL [*this + 0x20]; return 1`. In win32_user, gdb_user
  and xnu_user the `+0x20` entry is the `RET`-only CFG guard stub, i.e. the call is a no-op in the
  shipped build; windbg_user's `+0x20` entry is a real function (`FUN_180004810`).
- **Destructor free sizes corroborate F319-F322 exactly**: win32_user 0x630, windbg_user 0x1078,
  gdb_user 0x898, xnu_user 0x9f8.
- **`dbg_exref` points at object +0x78 in all four inits**, and all four destructors clear it when
  it still equals `object + 0x78` - the debugger core's back-pointer.
- **Interface location splits by family**: win32_user and windbg_user return `object + 0xe0` from
  main[2] (and their destructors destroy `+0xe0`), while gdb_user and xnu_user return
  `object + 0x1e8` (and destroy `+0x1e8`). The Windows local debuggers keep the `debugger_t` at
  `+0xe0`; the remote (GDB / XNU) debuggers at `+0x1e8`.
- **All four event-8 dispatchers speak the same `debugger_t` ABI**: the case numbers map to the
  same vtable byte offsets (0x40..0x240) in every plugin, with a shared context guard and the
  `interr(0x5f2)` attach trap. This is the same interface shape documented for dalvik_user's
  dispatcher in F426.
- **Event registration**: win32_user and windbg_user register only event 8 on `+0x68`; gdb_user
  and xnu_user additionally register event 1 on the views at `+0x880` / `+0x9e0`.

## Relation to the report and limits

- Confirms F319-F322 state sizes at destructor level (0x9f8 / 0x630 / 0x1078 / 0x898) and resolves
  the main-table addresses that those entries left implicit: win32_user `UNK_180023ee8`,
  windbg_user `UNK_180025cf8`, gdb_user `UNK_18003d398` (already named in F116), xnu_user
  `UNK_180055508`.
- F116's "trampoline 0x180004980 -> vtable+0x20" is confirmed and generalised (the same trampoline
  exists in all four plugins).
- New: the `+0x68` view is the event-8 listener; its slot [0] is a command dispatcher (cases
  `0..0x2c`) over the embedded `debugger_t` reached through main[2]; the attached-state byte is at
  object `+0xd0`; `dbg_exref` holds `object + 0x78`.
- Limits: static analysis only. Imported IDA API functions are unresolved externals in these
  imports (`-noanalysis`), so `debugger_t` method roles at individual offsets are not named -
  the offset-to-case mapping is factual, the semantic naming of each debugger command is
  inference from shape and was not attempted. Only main slots [0]-[2] and aux slot [0] were
  decompiled per plugin; the `debugger_t` tables at `+0xe0` / `+0x1e8` were not dumped, and the
  event-1 views of gdb_user/xnu_user were not decompiled.
