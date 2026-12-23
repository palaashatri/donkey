# Plugin chain level 2: hexx64 state vtable, eh34 run path, idapython3 event handler and dalvik_user dispatcher interface (swarm `plugin-chain-w6`)

Follows four interface surfaces one level deeper than the constructor-level entries:
the hexx64 decompiler state object (F392), eh34's main table and run path (F418), the
idapython3 event-handler slot (F420) and the dalvik_user debugger command dispatcher
(F426). Each table was dumped with `DumpQwords.java`, and two to four code slots per
target were decompiled with `ProbeVtable.java` / `DecompileAt.java` and documented below.
Same method and output format as `plugin-chain-w2-findings.md` (F418),
`plugin-chain-w3-findings.md` (F420), `plugin-chain-w4-findings.md` (F426) and
`plugin-chain-w5-findings.md` (F430).
Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `hexx64.dll` | 3,557,376 | `2E94F11CCE144CF127E8AE5E735347231DDF957971C2920F79B3772F857A09A2` | `zerg-work\plugin-chain-w6\dlls\hexx64.dll` |
| `eh34.dll` | 449,024 | `920755ED553459B628728AD56691B40FA7BF28CF4BB2878E5C0EE2127CD44114` | `zerg-work\plugin-chain-w6\dlls\eh34.dll` |
| `idapython3.dll` | 130,560 | `9AA0D2F2A7AF34FACEFE3C0A592113636241FEA44A5BF147B06DEE456F38A6BB` | `zerg-work\plugin-chain-w6\dlls\idapython3.dll` |
| `dalvik_user.dll` | 389,120 | `1299654D4089A8B2567A2CB2E88B0235DEBFD9079378FE5FEC355EC7E4CB115A` | `zerg-work\plugin-chain-w6\dlls\dalvik_user.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all four.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w6\project` (project `pcw6`),
  8 GB heap (`MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and
  `ida-re\ghidra-project` were not opened or modified.
- Imports are `-noanalysis` PE imports. `.pdata` functions therefore exist only as
  one-instruction placeholders; `ProbeVtable.java` / `DecompileAt.java` remove the
  placeholder, disassemble the real flow, recreate the function and decompile it.
- Scripts in `zerg-work\plugin-chain-w6\scripts`: `DumpQwords.java` (from
  `ida-re\tools\ghidra-scripts`), `ProbeVtable.java`, `DecompileAt.java`,
  `PrintStrings.java`, `DebugFn.java` (from `plugin-chain-w5`) and `SwitchInfo.java`
  (from `hexdispatch-w2`). Logs in `zerg-work\plugin-chain-w6\logs`; decompiled C in
  `zerg-work\plugin-chain-w6\decomp\<dll>`.
- Representative commands:
  `analyzeHeadless <project> pcw6 -import <dll> -noanalysis -scriptPath <scripts> -postScript DumpQwords.java <table> <n> -postScript ProbeVtable.java <table> <n> <m> <outDir>`
  and, on an imported program, `-process <dll> -noanalysis -postScript DecompileAt.java <fn> <outDir>`.

The table addresses are static data addresses, so no runtime was needed.

---

## 1. hexx64.dll - state object vtable `UNK_1802e8180` @ `0x1802e8180`

F392 recorded this as the `[0]` pointer of the 0x5a8-byte decompiler state object built by
`FUN_180226760`, reset to the base table `0x1802e8120` by the state destructor
`FUN_180226df0`, and released through `FUN_180227950`.

Raw qword dump (`DumpQwords.java 0x1802e8180 8`):

```
[ 0] 1802e8180 = 0x000000018022ad60  -> FUN_18022ad60
[ 1] 1802e8188 = 0x0000000180227950  -> FUN_180227950
[ 2] 1802e8190 = 0x0000000180005430  -> FUN_180005430
[ 3] 1802e8198 = 0x00000001802286e0  -> FUN_1802286e0
[ 4] 1802e81a0 = 0x3230252d58323025     "%02X-%02"
[ 5] 1802e81a8 = 0x30252d5832302558     "X%02X-%0"
[ 6] 1802e81b0 = 0x252d583230255832     "2X%02X-%"
[ 7] 1802e81b8 = 0x5041444900583230     "02X\0IDAP"
```

Four code slots, then an inline `"%02X-%02X-%02X-%02X\0"` GUID formatter string followed by
`"IDAP..."` text. The base table installed by the destructor:

```
0x1802e8120: [0] 0x1802bf6f4 (data)      [1] FUN_1802279e0
0x1802e8130: [0] FUN_1802677c0           [1] FUN_1802278d0     <- event-2 listener table (F392)
```

### Slot [0] `FUN_18022ad60` @ `0x18022ad60` - configure (options editor), returns 1

```c
undefined1 FUN_18022ad60(void)
{
  FUN_18022b8b0();
  return 1;
}
```

`FUN_18022b8b0` is the options editor described in F392: it reads the state fields
`+0x238..+0x2f8`, shows the "Hex-Rays Decompiler Options" dialog (with the
"To modify default options, please edit hexrays.cfg" text), writes changed values back
and calls `FUN_18025ea90` on changes; the `UseExternalGraph` registry value is stored at
state `+0x2d0`. The slot itself is a configure entry that always reports success.

### Slot [1] `FUN_180227950` @ `0x180227950` - release / deleting destructor of the 0x5a8-byte state

```c
undefined8 FUN_180227950(undefined8 param_1,ulonglong param_2)
{
  FUN_180226df0();                       // state destructor (F392 section 2.5)
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x0001802bcb25(param_1);       // operator delete
      return param_1;
    }
    _guard_check_icall(param_1,0x5a8);    // CFG-guarded free with the object size
  }
  return param_1;
}
```

The free size `0x5a8` matches F392's state allocation exactly. The destructor it calls
first resets the vptr to `0x1802e8120` (base table above) and, when the license flag
`+0x11e & 2` is set, calls `set_hexdsp(0)` and `0x1802e96d0[0]`.

### Slot [2] `FUN_180005430` @ `0x180005430` - constant-zero stub

```c
undefined8 FUN_180005430(void)
{
  return 0;
}
```

A no-argument stub returning 0 (the "trivial" entry of F392's table summary).

### Slot [3] `FUN_1802286e0` @ `0x1802286e0` - decompilation-failure handler

```c
void FUN_1802286e0(undefined8 param_1,longlong param_2,longlong param_3)
{
  piVar1 = (int *)(param_3 + 0x18);                     // error code
  if ((*piVar1 == -1) && (*batch_exref == 0)) {
    FUN_18024df00(*(undefined8 *)(param_2 + 0x70),piVar1,0);   // decompiler-obj interactive error
  }
  else {
    FUN_18021c950(piVar1,&puStack_28);                  // format the error code into text
    puVar8 = &UNK_1802d3755;                            // empty-string fallback
    if (lStack_20 != 0) puVar8 = puStack_28;
    FUN_18000eef0(&UNK_1802e4798,*(undefined8 *)(param_3 + 0x20),puVar8);  // "%a: %s\n" log line
    if (*batch_exref == 0) {
      ...
      FUN_180202f70(&UNK_1802e9620,*(undefined8 *)(param_3 + 0x20),puVar8);
      // "Decompilation failure:\n%a: %s\n\nPlease refer to the manual to find appropriate actions"
    }
    if (puStack_28 != 0) { lStack_20 = 0; func_0x0001802bcb25(); }
  }
  uVar2 = *(uint *)(param_2 + 0x538);
  if ((uVar2 >> 0xf & 1) == 0) return;                  // bit 0x8000 clear -> done
  uVar5 = func_0x000180003f80(param_2 + 0x520);         // open the error-output path
  puVar8 = &UNK_1802e967c;                              // "w"
  if ((uVar2 & 1) != 0) puVar8 = &UNK_1802e9678;        // "a"
  lVar6 = func_0x0001802bd311(uVar5,puVar8);            // fopen(path, mode)
  if (lVar6 == 0) {
    uVar7 = func_0x0001802bd389(0xffffffff);
    FUN_180202f70(&UNK_1802e1934,uVar5,uVar7);          // "%s: %s" error
  }
  else {
    uVar3 = *(undefined4 *)(param_2 + 0x3d8);           // funcsize
    uVar5 = FUN_180227fc0(param_3,&puStack_28);
    uVar5 = func_0x000180003f80(uVar5);
    FUN_180006830(lVar6,&UNK_1802e9680,*(undefined8 *)(param_3 + 0x20),uVar5,uVar3);
    // fprintf(file, "#error \"%a: %s (funcsize=%d)\"\n", ea, msg, funcsize)
    FUN_180002980(&puStack_28);
    func_0x0001802bcf39(lVar6);                         // fclose
  }
  func_0x0001802bd305(0);                              // qexit(0) (identified in F392)
  pcVar4 = (code *)swi(3);
  (*pcVar4)();                                        // trap
}
```

The slot can terminate the process: when state flag `+0x538` bit 15 is set it opens the
path stored at `+0x520` in append mode (or write mode when bit 0 is set), writes the
`#error "..."` directive and exits via the imported runtime call followed by `swi(3)`.
Strings read with `PrintStrings.java`: `0x1802e9678 = "a"`, `0x1802e967c = "w"`,
`0x1802e9680 = "#error \"%a: %s (funcsize=%d)\"\n"`, `0x1802e4798 = "%a: %s\n"`,
`0x1802e9620 = "Decompilation failure:\n%a: %s\n\nPlease refer to the manual to find appropriate actions"`,
`0x1802e1934 = "%s: %s"`.

Summary: the state object's four-slot table is `{configure, release, constant 0, decompilation failure}`.
The release slot independently re-confirms the 0x5a8 state size; the failure slot is the
one that can write an `#error` stub and exit the process.

---

## 2. eh34.dll - main table `UNK_18005fa10` @ `0x18005fa10` and the run path

This is the pointer stored at object `+0x00` by the constructor `FUN_1800533f0` (F318; F418
dumped the first 16 qwords). The PLUGIN descriptor has `run = 0` (`eh34-plugin-findings.md`
section 1), so the plugin is never entered through `plugin_t::run`; the only run entry is
the first virtual of the `plugmod_t`-shaped object, i.e. main table slot `[0]`.

Raw qword dump (`DumpQwords.java 0x18005fa10 16`):

```
[ 0] 18005fa10 = 0x0000000180005e20  -> FUN_180005e20
[ 1] 18005fa18 = 0x00000001800542f0  -> FUN_1800542f0
[ 2] 18005fa20 = 0x0000343678786568     "hexx64\0\0"
[ 3] 18005fa28 = 0x706d6f63203a6125     "%a: comp"
[ 4] 18005fa30 = 0x656d69742d656c69     "ile-time"
[ 5] 18005fa38 = 0x6973736f706d6920     " imposs"
[ 6] 18005fa40 = 0x00007974696c6962     "bility\0"
[ 7] 18005fa48 = 0x000000018005fca8     (data)
[ 8] 18005fa50 = 0x0000000180055128  -> FUN_180055128
[ 9] 18005fa58 = 0x0000000000000000
[10] 18005fa60 = 0x000000018005fd20     (data)
[11] 18005fa68 = 0x0000000180004870  -> FUN_180004870
[12] 18005fa70 = 0x0000000180009290  -> FUN_180009290
[13] 18005fa78 = 0x000000018005fe78     (data)
[14] 18005fa80 = 0x0000000180004870  -> FUN_180004870
[15] 18005fa88 = 0x0000000180009290  -> FUN_180009290
```

The region continues (dump of 48 qwords):

```
[16] 18005fa90 = 0x6f6c6c6120646162     "bad allo"
[17] 18005fa98 = 0x00006e6f69746163     "cation\0\0"
[18] 18005faa0 = 0x000000018005fd98     (data)
[19] 18005faa8 = 0x0000000180004870  -> FUN_180004870
[20] 18005fab0 = 0x0000000180009290  -> FUN_180009290
[21] 18005fab8 = 0x000000018006b300     (data)   <- module-data area
[22] 18005fac0 = 0x000000018006b3a0     (data)
[23] 18005fac8 = 0x0000000000000000
[24] 18005fad0 = 0x0000000000000140
[25..34] 0
[35] 18005fb28 = 0x000000018006b0c0     (data)
[36..37] 0
[38] 18005fb40 = 0x000000018005a4b8  -> PTR__guard_check_icall_18005a4b8
[39] 18005fb48 = 0x000000018005a4c8  -> PTR__guard_dispatch_icall_18005a4c8
[40..41] 0
[42] 18005fb60 = 0x0000000000000100
[43..47] 0
```

So after the two-slot main interface the table is inline strings, then repeating
`{data pointer, destructor, getter}` records, then zero-filled scratch/config area and the
CFG thunk pointers. All three `{data, dtor, getter}` records are identical in shape:
`FUN_180004870` destroys an 0x18-byte sub-object and `FUN_180009290` returns
`*(this+8)` or the default `0x18005a568`.

### Slot [0] `FUN_180005e20` @ `0x180005e20` - the run entry: returns 1

```c
undefined1 FUN_180005e20(void)
{
  return 1;
}
```

This is the first virtual of the object, i.e. the `plugmod_t::run(arg)` entry (interface
shape inferred from the two-slot vtable + descriptor `run = 0`). It does nothing and
reports success: eh34 has no run-time action of its own - all of its work happens in the
hexx64 decompiler callbacks (get_hexdsp indices 0xCB/0xCD, F318) and in the sub-object
constructed at `+0x68`.

### Slot [1] `FUN_1800542f0` @ `0x1800542f0` - deleting destructor of the 0xdb0-byte object

```c
undefined8 * FUN_1800542f0(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18005fa10;
  FUN_18000aa20(param_1 + 0xd);                    // +0x68 sub-object teardown
  func_0x0001800550d2(_DAT_18006b280);             // clr_module_data
  FUN_180053770(param_1 + 0xd);
  *param_1 = &UNK_18005f200;                       // base-class table
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x000180054ee6(param_1);                // operator delete
      return param_1;
    }
    _guard_check_icall(param_1,0xdb0);             // CFG-guarded free, 0xdb0 bytes
  }
  return param_1;
}
```

The free size `0xdb0` matches F318's allocation. It tears down the `+0x68` sub-object and
clears the module data registered by init.

### Slot [8] `FUN_180055128` @ `0x180055128` - destructor of an 0x18-byte sub-object (interior view)

```c
undefined8 * FUN_180055128(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18005fa50;                       // = main table + 0x40 (interior pointer)
  if ((param_2 & 1) != 0) {
    func_0x0001800550e4(param_1,0x18);             // free 0x18 bytes
  }
  return param_1;
}
```

The vptr it stores, `0x18005fa50`, is the slot's own address - the main table is reused as
an interface view (the F325 interior-table idiom, already noted in F418).

### Record destructor `FUN_180004870` @ `0x180004870` and getter `FUN_180009290` @ `0x180009290`

```c
undefined8 * FUN_180004870(undefined8 *param_1,ulonglong param_2)
{
  *param_1 = &UNK_18005fa68;                       // table of this record (main + 0x58)
  func_0x0001800562c4(param_1 + 1);
  if ((param_2 & 1) != 0) func_0x0001800550e4(param_1,0x18);
  return param_1;
}

undefined * FUN_180009290(longlong param_1)
{
  undefined *puVar1 = &UNK_18005a568;
  if (*(undefined **)(param_1 + 8) != 0) puVar1 = *(undefined **)(param_1 + 8);
  return puVar1;
}
```

`FUN_180004870` is the shared 0x18-byte destructor of the records at main `+0x58`, `+0x68`
and `+0x90`; `FUN_180009290` is their shared getter (field at `+8`, default string
`0x18005a568`). The data targets `0x18005fca8`, `0x18005fd20`, `0x18005fe78`,
`0x18005fd98` all begin with byte `0x01` (`PrintStrings.java`).

### The `+0x68` sub-object and its vtable bank at `0x18005f8a0`

`FUN_180051930(obj+0xd, obj)` constructs the object at `+0x68`; it stores
`*param_1 = &UNK_18005f8a0` (plus further interface pointers at `[6] = 0x18005f9e0`,
`[7] = 0x18005f9f8`, `[9] = 0x18005fa08`). Dumping the bank `0x18005f8a0` shows the
interface this sub-object uses:

```
[ 0] 18005f8a0 = 0x0000000180053e80  -> FUN_180053e80     <- vtable[0]
[ 1] 18005f8a8 = 0x0000000180009ee0  -> FUN_180009ee0     <- vtable[1]
[ 2] 18005f8b0 = 0x0000000180005e00  -> SUB_180005e00
[ 3] 18005f8b8 = 0x0000000180005e00  -> SUB_180005e00
[ 4] 18005f8c0 = 0x000000018000a270  -> FUN_18000a270
[ 5] 18005f8c8 = 0x000000018000a980     (code, no symbol)
[ 6] 18005f8d0 = 0x000000018000a230     (code, no symbol)
[ 7] 18005f8d8 = 0x000000018000a8f0  -> FUN_18000a8f0
...[14..17] 0x1800016e0 _guard_check_icall
[18] 18005f930 = 0x0000000180009c40     (code)
[19] 18005f938 = 0x0000000180009470  -> FUN_180009470
[20] 18005f940 = 0x000000018000a070     (code)
[21] 18005f948 = 0x000000018000a060     (code)
[22] 18005f950 = 0x0000000180009c90     (code)
[23] 18005f958 = 0x000000018000a8e0     (code)
[24..27] 0x1800016e0 _guard_check_icall
[28] 18005f980 = 0x0000000180005e00  -> SUB_180005e00
[29] 18005f988 = 0x1800016e0 _guard_check_icall
[30] 18005f990 = 0x180005e00
[31] 18005f998 = 0x1800016e0
[32] 18005f9a0 = 0x180009ca0
[33] 18005f9a8 = 0x18000a760
...
[40] 18005f9e0 = 0x0000000180053e10     (data)   <- installed at +0x68 object [6]
[41] 18005f9e8 = 0x000000018000a240  -> FUN_18000a240
[42] 18005f9f0 = 0x00000001800093f0     (data)
[43] 18005f9f8 = 0x000000018000a310  -> FUN_18000a310     <- installed at [7]
[44] 18005fa00 = 0x0000000180053e1c     (data)
[45] 18005fa08 = 0x000000018000a990  -> FUN_18000a990     <- installed at [9]
```

Decompiled slots:

```c
// [0] FUN_180053e80 - deleting destructor of the 0xd48-byte +0x68 sub-object
undefined8 FUN_180053e80(undefined8 param_1,ulonglong param_2)
{
  FUN_180053770();
  if ((param_2 & 1) != 0) func_0x0001800550e4(param_1,0xd48);   // free 0xd48 bytes
  return param_1;
}

// [1] FUN_180009ee0 - reset/append callback
undefined8 FUN_180009ee0(longlong param_1,longlong param_2,undefined8 param_3,undefined8 param_4,int param_5)
{
  if (-1 < param_5) {                     // reset the record at +0x228..+0x268 and two containers
    *(undefined8 *)(param_1 + 0x240) = -1;  *(undefined8 *)(param_1 + 0x228) = -1;
    ... FUN_180005b90(param_1 + 0x2a0); FUN_18004b360(param_1 + 0x710); ...
  }
  if (*(char *)(param_1 + 0x238) == '\0') {
    cVar1 = func_0x000180054f0a();
    if (cVar1 == '\0') return 0;
    FUN_18000a4a0(param_1);
  }
  if (*(longlong *)(param_1 + 0x240) == -1) *(undefined8 *)(param_1 + 0x240) = *(undefined8 *)(param_2 + 0x28);
  FUN_1800281f0(param_1 + 0x270,&puStack_48,param_2,param_3,param_4,param_5);
  if (cStack_30 != '\0') FUN_180009e70(param_1,&UNK_18005aa48,*(undefined8 *)(param_2 + 0x28),...);  // error report
  ...
  return 0;
}

// [2]/[3]/[28]/[30] FUN_180005e00 - constant-zero stub
undefined8 FUN_180005e00(void) { return 0; }
```

The `+0x68` object is a 0xd48-byte helper whose table has a deleting destructor at `[0]`,
a reset/append callback at `[1]`, a constant-zero stub repeated many times, and the
module's real EH34 machinery in the remaining slots. The bank is a set of interface
records (`{data-or-thunk, method}` pairs) rather than a pure C++ vtable.

Summary: the run path of eh34 is `plugmod main[0] = FUN_180005e20 -> return 1`: with
`plugin_t::run == 0` and no other dispatcher in the main table, the plugin has no run-time
action; its behaviour is hook-driven. The main table doubles as a bank of small
`{data, destructor, getter}` interface records and as the vtable of the 0x18-byte
sub-object at `[8]` (interior pointer `main + 0x40`), and the `+0x68` sub-object's own
0xd48-byte interface is at `0x18005f8a0`.

---

## 3. idapython3.dll - event handler `FUN_18000b080` @ `0x18000b080` (bank `0x180018b00` + 0x20)

F420 documented the three-view bank and slot `[2]` briefly. The bank dump
(`DumpQwords.java 0x180018b00 12`):

```
[ 0] 180018b00 = 0x000000018000b2e0  -> FUN_18000b2e0   <- object +0x78
[ 1] 180018b08 = 0x0000000180002d50  -> FUN_180002d50
[ 2] 180018b10 = 0x000000018000d9f0  -> FUN_18000d9f0   <- object +0x00 (main)
[ 3] 180018b18 = 0x0000000180002cf0  -> FUN_180002cf0
[ 4] 180018b20 = 0x000000018000b080  -> FUN_18000b080   <- object +0x68 (event view, slot [2])
[ 5] 180018b28 = 0x0000000180002b34     (code)
[ 6] 180018b30 = 0x5f7373616c635f5f     "__class_"
[ 7] 180018b38 = 0x000000000000005f     "_\0"
[ 8] 180018b40 = 0x6f68747950414449     "IDAPytho"
[ 9] 180018b48 = 0x616f6c657270206e     "n preloa"
[10] 180018b50 = 0x6f68747970203a64     "d: pytho"
[11] 180018b58 = 0x206c6c642e59336e     "n3Y.dll "
```

### Slot `[2]` `FUN_18000b080` @ `0x18000b080` - notification handler for events `0x14` / `0x4b` / `0x4c`

```c
undefined8 FUN_18000b080(longlong param_1,longlong param_2)   // param_1 = object + 0x68
{
  if (param_2 == 0x14) {
    uVar3 = (**(code **)(_DAT_180020328 + 0x230))();      // Python GIL acquire
    FUN_180007b80();                                      // force-free leftover forms
    while (_DAT_180020380 != 0) {                          // global vector: ptr at _DAT_180020378, size
      puVar1 = (undefined8 *)*_DAT_180020378;
      (**(code **)callui_exref)(0x6a,*puVar1);             // UI notification code 0x6a
      plVar6 = _DAT_180020378;
      while (true) {                                      // locate the element ...
        if (plVar6 == _DAT_180020378 + _DAT_180020380) goto LAB_18000b2bc;
        if (puVar1 == (undefined8 *)*plVar6) break;
        plVar6 = plVar6 + 1;
      }
      func_0x000180016460(plVar6,plVar6 + 1, ...);         // memmove: remove it
      _DAT_180020380 = _DAT_180020380 + -1;                // size--
      if (puVar1 != 0) {
        if ((longlong *)puVar1[1] != 0) {                  // refcount object
          if (*(longlong *)puVar1[1] < 1) {                 // refcount sanity check
            if (*under_debugger_exref != 0) { swi(3); }
            func_0x000180014fd2(0x7705);                   // interr(0x7705)
            ...
          }
          (**(code **)(_DAT_180020328 + 0x3f0))();         // Python decref
        }
        func_0x0001800151ac(puVar1,0x10);                  // free the 0x10-byte holder
      }
    }
    (**(code **)(_DAT_180020328 + 0x240))(uVar3);          // GIL release
  }
  else if (param_2 == 0x4b) {
    uVar3 = GIL acquire;
    FUN_180007600();                                      // rebuild idc.ARGV
    if (*(int *)(param_1 + 0x40) == 1) FUN_180006e80();    // execute script (mode 1)
    GIL release;
    return 0;
  }
  else if (param_2 == 0x4c) {
    uVar3 = GIL acquire;
    *(undefined1 *)(param_1 + 0x432) = 1;                  // "interactive" flag
    lVar4 = (**(code **)callui_exref)(7,0x1da11b00000000,0,0,0);   // UI query code 7
    if (lVar4 < 1) (**(code **)(param_1 + 0x2e0))(&UNK_18001a258,0);   // fallback: "print_banner()"
    if (*(int *)(param_1 + 0x40) == 2) FUN_180006e80(param_1 + -0x68); // execute script (mode 2)
    GIL release;
    return 0;
  }
  return 0;
}
```

Event semantics:
- `0x14` (database close/reset): under the GIL, drain the global vector of 0x10-byte
  Python holder objects - notify the UI (`callui` code `0x6a`), unlink each element,
  decref and free it. The refcount sanity failure path traps with `interr(0x7705)` + `swi(3)`.
- `0x4b` (batch start): rebuild `idc.ARGV` (`FUN_180007600`) and, in mode `+0x40 == 1`,
  execute the saved script (`FUN_180006e80`).
- `0x4c` (interactive start): set byte `+0x432 = 1`, query UI code 7, and on failure call
  the object method at `+0x2e0` with `"print_banner()"`; in mode `+0x40 == 2` execute the
  saved script through the object base (`param_1 - 0x68`).

### Helper `FUN_180007b80` @ `0x180007b80` - force-free leftover Python form objects

Walks the global array `_DAT_180020420` / `_DAT_180020428`; for each entry it gets the
`title` attribute (`PyW_TryGetAttrString`, string `0x180019634 = "title"`), checks it is a
Python string, and prints
`"WARNING: Form \"%s\" was not Free()d. Force-freeing.\n"` (`0x180019650`, fallback
`"<unknown title>"` at `0x180019640`) through `FUN_180008190`. It then looks up the
`Free` method (`0x180019688 = "Free"`, args `0x180019684 = "()"`) and calls it; when the
method is missing it reports `"WARNING: Couldn't free form object at %p:\n"`
(`0x180019690`), decrefs the object and removes it from the array (same memmove/refcount
pattern as the 0x14 handler, including the `interr(0x7705)` trap).

### Helper `FUN_180007600` @ `0x180007600` - rebuild `idc.ARGV`

Reads a line source (`func_0x1800150fe(&UNK_1800185a0)`, string `"ARGV"`), iterates its
items with `func_0x1800150c2`, converts each to a Python string (`+0x3d0`),
stores it in a new list (`+0x268`) at index `i`, formatting the index with `"%d"`
(`0x180019c80`). It then imports the module `"idc"` (`0x180019c84`) and sets
`idc.ARGV = list` (`+0x338`), releasing everything afterwards. So event `0x4b` refreshes
the batch-mode argument vector visible to Python scripts.

### Helper `FUN_180006e80` @ `0x180006e80` - execute the saved script

```c
char FUN_180006e80(longlong param_1)
{
  puStack_28 = 0; lStack_20 = 0; uStack_18 = 0;
  puVar2 = &UNK_18001a5ea;                              // ""
  if (*(longlong *)(param_1 + 0x98) != 0) puVar2 = *(undefined **)(param_1 + 0x90);  // script path
  setup_new_execution(auStackX_8,1);
  cVar1 = FUN_180005ed0(param_1,puVar2,0,&puStack_28,&UNK_18001a268,0,0);  // "IDAPython_ExecScript"
  if ((_DAT_1800200f0 == 0) || (--_DAT_1800200f0 == 0)) FUN_18000dd50(&DAT_1800200e8);
  if (cVar1 == '\0')
    FUN_18000e430(&UNK_18001a4f8,puVar2,...);           // "IDAPython: error executing '%s':\n%s"
  ...
  return cVar1;
}
```

The script path is the qstring at object `+0x90/+0x98`; the executor is
`FUN_180005ed0` with the mode string `"IDAPython_ExecScript"` (`0x18001a268`), and errors
are reported with `"IDAPython: error executing '%s':\n%s"` (`0x18001a4f8`).

Summary: the event view's `[2]` is a notification handler. `0x14` is the teardown that
force-frees leftover Python form objects and drains a global holder vector; `0x4b` and
`0x4c` are the batch/interactive startup paths that rebuild `idc.ARGV`, set the
interactive flag and execute the saved script under the GIL.

---

## 4. dalvik_user.dll - dispatcher `FUN_180005650` @ `0x180005650` over `debugger_t` vtable `0x18004b270`

F426 dumped the first 24 qwords of the `debugger_t` interface and decoded the dispatcher
as a command switch over `0..0x2c`. The full table (`DumpQwords.java 0x18004b270 80`)
has 76 slots followed by inline strings:

```
[ 0] 18004b270 = 0x18003dfb0  -> FUN_18003dfb0      [ 1] 18004b278 = 0x1800046b0  (data)
[ 2] 18004b280 = 0x1800046b0  (data)                [ 3] 18004b288 = 0x180014620  -> FUN_180014620
[ 4] 18004b290 = 0x180003d00  -> FUN_180003d00      [ 5] 18004b298 = 0x18003c790  -> FUN_18003c790
[ 6] 18004b2a0 = 0x18003ef50  (data)                [ 7] 18004b2a8 = 0x18003ef80  -> FUN_18003ef80
[ 8] 18004b2b0 = 0x18003de30  -> FUN_18003de30      [ 9] 18004b2b8 = 0x1800180e0  -> FUN_1800180e0
[10] 18004b2c0 = 0x18000e150  -> FUN_18000e150      [11] 18004b2c8 = 0x180010730  (data)
[12] 18004b2d0 = 0x180010210  (data)                [13] 18004b2d8 = 0x1800040a0  -> _guard_check_icall
[14] 18004b2e0 = 0x18000fa70  -> FUN_18000fa70      [15] 18004b2e8 = 0x180010be0  -> FUN_180010be0
[16] 18004b2f0 = 0x18000fdf0  -> FUN_18000fdf0      [17] 18004b2f8 = 0x18000f6a0  -> FUN_18000f6a0
[18] 18004b300 = 0x180010340  -> FUN_180010340      [19] 18004b308 = 0x18000fc10  -> FUN_18000fc10
[20] 18004b310 = 0x18000f900  -> FUN_18000f900      [21] 18004b318 = 0x1800046b0  (data)
[22] 18004b320 = 0x180010740  -> FUN_180010740      [23] 18004b328 = 0x1800040a0  -> _guard_check_icall
[24] 18004b330 = 0x180010f30  -> FUN_180010f30      [25] 18004b338 = 0x180010ef0  -> FUN_180010ef0
[26] 18004b340 = 0x180010800  -> FUN_180010800      [27] 18004b348 = 0x180010520  -> FUN_180010520
[28] 18004b350 = 0x180011160  -> FUN_180011160      [29] 18004b358 = 0x180004710  (data)
[30] 18004b360 = 0x1800054b0  (data)                [31] 18004b368 = 0x180010160  -> FUN_180010160
[32] 18004b370 = 0x180004710  (data)                [33] 18004b378 = 0x180004700  (data)
[34] 18004b380 = 0x180004720  (data)                [35] 18004b388 = 0x180010500  -> FUN_180010500
[36] 18004b390 = 0x180011140  -> FUN_180011140      [37] 18004b398 = 0x180010230  -> FUN_180010230
[38] 18004b3a0 = 0x18000f510  -> FUN_18000f510      [39] 18004b3a8 = 0x18000f980  -> FUN_18000f980
[40] 18004b3b0 = 0x18003e250  -> FUN_18003e250      [41] 18004b3b8 = 0x1800046b0  (data)
[42] 18004b3c0 = 0x180004700  (data)                [43] 18004b3c8 = 0x18003e660  -> FUN_18003e660
[44] 18004b3d0 = 0x18003dda0  -> FUN_18003dda0      [45] 18004b3d8 = 0x180004710  (data)
[46] 18004b3e0 = 0x1800040a0  -> _guard_check_icall [47] 18004b3e8 = 0x1800046b0  (data)
[48] 18004b3f0 = 0x1800046b0  (data)                [49] 18004b3f8 = 0x1800046b0  (data)
[50] 18004b400 = 0x18003f230  (data)                [51] 18004b408 = 0x180010f70  -> FUN_180010f70
[52] 18004b410 = 0x18003c9d0  -> FUN_18003c9d0      [53] 18004b418 = 0x18003daa0  -> FUN_18003daa0
[54] 18004b420 = 0x180004700  (data)                [55] 18004b428 = 0x1800046b0  (data)
[56] 18004b430 = 0x18003c770  (data)                [57] 18004b438 = 0x18003f630  (data)
[58] 18004b440 = 0x18003f660  (data)                [59] 18004b448 = 0x1800054a0  (data)
[60] 18004b450 = 0x1800149f0  -> FUN_1800149f0  [61] 18004b458 = 0x180004730  (data)
[62] 18004b460 = 0x180004700  (data)                [63] 18004b468 = 0x1800046c0  -> FUN_1800046c0
[64] 18004b470 = 0x180004700  (data)                [65] 18004b478 = 0x180004700  (data)
[66] 18004b480 = 0x18003e060  -> FUN_18003e060  [67] 18004b488 = 0x1800040a0  -> _guard_check_icall
[68] 18004b490 = 0x18003ddc0  -> FUN_18003ddc0  [69] 18004b498 = 0x180004700  (data)
[70] 18004b4a0 = 0x180004700  (data)                [71] 18004b4a8 = 0x1800046b0  (data)
[72] 18004b4b0 = 0x1800046b0  (data)                [73] 18004b4b8 = 0x1800040a0  -> _guard_check_icall
[74] 18004b4c0 = 0x180007340  -> FUN_180007340  [75] 18004b4c8 = 0x18003f1e0  -> FUN_18003f1e0
[76] 18004b4d0 = "AUTOHIDE NONE\n%a: %s\0"  (string data from here on)
```

`(data)` entries are pointers that merely lack a symbol in the `-noanalysis` import;
`0x1800046b0` is the constant-zero stub (`undefined8 FUN_1800046b0(void) { return 0; }`,
decompiled in F426) and `_guard_check_icall` the CFG guard thunk.

### Dispatcher guard and interface resolution

From the decompiled `FUN_180005650` (`param_1` is the object's `+0x68` view):

```c
if (*(int *)(*(longlong *)dbg_exref + 0x10) != *(int *)(param_1 + 0x20) ||
    *(longlong *)(*(longlong *)dbg_exref + 0x20) != *(longlong *)(param_1 + 0x30))
  return 0;                                            // wrong debugger context
plVar16 = (longlong *)(param_1 + -0x68);                // object base
plVar14 = (longlong *)(**(code **)(*plVar16 + 0x10))(plVar16);   // main[2] -> debugger_t (+0xe0)
switch (param_2) { ... }
```

The guard compares the current debugger context (process id at `dbg_exref+0x10`, flag word
at `+0x20`) with the plugin object (`+0x20` / `+0x30`), recovers the object base from the
interface pointer, and resolves the `debugger_t` interface through the main table's
accessor slot `+0x10`.

### Command map (case -> `debugger_t` vtable byte offset, `slot = offset / 8`)

| case | target | case | target |
|---|---|---|---|
| 0 | `FUN_1800052e0` (attach; also `+0x48`, `+0x60`, `+0x50` on failure) | 0x17 | `+0x120` (36) |
| 1 | `+0x68` (13) then `+0x50` (10) (detach) | 0x18 | `+0x128` (37) |
| 2 | `+0x40` (8) | 0x19 | main `+0x28` (5) |
| 3 | `+0x78` (15) | 0x1a | `+0x158` (43) |
| 4 | `+0x88` (17) | 0x1b | `+0x168` (45) |
| 5 | `+0x70` (14) | 0x1c | `+0x170` (46) |
| 6 | `+0x220` (68) | 0x1d/0x1e/0x1f | `+0xf0` (30) |
| 7 | no-op (tail returns 1) | 0x20/0x21 | `+0x198` (51) |
| 8 | `+0x90` (18) | 0x22 | `+0x1a0` (52) |
| 9 | `+0x98` (19) | 0x23 | `+0x1a8` (53) |
| 10 | `+0x80` (16) | 0x24 | `+0x160` (44) |
| 0xb | `+0xa0` (20) | 0x25 | `+0x188` (49) |
| 0xc | `+0xa8` (21) | 0x26 | `+0x200` (64) |
| 0xd | `+0xb0` (22) | 0x27 | `+0x208` (65) |
| 0xe | `+0xb8` (23), then `FUN_18003ee10` if the char arg is non-zero | 0x28 | `+0x210` (66) |
| 0xf | `+0xc0` (24) | 0x29 | `+0x228` (69) |
| 0x10 | `+0xc8` (25) | 0x2a | `+0x238` (71) |
| 0x11 | `+0xd0` (26) | 0x2b | `+0x240` (72) |
| 0x12 | `+0xd8` (27) | 0x2c | main `+0x30` (6), then `FUN_180007460(base, attachedByte)` |
| 0x13 | `+0xe0` (28) | | |
| 0x14 | `+0xe8` (29) | | |
| 0x15 | `+0xf8` (31) | | |
| 0x16 | `+0x118` (35) | | |

### Case 0 - attach path `FUN_1800052e0` @ `0x1800052e0`

```c
int FUN_1800052e0(longlong *param_1,undefined8 param_2,undefined4 param_3,undefined8 param_4,undefined8 param_5)
{
  plVar4 = (longlong *)(**(code **)(*param_1 + 0x10))();       // debugger_t
  (**(code **)(*plVar4 + 0x58))(plVar4,(byte)debug_exref[2] & 1);  // debug flags
  lVar1 = param_1[0x10];                                       // +0x80 string
  if (lVar1 == 0) { LAB_180005359: plVar4[0x51] = 0; }         // +0x288
  else {
    lVar5 = func_0x000180047196(lVar1);
    if (lVar5 == 0) goto LAB_180005359;
    FUN_1800043a0(plVar4 + 0x50,lVar1,lVar5);                  // +0x280 string copy
  }
  lVar1 = param_1[0x12];                                       // +0x90 string
  if (lVar1 != 0 && (lVar5 = func_0x000180047196(lVar1)) != 0) {
    FUN_1800043a0(plVar4 + 0x53,lVar1,lVar5);                  // +0x298
  } else plVar4[0x54] = 0;                                     // +0x2a0
  *(int *)(plVar4 + 0x56) = (int)param_1[0x11];                // +0x2b0
  plVar4[0x4f] = param_1[0x13];                                // +0x278
  cVar2 = (**(code **)(*plVar4 + 0x48))(plVar4,param_2,param_3,param_4,param_5);  // start/attach
  if (cVar2 == '\0') iVar3 = -1;
  else {
    iVar3 = (**(code **)(*plVar4 + 0x60))(plVar4,&uStackX_8,param_5);            // query result
    if (iVar3 == 1) {
      param_1[0x13] = param_1[0x13] | uStackX_8;
      FUN_180007460(param_1,1);
      *(undefined1 *)(param_1 + 0x1a) = 1;                     // +0xd0 attached byte
      uVar6 = 0;
      do {                                                     // 5 records, stride 0x28
        cVar2 = func_0x000180045c5b(&UNK_18004b4f0 + (longlong)(int)uVar6 * 0x28);
        if (cVar2 == '\0') goto LAB_180005452;
        uVar6 = uVar6 + 1;
      } while (uVar6 < 5);
      func_0x00018003bf50(1);
LAB_180005452:
      (**(code **)(*param_1 + 0x18))(param_1);                 // main[3]
      iVar3 = 1;
    }
    else (**(code **)(*plVar4 + 0x50))(plVar4);                // cleanup on failure
  }
  return iVar3;
}
```

Attach fills the `debugger_t` fields `+0x278/+0x280/+0x288/+0x298/+0x2a0/+0x2b0` from the
plugin object, calls the start method `+0x48`, and on success calls `+0x60`, ORs the
result into object `+0x98`, sets the attached byte at `+0xd0`, scans five 0x28-byte
process records at `0x18004b4f0`, and calls main table slot `[3]`. On failure it calls
`+0x50` (the same slot used by case 1).

### Slot 8 `+0x40` `FUN_18003de30` @ `0x18003de30` - enumerate entries into a vector

```c
undefined8 FUN_18003de30(longlong *param_1,longlong *param_2,undefined8 param_3)
{
  plVar2 = param_1 + 0x22;                                 // container at +0x110
  FUN_1800065e0(plVar2,0);                                 // clear
  (**(code **)(*param_1 + 0x18))(param_1,plVar2,param_3);  // refill via slot +0x18
  uVar9 = param_1[0x23];                                   // count
  // release the old 0x20-byte entries of param_2 (each with a string at +8)
  param_2[1] = 0;
  if (param_2[2] < uVar9) *param_2 = func_0x000180045bb9(param_2,*param_2,uVar9,0x20);  // grow
  for each source entry (stride 0x40 at *plVar2):           // copy into param_2
    puVar4 = (0x20-byte destination record);
    *puVar4 = *puVar3;                                      // id
    lVar7 = 8; if (1 < *(ulonglong *)(puVar3 + 0xc)) lVar7 = 0x28;
    puVar5 = lVar7 + puVar3;
    if (...) FUN_1800043a0(puVar1,*puVar5);                // copy string
  return 1;
}
```

A getter that clears the object's container at `+0x110`, refills it through the object's own vtable slot `+0x18`, and copies the entries into the caller's vector (0x20-byte records `{id, string}` from 0x40-byte source records).

### Slot 10 `+0x50` `FUN_18000e150` @ `0x18000e150` - detach/cleanup

```c
undefined8 FUN_18000e150(longlong param_1)
{
  FUN_180036dd0(param_1 + 0x2b8);                          // reset the connection object
  lStack_28 = 0; uStack_20 = 0; uStack_18 = 0;
  if (DAT_18005e328 == '\0')
    cVar1 = FUN_1800126a0(0,&lStack_28,&UNK_18004cc80);    // lookup A
  else
    cVar1 = FUN_18000ed00(&lStack_28,&UNK_18004cc68,*(undefined4 *)(param_1 + 0x510));  // lookup B
  if ((cVar1 == '\0') && (1 < uStack_20))
    FUN_1800076d0(&UNK_18004cc50,lStack_28);               // warning dialog
  if (lStack_28 != 0) { uStack_20 = 0; func_0x000180045b83(); }
  FUN_1800237c0();                                        // final cleanup
  return 1;
}
```

The detach/cleanup method: resets the debugger connection at `+0x2b8`, looks up a
configuration/registry entry (two different lookups selected by `DAT_18005e328`,
keyed by object `+0x510` in the second), warns through `FUN_1800076d0` when the lookup
fails but returned more than one element, and runs the final cleanup `FUN_1800237c0`.

### Slot 14 `+0x70` `FUN_18000fa70` @ `0x18000fa70` - append a record to the hash container

```c
void FUN_18000fa70(longlong param_1)
{
  FUN_18003e990(param_1,&UNK_18004c2c8);                   // prepare the record
  if (*(int *)(param_1 + 0x514) == 1) FUN_180033da0(param_1 + 0x2b8);
  *(undefined4 *)(param_1 + 0x514) = 0;
  uStack_68 = 0xffffffff; uStack_64 = 0; uStack_60 = -1; uStack_58 = 0; ...
  func_0x000180045ce5(&uStack_68,0xc);                     // init a 0xc-dword record
  uStack_68 = *(undefined4 *)(param_1 + 0x1e8);            // key fields
  uStack_64 = *(undefined4 *)(param_1 + 0x520);
  uStack_60 = -1; uStack_58 = 1;
  if (*(ulonglong *)(param_1 + 0x88) <= *(longlong *)(param_1 + 0x98) + 1U)
    FUN_18000bf30(param_1 + 0x78,1);                       // grow hash table at +0x78
  uVar4 = *(longlong *)(param_1 + 0x88) - 1;               // mask
  *(ulonglong *)(param_1 + 0x90) &= uVar4;                 // index
  uVar5 = *(longlong *)(param_1 + 0x90) + *(longlong *)(param_1 + 0x98);
  lVar1 = (uVar5 & uVar4) * 8;
  if (*(longlong *)(lVar1 + *(longlong *)(param_1 + 0x80)) == 0)
    *(undefined8 *)(lVar1 + *(longlong *)(param_1 + 0x80)) = FUN_180046380(0x48);   // allocate node
  puVar2 = *(undefined4 **)(*(longlong *)(param_1 + 0x80) + (*(longlong *)(param_1 + 0x88) - 1U & uVar5) * 8);
  *puVar2 = 0xffffffff; puVar2[1] = 0; *(undefined8 *)(puVar2 + 2) = -1; *(undefined1 *)(puVar2 + 4) = 0; puVar2[5] = 0;
  func_0x000180045cdf(puVar2,&uStack_68);                  // copy the record into the node
  *(longlong *)(param_1 + 0x98) = *(longlong *)(param_1 + 0x98) + 1;   // count++
  func_0x000180045c07(&uStack_68);
  FUN_180046360(uStack_18 ^ (ulonglong)auStack_88);        // /GS check
}
```

An append operation on the open-addressing hash table at object `+0x78..+0x98`: it grows
the table, allocates a 0x48-byte node, fills `{id, 0, -1, 0, 0}` + a copied 0xc-dword
record keyed by `+0x1e8`/`+0x520`, and increments the count.

Summary: the dispatcher is a complete `0..0x2c` command switch over the 76-slot
`debugger_t` interface. New facts beyond F426: the full table dump (slots through
`+0x258`, string data from slot 76), the exact case-to-offset map, and decompiled bodies
for the attach path `FUN_1800052e0`, the detach method `+0x50` (`FUN_18000e150`), the
enumeration getter `+0x40` (`FUN_18003de30`) and the hash-append method `+0x70`
(`FUN_18000fa70`).

---

## Relation to the report and limits

- hexx64: F392's state vtable `0x1802e8180` is dumped and all four slots are decompiled:
  `[0]` configure (options editor, returns 1), `[1]` release (state destructor + free
  `0x5a8` - independent corroboration of the state size), `[2]` constant-zero stub,
  `[3]` decompilation failure (formats/logs the error, shows the failure dialog, and when
  state `+0x538` bit 15 is set writes `#error "%a: %s (funcsize=%d)"` to the file at
  `+0x520` and exits). The base table installed by the destructor is
  `0x1802e8120 = {0x1802bf6f4, FUN_1802279e0}`.
- eh34: F418's main table is re-dumped and extended. The run path is `main[0] =
  FUN_180005e20` which returns 1 (descriptor `run = 0`), so eh34 has no run-time action -
  it is hook-driven. The table continues with three identical `{data, dtor, getter}`
  records (`FUN_180004870` / `FUN_180009290`, 0x18-byte sub-objects), the `[8]` interior
  table at `main + 0x40`, and the `+0x68` sub-object's own interface bank at
  `0x18005f8a0` (0xd48-byte object; `[0]` dtor, `[1]` reset/append callback, many
  constant-zero stubs).
- idapython3: extends F420's slot `[2]` (`FUN_18000b080`) in detail: `0x14` drains the
  global Python-holder vector (UI code `0x6a`, decref, free 0x10) after force-freeing
  leftover forms (`FUN_180007b80`, strings `"title"`, `"Free"`, the two WARNING formats);
  `0x4b` rebuilds `idc.ARGV` (`FUN_180007600`) and executes the saved script in mode 1;
  `0x4c` sets the interactive flag `+0x432`, queries UI code 7, falls back to the
  `"print_banner()"` method, and executes in mode 2. The executor `FUN_180006e80` runs the
  path at `+0x90/+0x98` as `"IDAPython_ExecScript"` and reports
  `"IDAPython: error executing '%s':\n%s"`.
- dalvik_user: extends F426's dispatcher summary with the complete 76-slot
  `debugger_t` dump, the full case-to-offset map and four decompiled method bodies.
- Limits: static analysis only. Imported IDA/Qt/Python API functions are unresolved
  externals in these imports, so names such as GIL acquire/release, `callui` codes,
  Python dealloc and netnode operations are inferred from call shape plus the
  strings/literals that were read; addresses, sizes, qword contents and control flow are
  factual. Only the slots listed above were decompiled; the remaining interface methods
  are dumped but not documented individually.
