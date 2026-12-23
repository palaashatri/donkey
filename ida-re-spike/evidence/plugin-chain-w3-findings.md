# Plugin chain level 2: main vtables of dwarf, swift, xref_graph and idapython3 (swarm `plugin-chain-w3`)

Follows the main vtable (pointer at object `+0x00`) of four plugin state objects one level deeper than
the constructor-level entries F311 (dwarf), F314 (swift), F316 (xref_graph) and F323 (idapython3):
dump the table, then decompile its first code slots. Same method as `plugin-chain-w2` (F418).
Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `dwarf.dll` | 580,608 | `50E5512184C3F311AAB60197FA3E878B6D3E1971F72045CE953BC66B971FBF9F` | `zerg-work\plugin-chain-w3\dlls\dwarf.dll` |
| `swift.dll` | 135,680 | `97255311375335E0AF83E019F7959A2690BDE89867CC3A9CC4ECF97361435B68` | `zerg-work\plugin-chain-w3\dlls\swift.dll` |
| `xref_graph.dll` | 261,120 | `2BD3DC9D7521C4FEC20EA9565174E1FEF2800F78A2462749AFF5CBFF4440E6C0` | `zerg-work\plugin-chain-w3\dlls\xref_graph.dll` |
| `idapython3.dll` | 130,560 | `9AA0D2F2A7AF34FACEFE3C0A592113636241FEA44A5BF147B06DEE456F38A6BB` | `zerg-work\plugin-chain-w3\dlls\idapython3.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all four.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w3\project` (project `pcw3`), 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and
  `ida-re\ghidra-project` were not opened or modified.
- Imports are `-noanalysis` PE imports, so `.pdata` functions exist only as one-instruction
  placeholders. `ProbeVtable.java` removes the placeholder, disassembles the real flow, recreates the
  function and decompiles it; `PrintStrings.java` reads the inline strings.
- Scripts in `zerg-work\plugin-chain-w3\scripts` (`DumpQwords.java` copied from
  `ida-re\tools\ghidra-scripts`, plus `ProbeVtable.java` and `PrintStrings.java`); logs in
  `zerg-work\plugin-chain-w3\logs`; decompiled C in `zerg-work\plugin-chain-w3\decomp\<dll>`.
- Commands were `analyzeHeadless <project> pcw3 -import <dll> -noanalysis -overwrite -scriptPath
  <scripts> -postScript DumpQwords.java <table> <n> -postScript ProbeVtable.java <table> <n> <m>
  <outDir>`.

The vtable addresses are static data addresses, so no runtime was needed.

---

## 1. dwarf.dll - main vtable `UNK_180070138` @ `0x180070138`

This is the pointer stored at object `+0x00` by the constructor `FUN_1800028d0` (F311). F324 already
dumped it; this section extends it by decompiling slots 1-3.

Raw qword dump (16 qwords, `DumpQwords.java`) - identical to F324's dump:

```
[ 0] 180070138 = 0x00000001800105e0  -> FUN_1800105e0
[ 1] 180070140 = 0x00000001800047b0  -> FUN_1800047b0
[ 2] 180070148 = 0x000000018000a190
[ 3] 180070150 = 0x00000001800044b4
[ 4] 180070158 = 0x00000001800044f0  -> FUN_1800044f0
[ 5] 180070160 = 0x000000018000b4e0
[ 6] 180070168 = 0x000000018000b4f0  -> FUN_18000b4f0
[ 7] 180070170 = 0x206e776f6e6b6e55     "Unknown "
[ 8] 180070178 = 0x73616c6320464c45     "ELF clas"
[ 9] 180070180 = 0x6873282064252073     "s %d sh"
[10] 180070188 = 0x20656220646c756f     "ould be "
[11] 180070190 = 0x3320726f66206425     "%d for 3"
[12] 180070198 = 0x25202c7469622d32     "2-bit, %"
[13] 1800701a0 = 0x343620726f662064     "d for 64"
[14] 1800701a8 = 0x000000297469622d     "-bit)"
```

Seven code slots `[0]..[6]` followed by the ELF diagnostic string block (F324). Slot `[0]`
`FUN_1800105e0` is the main DWARF/ELF load entry documented in F324.

### Slot [1] `FUN_1800047b0` @ `0x1800047b0` - deleting destructor of the 0xad8-byte object

```c
undefined8 * FUN_1800047b0(undefined8 *param_1,uint param_2)
{
  *param_1 = &UNK_180070138;
  param_1[0xd] = &UNK_180070148;                     // +0x68 = main table + 0x10 (F325)
  (**(code **)callui_exref)(0x44a,param_1 + 0x13);   // deregister UI hook at +0x98
  if (param_1[0x154] != 0) {                         // +0xaa0 length/data pair
    param_1[0x155] = 0;
    func_0x00018006987a();
    param_1[0x154] = 0;
    param_1[0x156] = 0;
  }
  param_1[0x151] = &UNK_18006fde8;                   // +0xa88 sub-interface -> base table
  func_0x0001800699c4();
  FUN_180069e10(param_1 + 0x25,0x18,100,FUN_180003cb0);  // destroy 100-entry table at +0x128
  if (param_1[0x22] != 0) {
    param_1[0x23] = 0;
    func_0x00018006987a();
    param_1[0x22] = 0;
    param_1[0x24] = 0;
  }
  FUN_1800413f0(param_1 + 0x13);
  if (param_1[0xf] != 0) {
    param_1[0x10] = 0;
    func_0x00018006987a();
    param_1[0xf] = 0;
    param_1[0x11] = 0;
  }
  param_1[0xd] = &UNK_18006fde8;
  func_0x0001800699c4(param_1 + 0xd);
  *param_1 = &UNK_18006fdf8;                          // base-class table
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00018006987a(param_1);                   // operator delete
    }
    else {
      _guard_check_icall(param_1,0xad8);              // CFG-guarded free, size 0xad8
    }
  }
  return param_1;
}
```

This is the destructor matching F311's 0xad8-byte constructor: it reinstalls the main table, writes
the interior view `0x180070148 = main + 0x10` at `+0x68` (F325 confirmed from the destructor side),
deregisters the UI service with `callui_exref(0x44a, ...)` (the constructor registered with code
0x449 at the same `+0x98` address), resets the `+0xa88` sub-interface to base table `UNK_18006fde8`,
destroys the 100-entry, 0x18-stride table at `+0x128` built by F311's `FUN_180069da0`, releases the
list/string fields, and frees with size `0xad8`.

### Slot [2] `FUN_18000a190` @ `0x18000a190` - predicate returning 0

```c
undefined8 FUN_18000a190(void)
{
  return 0;
}
```

A constant-false predicate (the counterpart of eh34's availability predicate in F418).

### Slot [3] `FUN_1800044b4` @ `0x1800044b4` - deleting destructor seen from the +0x68 interface

```c
undefined8 * FUN_1800044b4(undefined8 *param_1,uint param_2)
{
  undefined8 *puVar1;

  puVar1 = param_1 + -0xd;                            // recover the real object (param_1 = object + 0x68)
  *puVar1 = &UNK_180070138;
  *param_1 = &UNK_180070148;
  (**(code **)callui_exref)(0x44a,param_1 + 6);
  if (param_1[0x147] != 0) {                          // 0x68 + 0xa38 = +0xaa0, same field as slot [1][0x154]
    param_1[0x148] = 0;
    func_0x00018006987a();
    param_1[0x147] = 0;
    param_1[0x149] = 0;
  }
  param_1[0x144] = &UNK_18006fde8;
  func_0x0001800699c4();
  FUN_180069e10(param_1 + 0x18,0x18,100,FUN_180003cb0);   // 0x68 + 0xc0 = +0x128
  if (param_1[0x15] != 0) {
    param_1[0x16] = 0;
    func_0x00018006987a();
    param_1[0x15] = 0;
    param_1[0x17] = 0;
  }
  FUN_1800413f0(param_1 + 6);
  if (param_1[2] != 0) {
    param_1[3] = 0;
    func_0x00018006987a();
    param_1[2] = 0;
    param_1[4] = 0;
  }
  *param_1 = &UNK_18006fde8;
  func_0x0001800699c4(param_1);
  *puVar1 = &UNK_18006fdf8;
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00018006987a(puVar1);
    }
    else {
      _guard_check_icall(puVar1,0xad8);
    }
  }
  return puVar1;
}
```

The exact same teardown as slot [1], but the `this` pointer is the sub-interface at object `+0x68`
(`puVar1 = param_1 - 0xd` recovers the object base, and every field offset differs by exactly 0x68
from slot [1]). This proves at code level that `+0x68` is a second interface view of the same
0xad8-byte object, not a separate sub-object (the F325 idiom).

---

## 2. swift.dll - main vtable `UNK_18001aa00` @ `0x18001aa00`

This is the pointer stored at object `+0x00` by the constructor `FUN_180002bd0` (F314).

Raw qword dump (24 qwords):

```
[ 0] 18001aa00 = 0x00000001800129d0  -> FUN_1800129d0
[ 1] 18001aa08 = 0x0000000180003e30  -> FUN_180003e30
[ 2] 18001aa10 = 0x0000656c75646f4d     "Module\0"
[ 3] 18001aa18 = 0x6f69736e65747845     "Extensio"
[ 4] 18001aa20 = 0x000000000000006e     "n\0"
[ 5] 18001aa28 = 0x756f6d796e6f6e41     "Anonymou"
[ 6] 18001aa30 = 0x0000000000000073     "s\0"
[ 7] 18001aa38 = 0x6c6f636f746f7250     "Protocol"
[ 8] 18001aa40 = 0x0000000000000000     "\0"
[ 9] 18001aa48 = 0x795465757161704f     "OpaqueTy"
[10] 18001aa50 = 0x73616c4300006570     "pe\0\0Clas"
[11] 18001aa58 = 0x7572745300000073     "s\0\0\0Stru"
[12] 18001aa60 = 0x6d756e4500007463     "ct\0\0Enum"
[13] 18001aa68 = 0x0000752500000000     "\0\0\0%u\0"
[14] 18001aa70 = 0x6c616e6f6974704f     "Optional"
[15] 18001aa78 = 0x0000000000000000
[16] 18001aa80 = 0x436e676965726f46     "ForeignC"
[17] 18001aa88 = 0x000000007373616c     "lass\0"
[18] 18001aa90 = 0x526e676965726f46     "ForeignR"
[19] 18001aa98 = 0x65636e6572656665     "eference"
[20] 18001aaa0 = 0x0000000065707954     "Type\0"
[21] 18001aaa8 = 0x000065757161704f     "Opaque\0"
[22] 18001aab0 = 0x000000656c707554     "Tuple\0"
[23] 18001aab8 = 0x6e6f6974636e7546     "Function"
```

Only two code slots, then a string block with the Swift demangler's type-kind names
(`Module`, `Extension`, `Anonymous`, `Protocol`, `OpaqueType`, `Classes`, `Struct`, `Enum`, `%u`,
`Optional`, `ForeignClass`, `ForeignReferenceType`, `OpaqueType`, `Tuple`, `Function`...).

### Table bank: all constructor tables are interior views of one bank at `0x18001a9b0`

F314 recorded four table pointers in the object (`+0x00`, `+0xa8`, `+0xc0`, `+0xd8`). Dumping
`0x18001a9b0` (12 qwords) shows they are views into a single bank:

```
[ 0] 18001a9b0 = 0x0000000180017040     (data)                  <- base view 0x18001a9b0
[ 1] 18001a9b8 = 0x0000000180003d70  -> FUN_180003d70
[ 2] 18001a9c0 = 0x0000000180017040     (data)                  <- +0x10
[ 3] 18001a9c8 = 0x0000000180003df0  -> FUN_180003df0
[ 4] 18001a9d0 = 0x0000000180011340  -> FUN_180011340           <- +0x20 = object +0xa8
[ 5] 18001a9d8 = 0x0000000180003db0  -> FUN_180003db0
[ 6] 18001a9e0 = 0x0000000180010f00  -> FUN_180010f00           <- +0x30 = object +0xc0
[ 7] 18001a9e8 = 0x0000000180003db0  -> FUN_180003db0
[ 8] 18001a9f0 = 0x0000000180010dd0  -> FUN_180010dd0           <- +0x40 = object +0xd8
[ 9] 18001a9f8 = 0x0000000180003db0  -> FUN_180003db0
[10] 18001aa00 = 0x00000001800129d0  -> FUN_1800129d0           <- +0x50 = object +0x00
[11] 18001aa08 = 0x0000000180003e30  -> FUN_180003e30
```

So the object's four interface pointers are `bank+0x50` (main), `bank+0x20`, `bank+0x30`,
`bank+0x40` - the interior-interface idiom of F325 again, here over a 6-view bank where each view is
a `{data-or-method, method}` pair.

### Slot [0] `FUN_1800129d0` @ `0x1800129d0` - run-code dispatcher

```c
undefined8 FUN_1800129d0(longlong param_1,longlong param_2)
{
  switch((int)param_2) {
  case 0:  return FUN_180006410(param_1);
  case 1:  // if (byte +0xf0 & 1) and +0x88 != 0:
           //   read a qstring from the stream at +0x68 (tag 0x52), resolve it,
           //   FUN_180009280(param_1,&out,str,flag), and on success write it back
           //   to the stream (tag 0x52) and free the temporaries
  case 2:  if (FUN_180010ae0()) return FUN_180006c80(param_1,0);
  case 3:
  case 4:  if (FUN_180010ae0() && FUN_180006c80(param_1,1)) {
             if (param_2 == 3) { FUN_18000dd60(); return 1; }
             FUN_18000f000(param_1); return 1; }
  case 5:  if (FUN_180010ae0()) {
             FUN_180006c80(param_1,1);
             if ((byte +0xf0 & 1) == 0 || +0x88 == 0) return 1;
             FUN_180004dd0(param_1); return 1; }
  case 6:  // if (byte +0xf0 & 1) and +0x88 != 0 and func_0x180015e41(1) != 0:
           //   iterate func_0x180015d03() entries, func_0x180015cfd(i), for each
           //   func_0x180015d63(&qstr, entry, 0, 0) and FUN_180011860(param_1, list)
  default: FUN_180012f00(&UNK_18001c528);   // "Error: unknown run code %d\n"
  }
  return 0;
}
```

This is the plugin's `run(int code)` entry: an integer switch 0..6, returning 1 when the case is
handled and 0 otherwise, with the default case printing the string at `0x18001c528`
(`"Error: unknown run code %d\n"`, read with `PrintStrings.java`). Case 1 works on the stream at
`+0x68` (the field F314 initialises with `func_0x180015c31(param_1+0x68, UNK_18001c188, 0, 1)`),
cases 2-5 gate on `FUN_180010ae0()` (an "is active" check) before driving helpers, and case 6 walks a
global list of entries and feeds them to `FUN_180011860`.

### Slot [1] `FUN_180003e30` @ `0x180003e30` - deleting destructor of the 0x1f0-byte object

```c
undefined8 * FUN_180003e30(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18001aa00;
  FUN_1800132c0(param_1 + 0x11);
  func_0x000180015d33(_DAT_180022620);
  if (param_1[0x3b] != 0) {                        // +0x1d8 handle
    FUN_180012830(param_1 + 0x3b,0);
    func_0x000180015be9(param_1[0x3b]);
    param_1[0x3b] = 0;
    param_1[0x3d] = 0;
  }
  FUN_1800023b0(param_1 + 0x39,param_1 + 0x39,*(undefined8 *)(param_1[0x39] + 8));  // list @ +0x1c8 (0x88)
  func_0x000180015f84(param_1[0x39],0x88);
  FUN_180002500(param_1 + 0x37,param_1 + 0x37,*(undefined8 *)(param_1[0x37] + 8));  // list @ +0x1b8 (0xa0)
  func_0x000180015f84(param_1[0x37],0xa0);
  param_1[0x1b] = &UNK_18001a9b0;                  // +0xd8 view -> bank base
  func_0x000180015d15();
  param_1[0x18] = &UNK_18001a9b0;                  // +0xc0 view -> bank base
  func_0x000180015d15();
  param_1[0x15] = &UNK_18001a9b0;                  // +0xa8 view -> bank base
  func_0x000180015d15();
  FUN_1800132c0(param_1 + 0x11);
  if (param_1[0xe] != 0) {                         // +0x70 string
    param_1[0xf] = 0;
    func_0x000180015be9();
    param_1[0xe] = 0;
    param_1[0x10] = 0;
  }
  *param_1 = &UNK_18001a9c0;                       // base table = bank + 0x10
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180015be9(param_1);
    }
    else {
      _guard_check_icall(param_1,0x1f0);           // size 0x1f0 matches F314
    }
  }
  return param_1;
}
```

Destructor of the 0x1f0-byte object: tears down the two list headers at `+0x1b8` (0xa0 bytes) and
`+0x1c8` (0x88 bytes) recorded in F314, resets the three sub-interface pointers `+0xd8/+0xc0/+0xa8`
to the bank base, then switches the main vptr to `UNK_18001a9c0` (bank+0x10) and frees with size
`0x1f0`.

---

## 3. xref_graph.dll - main vtable `UNK_180023470` @ `0x180023470`

This is the pointer stored at object `+0x00` by the constructor `FUN_1800016c0` (F316).

Raw qword dump (32 qwords):

```
[ 0] 180023470 = 0x0000000180005360  -> FUN_180005360
[ 1] 180023478 = 0x0000000180002fa0  -> FUN_180002fa0
[ 2] 180023480 = 0x0000000180028bf8     (data)
[ 3] 180023488 = 0x000000018001d6a2  -> ?metaObject@QObject@QT@@UEBAPEBUQMetaObject@2@XZ
[ 4] 180023490 = 0x000000018001d6a8
[ 5] 180023498 = 0x000000018001d6ae
[ 6] 1800234a0 = 0x0000000180002d78
[ 7] 1800234a8 = 0x00000001800044d0  -> FUN_1800044d0
[ 8] 1800234b0 = 0x000000018001d6b4
[ 9] 1800234b8 = 0x000000018001d6ba
[10] 1800234c0 = 0x000000018001d6c0
[11] 1800234c8 = 0x000000018001d6c6
[12] 1800234d0 = 0x000000018001d6cc
[13] 1800234d8 = 0x000000018001d6d2
[14] 1800234e0 = 0x0000005700776f4e     "No\0W"
[15] 1800234e8 = 0x2065687420746946     "Fit the "
[16] 1800234f0 = 0x64657463656c6573     "selected"
[17] 1800234f8 = 0x69207365646f6e20     " nodes i"
[18] 180023500 = 0x697620656874206e     "n the vi"
[19] 180023508 = 0x61776c4100007765     "ew\0All w"
[20] 180023510 = 0x0000000000007379     "ays\0"
[21] 180023518 = 0x00572d7466696853     "Shift-W\0"
[22] 180023520 = 0x746e6174736e6f43     "Constant"
[23] 180023528 = 0x772074696620796c     "ly fix w"
[24] 180023530 = 0x61726720656c6f68     "hole gra"
[25] 180023538 = 0x6874206e69206870     "ph in th"
[26] 180023540 = 0x0000776569762065     "e view\0"
[27] 180023548 = 0x632074756f79614c     "Layout c"
[28] 180023550 = 0x6974616c75636c61     "alculati"
[29] 180023558 = 0x6361705300006e6f     "on\0Space"
[30] 180023560 = 0x0000000000000065     "e\0"
[31] 180023568 = 0x7420656c67676f54     "Toggle t"
```

This is the **Qt vtable** of the plugin class, not a plain IDA-style interface table: slot `[3]`
resolves to the demangled Qt symbol `?metaObject@QObject@QT@@UEBAPEBUQMetaObject@2@XZ`, and the
consecutive 6-byte stubs at `0x18001d6a2, a8, ae, b4, ba, c0, c6, cc, d2` (9 stubs) are import
thunks to Qt5Core/Qt6Core virtuals (`metaObject`, `qt_metacast`, `qt_metacall`, ...). The qwords
before the table are also thunks (`0x18001d6ba..d2` at `0x180023440..0x180023468`, then data
`0x180028af0`), i.e. the table sits inside a larger Qt vtable/thunk region. Slot `[2]` is a data
pointer into a binary blob at `0x180028bf8` (dwords `1, 0x68, 0, 0x3cd18, ...` - Qt meta-object
data layout), not a code pointer. The inline string block after slot `[13]` holds the graph-view
action labels and shortcuts: `"No"`, `"W"`, `"Fit the selected nodes in the view"`, `"All ways"`,
`"Shift-W"`, `"Constantly fix the whole graph in the view"`, `"Layout calculation"`, `"Space"`,
`"Toggle t..."`.

### Slot [0] `FUN_180005360` @ `0x180005360` - UI action handler

```c
undefined1 FUN_180005360(longlong param_1)
{
  longlong lVar1;
  undefined1 auStack_48 [72];

  if (*(longlong *)(param_1 + 0x700) != 0) {
    FUN_18001a690(auStack_48,param_1);          // construct a QDialog on the stack
    _exec_QDialog_QT__UEAAHXZ(auStack_48);      // QDialog::exec()
    __1QDialog_QT__UEAA_XZ(auStack_48);         // ~QDialog()
    return 1;
  }
  lVar1 = FUN_180003a80(param_1,0x1ff,0);
  if (lVar1 != 0) {
    FUN_18000a250(lVar1);
  }
  return 1;
}
```

First virtual: if the object field at `+0x700` is set, it builds and runs a modal `QDialog` (the
graph view's options dialog, matching F316's widget/option table); otherwise it calls
`FUN_180003a80(param_1, 0x1ff, 0)` and then `FUN_18000a250` on the result.

### Slot [1] `FUN_180002fa0` @ `0x180002fa0` - deleting destructor of the 0x738-byte object

```c
undefined8 FUN_180002fa0(undefined8 param_1,ulonglong param_2)
{
  FUN_1800028e0();
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00018001e116(param_1);               // operator delete
      return param_1;
    }
    _guard_check_icall(param_1,0x738);            // size 0x738 matches F316
  }
  return param_1;
}
```

Runs the teardown `FUN_1800028e0` and frees the 0x738-byte plugin object (same size as F316's
allocation) under the flag/CFG-guard convention.

### Slot [3] `0x18001d6a2` - Qt `metaObject` thunk

```c
void _metaObject_QObject_QT__UEBAPEBUQMetaObject_2_XZ(void)
{
  /* WARNING: Could not recover jumptable ... Treating indirect jump as call */
  _metaObject_QObject_QT__UEBAPEBUQMetaObject_2_XZ();
  return;
}
```

A 6-byte import thunk (indirect jump) to the Qt `QObject::metaObject` implementation - the first
entry of the Qt meta-object plumbing in this table.

---

## 4. idapython3.dll - main vtable `PTR_FUN_180018b10` @ `0x180018b10`

This is the pointer stored at object `+0x00` by `FUN_180001c90` (F323).

Raw qword dump (24 qwords):

```
[ 0] 180018b10 = 0x000000018000d9f0  -> FUN_18000d9f0
[ 1] 180018b18 = 0x0000000180002cf0  -> FUN_180002cf0
[ 2] 180018b20 = 0x000000018000b080  -> FUN_18000b080
[ 3] 180018b28 = 0x0000000180002b34
[ 4] 180018b30 = 0x5f7373616c635f5f     "__class_"
[ 5] 180018b38 = 0x000000000000005f     "_\0"
[ 6] 180018b40 = 0x6f68747950414449     "IDAPytho"
[ 7] 180018b48 = 0x616f6c657270206e     "n preloa"
[ 8] 180018b50 = 0x6f68747970203a64     "d: pytho"
[ 9] 180018b58 = 0x206c6c642e59336e     "n3Y.dll "
[10] 180018b60 = 0x203a656c646e6168     "handle: "
[11] 180018b68 = 0x00000000000a7025     "%p\n"
[12] 180018b70 = 0x6f68747950414449     "IDAPytho"
[13] 180018b78 = 0x616f6c657270206e     "n preloa"
[14] 180018b80 = 0x656c696166203a64     "d: faile"
[15] 180018b88 = 0x616f6c206f742064     "d to loa"
[16] 180018b90 = 0x6e6f687479702064     "d python"
[17] 180018b98 = 0x68206c6c642e5933     "3Y.dll h"
[18] 180018ba0 = 0x25203a656c646e61     "andle: %"
[19] 180018ba8 = 0x0000000000000a73     "s\n"
[20] 180018bb0 = 0x6974636e75467950     "PyFuncti"
[21] 180018bb8 = 0x000077654e5f6e6f     "on_New\0\0"
[22] 180018bc0 = 0x6e776f6e6b6e753c     "<unknown"
[23] 180018bc8 = 0x000000000000003e     ">"
```

Four code slots `[0]..[3]`, then strings. Read with `PrintStrings.java`:
`0x180018b30 = "__class__"`, `0x180018b40 = "IDAPython preload: python3Y.dll handle: %p\n"`,
`0x180018b70 = "IDAPython preload: failed to load python3Y.dll handle: %s\n"`,
`0x180018bb0 = "PyFunction_New"`, then `<unknown>`.

### Table bank: base `0x180018b00`, main = base+0x10, +0x68 = base+0x20

Dump of `0x180018b00`:

```
[ 0] 180018b00 = 0x000000018000b2e0  -> FUN_18000b2e0   <- object +0x78 (F323)
[ 1] 180018b08 = 0x0000000180002d50  -> FUN_180002d50
[ 2] 180018b10 = 0x000000018000d9f0  -> FUN_18000d9f0   <- object +0x00 (main)
[ 3] 180018b18 = 0x0000000180002cf0  -> FUN_180002cf0
[ 4] 180018b20 = 0x000000018000b080  -> FUN_18000b080   <- object +0x68
```

Again one code bank with three interface views, exactly the F325 pattern (`+0x78` = bank,
`+0x00` = bank+0x10, `+0x68` = bank+0x20).

### Slot [0] `FUN_18000d9f0` @ `0x18000d9f0` - plugin run entry

```c
undefined8 FUN_18000d9f0(longlong param_1,longlong param_2)
{
  if (param_2 == 0) {
    // qstring
    func_0x00018001507a(&handle,&UNK_1800185f8,0,1);       // netnode "IDAPython_Data"
    func_0x000180015080(handle,&qstr,1,0,0x441);            // read saved string (tag 0x441)
    cVar1 = FUN_180007500(&qstr,0,str,&UNK_18001a1e0);      // prompt (hint "ACCEPT TABS\nEnter Python expressions")
    if (cVar1 != '\0') {
      uVar2 = (**(code **)(_DAT_180020328 + 0x230))();      // Python GIL acquire
      setup_new_execution(auStackX_10,1);
      (**(code **)(param_1 + 0x348))(str,0);                // run the entered Python via object callback
      if ((_DAT_1800200f0 == 0) || (_DAT_1800200f0 = _DAT_1800200f0 - 1, _DAT_1800200f0 == 0)) {
        FUN_18000dd50(&DAT_1800200e8);
      }
      (**(code **)(_DAT_180020328 + 0x240))(uVar2);         // Python GIL release
      func_0x000180015086(handle,str,len,0,0x41);           // save the string back (tag 0x41)
    }
    ...
  }
  else if (param_2 == 3) {
    func_0x00018001511c(0x180020050);
  }
  else if (param_2 == 4) {
    func_0x00018001511c(0);
  }
  else {
    FUN_18000e430(&UNK_18001a208);                          // "IDAPython: unknown plugin argument %d"
  }
  return 1;
}
```

The `PLUGIN.run(arg)` entry (the default case prints
`"IDAPython: unknown plugin argument %d"` at `0x18001a208`). Arg 0 is the interactive Python
command prompt: it opens the netnode `"IDAPython_Data"` (`0x1800185f8`), reads the previously entered
text (tag `0x441`), prompts the user (`FUN_180007500`, hint string at `0x18001a1e0` =
`"ACCEPT TABS\nEnter Python expressions"`), runs the text through the callback at object `+0x348`
under the Python GIL (`_DAT_180020328 + 0x230` / `+0x240`), and stores it back with tag `0x41`.
Args 3/4 call `func_0x18001511c` with a static object (`0x180020050`) or null.

### Slot [1] `FUN_180002cf0` @ `0x180002cf0` - deleting destructor of the 0x4a0-byte object

```c
undefined8 FUN_180002cf0(undefined8 param_1,ulonglong param_2)
{
  FUN_180002600();
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180014fd8(param_1);
      return param_1;
    }
    _guard_check_icall(param_1,0x4a0);          // size 0x4a0 matches F323
  }
  return param_1;
}
```

Teardown `FUN_180002600` plus free of the 0x4a0-byte plugin object (F323's allocation).

### Slot [2] `FUN_18000b080` @ `0x18000b080` - UI/database notification handler

```c
undefined8 FUN_18000b080(longlong param_1,longlong param_2)
{
  if (param_2 == 0x14) {
    uVar3 = (**(code **)(_DAT_180020328 + 0x230))();        // GIL acquire
    FUN_180007b80();
    while (_DAT_180020380 != 0) {                            // global vector begin/size
      puVar1 = (undefined8 *)*_DAT_180020378;
      (**(code **)callui_exref)(0x6a,*puVar1);               // UI callback code 0x6a
      // remove puVar1 from the vector (memmove + size--)
      if (puVar1 != 0) {
        if (*(longlong *)puVar1[1] < 1) {
          if (*under_debugger_exref != 0) { swi(3); }
          func_0x000180014fd2(0x7705);                       // internal error
        }
        (**(code **)(_DAT_180020328 + 0x3f0))();             // Python dealloc
        func_0x0001800151ac(puVar1,0x10);                    // free 0x10 bytes
      }
    }
    (**(code **)(_DAT_180020328 + 0x240))(uVar3);            // GIL release
  }
  else if (param_2 == 0x4b) {
    uVar3 = GIL acquire;
    FUN_180007600();
    if (*(int *)(param_1 + 0x40) == 1) FUN_180006e80();
    GIL release;
    return 0;
  }
  else if (param_2 == 0x4c) {
    uVar3 = GIL acquire;
    *(undefined1 *)(param_1 + 0x432) = 1;
    lVar4 = (**(code **)callui_exref)(7,0x1da11b00000000,0,0,0);
    if (lVar4 < 1) (**(code **)(param_1 + 0x2e0))(&UNK_18001a258,0);   // "print_banner()"
    if (*(int *)(param_1 + 0x40) == 2) FUN_180006e80(param_1 + -0x68);  // call via +0x68 view
    GIL release;
    return 0;
  }
  return 0;
}
```

A notification callback switched on an event code: `0x14` walks the global vector at
`_DAT_180020378/_DAT_180020380` of 0x10-byte objects, signals UI code `0x6a` for each, deallocates
them through the Python C-API and frees them; `0x4b` and `0x4c` acquire the GIL, touch object state
(`+0x40` mode, `+0x432` flag), call UI code 7, and `0x4c` invokes the object method at `+0x2e0` with
the string `"print_banner()"` (`0x18001a258`) on the UI failure path - and calls `FUN_180006e80`
through the `+0x68` interior view (`param_1 - 0x68`), evidence that the `+0x68` interface methods
receive the interface pointer. Slot `[3]` (`0x180002b34`) was not decompiled.

---

## Relation to the report and limits

- dwarf: extends F324 by code-level slots - `[1]` is the 0xad8-byte deleting destructor (which also
  re-confirms F325's `+0x68 = main + 0x10` from the destructor side), `[2]` a false predicate, `[3]`
  the same destructor logic reached through the `+0x68` interface pointer.
- swift: the four tables recorded in F314 (`+0x00`, `+0xa8`, `+0xc0`, `+0xd8`) are interior views of
  one code bank at `0x18001a9b0` (F325 idiom applied to swift); main slot `[0]` is the `run(code)`
  dispatcher whose default prints `"Error: unknown run code %d\n"`, slot `[1]` the 0x1f0-byte
  deleting destructor.
- xref_graph: the main table at `0x180023470` is a Qt C++ vtable (`metaObject@QObject` thunk
  resolved), with slot `[0]` a dialog/action handler and slot `[1]` the 0x738-byte deleting
  destructor; the `+0x68` table recorded in F316 (`0x180023488`) is an interior view at main+0x18.
- idapython3: main table is part of a three-view code bank (`0x180018b00` base, `+0x10` main,
  `+0x20` for `+0x68`); slot `[0]` is the `run(arg)` entry (interactive Python prompt persisted in
  netnode `"IDAPython_Data"`), slot `[1]` the 0x4a0-byte deleting destructor, slot `[2]` the event
  handler for codes 0x14/0x4b/0x4c.
- Limits: static analysis only. Imported IDA/Qt/Python API functions are unresolved externals in
  these imports, so names such as netnode operations, GIL acquire/release and `callui` codes are
  inferred from call shape plus the strings/literals that were read; the addresses, sizes, qword
  contents and control flow are factual. Code slots beyond the first three per plugin were not
  decompiled.
