# Plugin chain level 2/3: hexmips base entry, objc +0x68 view, swift run dispatcher, xref_graph Qt slots (swarm `plugin-chain-w7`)

Four vtable-level targets left open by the earlier plugin-chain waves: one hex decompiler module not yet
covered (hexmips), the objc +0x68 interface, the swift `run(code)` dispatcher (F420 only summarized it),
and the xref_graph Qt interface slots beyond `[3]` (F420 stopped at `[3]`). Method is the same as
`plugin-chain-w2`/`w3`: dump the table with `DumpQwords.java`, decompile the code slots with
`ProbeVtable.java`/`DecompileAt.java`, read strings with `PrintStrings.java`, and resolve Qt thunks with
a new `ThunkInfo.java` that follows the `jmp qword ptr [IAT]` to its import symbol.
Static analysis only; no DLL was executed.

## Targets and workspace

| DLL | Size | SHA-256 | Working copy |
|---|---|---|---|
| `hexmips.dll` | 3,470,336 | `59E96D57645A1366EB2EF0E74E50EA48D7A32022DFE706FFD2E9A3D230DEC676` | `zerg-work\plugin-chain-w7\dlls\hexmips.dll` |
| `objc.dll` | 188,928 | `026E9888351D8B353A87249650DBED75F68BE47563D8781660BC0F64C820B2E8` | `zerg-work\plugin-chain-w7\dlls\objc.dll` |
| `swift.dll` | 135,680 | `97255311375335E0AF83E019F7959A2690BDE89867CC3A9CC4ECF97361435B68` | `zerg-work\plugin-chain-w7\dlls\swift.dll` |
| `xref_graph.dll` | 261,120 | `2BD3DC9D7521C4FEC20EA9565174E1FEF2800F78A2462749AFF5CBFF4440E6C0` | `zerg-work\plugin-chain-w7\dlls\xref_graph.dll` |

Source: `C:\Program Files\IDA Professional 9.3\plugins\`. Image base `0x180000000` in all four.

- Private Ghidra 12.2 PUBLIC project: `zerg-work\plugin-chain-w7\project` (project `pcw7`), 8 GB heap
  (`GHIDRA_HEADLESS_MAXMEM=8G`), JDK 25. The shared projects `ida-re\ghidra-dll-project` and
  `ida-re\ghidra-project` were not opened or modified.
- Imports are `-noanalysis` PE imports, so `.pdata` functions start as one-instruction placeholders.
  `ProbeVtable.java`/`DecompileAt.java` remove the placeholder, disassemble the real flow, recreate the
  function and decompile it; `ThunkInfo.java` disassembles a thunk first.
- Scripts in `zerg-work\plugin-chain-w7\scripts` (`DumpQwords.java` from `ida-re\tools\ghidra-scripts`,
  plus `ProbeVtable.java`, `DecompileAt.java`, `PrintStrings.java`, `ThunkInfo.java`, `BlockInfo.java`,
  `MemMap.java`); logs in `zerg-work\plugin-chain-w7\logs`; decompiled C in
  `zerg-work\plugin-chain-w7\decomp\<dll>`.
- Representative command: `analyzeHeadless <project> pcw7 -import <dll> -noanalysis -overwrite
  -scriptPath <scripts> -postScript DumpQwords.java <table> <n> -postScript ProbeVtable.java <table>
  <n> <m> <outDir>`.

---

## 1. hexmips.dll - shared hex base entry

`hexmips.dll` is one of the seven architecture decompiler modules that share one code base (F27/F30/
F57/F104); the earlier waves analyzed hexx64 and hexarm, not hexmips. This section follows hexmips's
own init chain and resolves the interface bank of its 0x5a8-byte decompiler state object.

### 1.1 Init chain

`PLUGIN.init` = `0x1802243e0` (F57):

```c
longlong FUN_1802243e0(void)
{
  undefined *apuStackX_8 [4];
  apuStackX_8[0] = &UNK_1802d7010;
  lVar1 = FUN_180226da0(apuStackX_8);
  if (lVar1 == -1) { lVar1 = 0; }
  return lVar1;
}
```

`FUN_180226da0` is the same one-line registrar as hexarm's `FUN_180228740` (F330) - it indirect-calls
the first slot of the descriptor record:

```c
void FUN_180226da0(undefined8 *param_1) { (**(code **)*param_1)(); }
```

Descriptor record `0x1802d7010` (24 qwords dumped; hexarm's equivalent is `0x1802e8120`):

```
[ 0] 1802d7010 = 0x0000000180226ce0   <- init, thunk_FUN_180227e30
[ 1] 1802d7018 = 0x0000000180227520   -> FUN_180227520
[ 2] 1802d7020 = 0x4574726f70707553     "SupportE"
[ 3] 1802d7028 = 0x6944646572697078     "xpiredDi"
[ 4] 1802d7030 = 0x00646579616c7073     "splayed\0"
[ 5] 1802d7038 = 0x0000000000000000
[ 6] 1802d7040 = 0x454449484f545541     "AUTOHIDE"
[ 7] 1802d7048 = 0x5254534947455220     " REGISTR"
[ 8] 1802d7050 = 0x4143454449480a59     "Y\nHIDECA"
...
```

Strings: `0x1802d7020 = "SupportExpiredDisplayed"`, `0x1802d7040 = "AUTOHIDE REGISTRY\nHIDECANCEL\nThe
technical support period of the Hex-Rays decompiler\nhas expired. You have 3 month grace period ..."`
(same registry-cooldown strings as the other hex modules).

### 1.2 License/support gate `FUN_180227e30` (F330 analog)

`0x180226ce0` is a thunk to `FUN_180227e30`. The gate is the same source as hexarm's `FUN_180228680`
(F330), with hexmips addresses:

- allocates `0x5a8` bytes and constructs the state object with `FUN_1802255e0` (section 1.3);
- `plVar9[0xe]` is the decompiler core at `+0x70`, `plVar9[0x69]` the license object at `+0x348`;
- processor id check `*(int *)(handle + 4) == *(int *)(core + 0x10)` (`handle` = state `[1]`, the API
  handle at `+8`);
- `_time64(0)` vs the license expiry fields `+0x50`/`+0x4c`; if expired, a 30-day warning window
  `0x278d00` and a 7-day registry cooldown `0x93a80` (same constants and `FUN_180226c10` message path
  as F330);
- edition feature bits `& 0x180` at `core + 0x30`, plus the dynamic mask `0x100` or
  `(n+1)*0x40` from `func(3,4)`/`func(3,2)`; if unlicensed it raises `interr(0xc7fb)` and `swi(3)` traps
  (catchable under a debugger);
- when licensed it calls `FUN_180228370` (section 1.4) and registers the hexdsp dispatcher with
  `func_0x1802aade5(FUN_18022c890)` (`FUN_18022c890` is the module's large opcode dispatcher - 89 KB of
  decompiled C; opcode-level audit is out of scope here).

Record `[1]` `FUN_180227520` is the counterpart of hexarm's `FUN_180228f30`: it releases a passed
object through its vtable slot 1, unlocks the global mutex `_DAT_180336f34`, and notifies the UI:

```c
void FUN_180227520(undefined8 param_1,longlong *param_2,undefined8 param_3,undefined8 param_4)
{
  uVar1 = 0;
  if (param_2 != (longlong *)0x0) {
    uVar1 = 1;
    (**(code **)(*param_2 + 8))(param_2);           // release
  }
  func_0x0001802aadf1(_DAT_180336f34);              // unlock global mutex
  ...
  (**(code **)callui_exref)(0x17,&UNK_1802d7320,&uStackX_10);   // UI notification
}
```

### 1.3 State object `FUN_1802255e0` and its interface bank

`FUN_1802255e0` is the 0x5a8-byte constructor (the hexarm equivalent is F383's `FUN_180226f80`):

- main vtable `UNK_1802d5fb0` at `+0x00`; API handles at `+8/+0x10/+0x18`; `-1` at `+0x68`;
- decompiler core from `FUN_18029a200` at `+0x70`;
- two fixed containers `FUN_1802abed0` at `+0xc8` (0x16 elements) and `+0x178` (4 elements);
- license object `0x120` bytes at `+0x348`;
- five interface pointers with back-pointers: `+0x1c8`, `+0x1e0`, `+0x1f8`, `+0x210`, `+0x228`.

Dumping the bank at `0x1802d5f60` shows all six interface pointers are interior views of ONE bank
(the F325 idiom):

```
[ 0] 1802d5f60 = 0x0000000180266640  -> FUN_180266640    <- view +0x1c8 (bank+0x00)
[ 1] 1802d5f68 = 0x0000000180226750  -> FUN_180226750
[ 2] 1802d5f70 = 0x0000000180228c20  -> FUN_180228c20    <- view +0x1e0 (bank+0x10)
[ 3] 1802d5f78 = 0x0000000180226750  -> FUN_180226750
[ 4] 1802d5f80 = 0x0000000180228f60  -> FUN_180228f60    <- view +0x1f8 (bank+0x20)
[ 5] 1802d5f88 = 0x0000000180226750  -> FUN_180226750
[ 6] 1802d5f90 = 0x000000018025b1f0  -> FUN_18025b1f0    <- view +0x210 (bank+0x30)
[ 7] 1802d5f98 = 0x0000000180226750  -> FUN_180226750
[ 8] 1802d5fa0 = 0x00000001802274d0  -> FUN_1802274d0    <- view +0x228 (bank+0x40)
[ 9] 1802d5fa8 = 0x0000000180061490  -> FUN_180061490
[10] 1802d5fb0 = 0x0000000180229be0  -> FUN_180229be0    <- main +0x00 (bank+0x50)
[11] 1802d5fb8 = 0x00000001802267d0  -> FUN_1802267d0
[12] 1802d5fc0 = 0x0000000180005450  -> SUB_180005450
[13] 1802d5fc8 = 0x0000000180227560  -> FUN_180227560
[14] 1802d5fd0 = 0x3230252d58323025   (string block starts)
```

So each view is a `{method, shared-release}` pair (`FUN_180226750` is the common second entry), the
fifth view is `{FUN_1802274d0, FUN_180061490}`, and the main vtable is `bank+0x50`. Reading on from
qword 14 the string block contains the architecture module tags, e.g.
`0x1802d6020 = "HEXMIPS"`, `0x1802d6028 = "HEXMIPS6"`, `0x1802d6030 = "4"` (i.e. `HEXMIPS64`),
`0x1802d6040 = "HEXPC64"`, `0x1802d6048 = "HEXRV"`, `0x1802d6050 = "HEXRV64"`,
`0x1802d6058 = "HEXARC"`, `0x1802d6060 = "HEXARC64"` - the shared code base carries every module name.

### 1.4 Main vtable `0x1802d5fb0` slots

Raw dump: `[0] 0x180229be0`, `[1] 0x1802267d0`, `[2] 0x180005450`, `[3] 0x180227560`, then strings.

**Slot [0] `FUN_180229be0`** - configure/initialize entry; calls the options driver
`FUN_18022a730` and reports success:

```c
undefined1 FUN_180229be0(void)
{
  FUN_18022a730();
  return 1;
}
```

`FUN_18022a730` snapshots the global decompiler config record `_DAT_180336f34` (fields
`+0x238..+0x2f8`), runs the options loop `FUN_180226c50(&UNK_1802d84e0, ...)` with callbacks
`FUN_18022a330/a390/a410/a4a0`, writes accepted values back, calls `FUN_18025d910` when settings
changed, and warns through `0x1802d8810` for an out-of-range option index.

**Slot [1] `FUN_1802267d0`** - deleting destructor of the 0x5a8-byte state object (matches F432's
hexx64 state shape "configure, release, stub, failure handler"):

```c
undefined8 FUN_1802267d0(undefined8 param_1,ulonglong param_2)
{
  FUN_180225c70();                                 // teardown
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x0001802aa5a5(param_1);                 // operator delete
      return param_1;
    }
    _guard_check_icall(param_1,0x5a8);
  }
  return param_1;
}
```

`FUN_180225c70` reinstalls the main table, unregisters the hexdsp dispatcher
(`func_0x1802aade5(0)`) when the license byte `+0x11e & 2` is set, releases every sub-object
(decompiler core at `+0x70`, license object `0x120` at `+0x348`, ...), and at the end invokes a second
descriptor record `0x1802d7500` through the registrar when the flag is set.

**Slot [2] `SUB_180005450`** - stub:

```c
undefined8 FUN_180005450(void) { return 0; }
```

**Slot [3] `FUN_180227560`** - failure/report handler. It takes `(param_1, param_2 = state,
param_3 = error record)`; `param_3+0x18` is a line, `param_3+0x20` a file name. With no line available
and not in batch mode it calls `FUN_18024cd80`; otherwise it formats the file/line message and,
outside batch mode, reports it through `FUN_180202510`; then, if state flag
`+0x538` bit 15 is set, it formats a qstring at `+0x520` and finally executes `swi(3)` - the same
"internal error then trap" idiom as the rest of IDA:

```c
void FUN_180227560(undefined8 param_1,longlong param_2,longlong param_3)
{
  piVar1 = (int *)(param_3 + 0x18);
  if ((*piVar1 == -1) && (*batch_exref == (code)0x0)) {
    FUN_18024cd80(*(undefined8 *)(param_2 + 0x70),piVar1,0);
  }
  else {
    FUN_18021b9f0(piVar1,&puStack_28);
    FUN_18000ef10(&UNK_1802d25c8,*(undefined8 *)(param_3 + 0x20),puVar8);
    if (*batch_exref == (code)0x0) {
      FUN_180202510(&UNK_1802d7450,*(undefined8 *)(param_3 + 0x20),puVar8);
    }
    ...
  }
  uVar2 = *(uint *)(param_2 + 0x538);
  if ((uVar2 >> 0xf & 1) == 0) { return; }
  ...
  pcVar4 = (code *)swi(3);
  (*pcVar4)();
}
```

### 1.5 Second descriptor record `0x1802d7500`

Referenced by the teardown (`FUN_180225c70`): `[0] FUN_180226cf0`, `[1] FUN_180227560` (the failure
handler above), then the strings `"Hex-Rays Decompiler Options"`, `"General"`, `"JUMPOUT..."`.
Dumping: `[0] 1802d7500 = 0x0000000180226cf0 -> FUN_180226cf0`, `[1] 1802d7508 =
0x0000000180227560 -> FUN_180227560`, `[2] 1802d7510 = 0x737961522d786548 "Hex-Ray"`,
`[3] 1802d7518 = 0x69706d6f63654420 " Decompi"`, `[4] 1802d7520 = 0x6974704f2072656c "ler Opti"`,
`[5] 1802d7528 = 0x3c0a0a3120736e6f "ons 1\n\n<"`. So the same state object has a second interface
record for the options UI, in the same "table of code slots + inline strings" layout as `0x1802d7010`.

Evidence: logs `hexmips-run1..7.log`; decompiles `decomp\hexmips\fn_1802243e0.c`,
`fn_180226ce0.c`, `fn_180226da0.c`, `fn_1802255e0.c`, `fn_180227520.c`, `fn_180228370.c`,
`fn_180225c70.c`, `fn_18022a730.c`, `slot0_180229be0.c`, `slot1_1802267d0.c`,
`slot2_180005450.c`, `slot3_180227560.c`.

---

## 2. objc.dll - the +0x68 view

F325 predicted that every plugin's `+0x68` table pointer is an interior view of the main vtable.
F317 recorded objc's `+0x68` as `BADADDR`. This section resolves what `+0x68` actually is in objc.

### 2.1 Main table `0x1800249d8` (24 qwords)

```
[ 0] 1800249d8 = 0x0000000180004760  -> FUN_180004760   (run-code dispatcher, F418)
[ 1] 1800249e0 = 0x00000001800022a0  -> FUN_1800022a0   (0xb58 deleting dtor)
[ 2] 1800249e8 = 0x00000001800021b0  -> FUN_1800021b0   (0x50 sub-object dtor)
[ 3] 1800249f0 = 0x0000000180003a30  (code slot, not probed here)
[ 4] 1800249f8 = 0x000000018001fc90  -> FUN_18001fc90
[ 5] 180024a00 = 0x0000000180003a30
[ 6] 180024a08 = 0x0000000180003a30
[ 7] 180024a10 = 0x0000000180002300  -> FUN_180002300
[ 8] 180024a18 = 0x000000018001fe80  -> FUN_18001fe80
[ 9] 180024a20 = 0x696669746e656449   "Identifi"
[10] 180024a28 = 0x63656a624f206465   "ed Objec"
[11] 180024a30 = 0x7220432d65766974   "tive-C r"
[12] 180024a38 = 0x7620656d69746e75   "untime v"
[13] 180024a40 = 0x3e206e6f69737265   "ersion >"
[14] 180024a48 = 0x00000a302e32203d   "= 2.0\n\0"
...
```

Nine code slots followed by inline strings (`"Identified Objective-C runtime version >= 2.0"`,
`"Identified legacy Objective-C runtime"`, `"No objc info found"`, ...).

### 2.2 +0x68 is the `$ objc` netnode handle, not a table

In the constructor `FUN_180001310` (F317's 0xB58-byte object) the field is just a sentinel:

```c
*param_1 = &UNK_1800249d8;      // main vtable at +0x00
param_1[0xd] = 0xffffffffffffffff;   // +0x68 = BADADDR
```

The plugin init `FUN_180001050` then turns it into a netnode handle (the `"$ objc"` name at
`0x18002549c` was verified with `PrintStrings`):

```c
lVar3 = FUN_180001310(lStackX_8);                 // construct the 0xb58 object
cVar1 = func_0x000180020b64(lVar3 + 0x68, &UNK_18002549c, 0, 1);   // netnode_check(obj+0x68, "$ objc", 0, 1)
if (cVar1 != '\0') {
  lStackX_8 = 1;
  func_0x000180020b7c(*(undefined8 *)(lVar3 + 0x68), 0, &lStackX_8, 8, 0x41);  // netnode_supset(node, 0, &value, 8, 'A')
}
```

The run-code dispatcher `FUN_180004760` (F418's slot [0]) then uses `*(param_1 + 0x68)` as the first
argument of netnode operations throughout, e.g.:

- `func_0x180020b6a(*(param_1 + 0x68), -2, 0x41)` / `func_0x180020b6a(*(param_1 + 0x68), 1, 0x52)` - altval-style reads;
- `func_0x180020b76(*(param_1 + 0x68), &qstr, 1, 0x52)` - read a tagged string (case 3 wants a module path);
- `func_0x180020b7c(*(param_1 + 0x68), -2, &stack, 8)` - write;
- `func_0x180020b8e(*(param_1 + 0x68), 0x52)` - tag cleanup at the end of every case.

Conclusion: in objc `+0x68` is an 8-byte **netnode id** for the `"$ objc"` node (created in init, used
by the run dispatcher), not a vtable and not an interior pointer. F325's interior-table prediction
does not extend to this field; the only vtable of the object is the main table at `+0x00`.

### 2.3 The object's other tables are independent, not interior views

The constructor also installs a series of small tables, none of which is an interior view of the main
table (all are separate 2-5 entry interface tables in the `0x180024880..0x1800249d0` cluster):

```
0x180024880: FUN_180001fc0, 0x180003a30, 0x180003a30, 0x180003a30, 0x180003a30   (0x50 sub-object, slot [2] of main)
0x1800248a8: "NSConcreteGlobalBlock"  (string data - the field F317 recorded at +0x730)
0x1800248c0: "NSConcreteStackBlock"   (string data - field at +0x7a8)
0x1800248d8: FUN_180002940, FUN_180004ce0, FUN_1800023d0, FUN_180002490, ...
0x1800248f0: FUN_180002490, ..., FUN_1800020f0
0x180024908: FUN_180002420, ..., FUN_1800020f0
0x180024920: FUN_180002920, 0x180003a30, FUN_180002260, ...
0x180024938: 0x1800031b0, 0x180003a30, _guard_check_icall x3, 0x180003a30, FUN_180003160, FUN_180003160
0x180024998: FUN_1800044a0, FUN_180002070, FUN_180004230, FUN_180002070
0x1800249a8: FUN_180004230, FUN_180002070, FUN_180004160, FUN_180002070
0x1800249b8: FUN_180004160, FUN_180002070, FUN_1800045a0, FUN_180002070
0x1800249c8: FUN_1800045a0, FUN_180002070, FUN_180004760, FUN_1800022a0 (main table starts at 0x1800249d8)
```

The four `{method, FUN_180002070}` pairs at `0x180024998..0x1800249d0` are the clearest illustration:
each is a two-entry interface table of its own, adjacent to but not part of the main table.

Evidence: logs `objc-run1..3.log`; decompiles `decomp\objc\fn_180001050.c`,
`fn_180001310.c`, `fn_180004760.c`, `fn_180005670.c`.

---

## 3. swift.dll - the run dispatcher

F420 recorded swift's main table `0x18001aa00` as "2 code slots plus demangler type-name strings" and
named `[0]` the `run(code)` dispatcher, but did not decompile it. This section documents it in full.

### 3.1 Main table `0x18001aa00` (12 qwords)

```
[ 0] 18001aa00 = 0x00000001800129d0  -> FUN_1800129d0   (run dispatcher)
[ 1] 18001aa08 = 0x0000000180003e30  -> FUN_180003e30   (0x1f0 deleting dtor)
[ 2] 18001aa10 = 0x0000656c75646f4d   "Module\0"
[ 3] 18001aa18 = 0x6f69736e65747845   "Extensio"
[ 4] 18001aa20 = 0x000000000000006e   "n\0"
[ 5] 18001aa28 = 0x756f6d796e6f6e41   "Anonymou"
...
```

This matches F420: the table is `bank 0x18001a9b0 + 0x50`, two code slots followed by the Swift
demangler's type-kind names.

### 3.2 Slot [0] `FUN_1800129d0` @ `0x1800129d0` - `run(int code)`

```c
undefined8 FUN_1800129d0(longlong param_1,longlong param_2)
{
  switch((int)param_2) {
  case 0:
    uVar2 = FUN_180006410(param_1);
    return uVar2;
  case 1:
    if (((*(byte *)(param_1 + 0xf0) & 1) != 0) && (*(longlong *)(param_1 + 0x88) != 0)) {
      // read a 0x52-tagged string from the stream at +0x68
      lVar3 = func_0x000180015c43(*(undefined8 *)(param_1 + 0x68),&puStack_30,1,0x52);
      if (0 < lVar3) {
        lVar3 = func_0x000180015c37(*(undefined8 *)(param_1 + 0x68),2,0x52);
        cVar1 = FUN_180009280(param_1,&puStack_48,puVar7,lVar3 != 0);   // parse/resolve
        if (cVar1 != '\0') {
          func_0x000180015c49(*(undefined8 *)(param_1 + 0x68),0,puVar7,0,0x52);  // write back
          ...
          return 1;
        }
        ...
      }
      ...
    }
    break;
  case 2:
    if (FUN_180010ae0()) { return FUN_180006c80(param_1,0); }
    break;
  case 3:
  case 4:
    if (FUN_180010ae0() && FUN_180006c80(param_1,1)) {
      if (param_2 == 3) { FUN_18000dd60(); return 1; }
      FUN_18000f000(param_1); return 1;
    }
    break;
  case 5:
    if (FUN_180010ae0()) {
      FUN_180006c80(param_1,1);
      if (((*(byte *)(param_1 + 0xf0) & 1) == 0) || (*(longlong *)(param_1 + 0x88) == 0)) return 1;
      FUN_180004dd0(param_1); return 1;
    }
    break;
  case 6:
    if ((((*(byte *)(param_1 + 0xf0) & 1) != 0) && (*(longlong *)(param_1 + 0x88) != 0)) &&
       (lVar3 = func_0x000180015e41(1), lVar3 != 0)) {
      uVar4 = func_0x000180015d03();
      for (uVar8 = 0; uVar8 < uVar4; uVar8++) {
        puVar5 = (undefined8 *)func_0x000180015cfd(uVar8);
        lVar6 = func_0x000180015d63(&puStack_30,*puVar5,0,0);
        if (0 < lVar6) { FUN_180011860(param_1,lVar3); }
        ...
      }
      return 1;
    }
    break;
  default:
    FUN_180012f00(&UNK_18001c528);       // "Error: unknown run code %d\n"
  }
  return 0;
}
```

Semantics (call shape + strings; import names are unresolved externals): case 0 opens the options
path, case 1 parses/updates a string from the plugin stream at `+0x68`, cases 2-5 gate on an
"is active" predicate before driving the plugin helpers, case 6 iterates a global entry list and
feeds it to `FUN_180011860`, and the default prints the error string at `0x18001c528`
(`"Error: unknown run code %d\n"`, verified with `PrintStrings`).

### 3.3 Callees decompiled

**`FUN_180010ae0` @ `0x180010ae0` - "is active" predicate:**

```c
undefined1 FUN_180010ae0(void)
{
  cVar2 = func_0x000180015c2b(3,4);          // capability/config check
  if (cVar2 == '\0') { return 0; }
  lVar1 = func_0x000180015d1b();             // engine handle
  if ((*(int *)(lVar1 + 4) == 0) ||
      (lVar1 = func_0x000180015d1b(), *(int *)(lVar1 + 4) == 0xd)) {   // processor id 0 or 0xd
    return 1;
  }
  return 0;
}
```

**`FUN_180006410` @ `0x180006410` - case 0, the options/config driver:** reads the state flag word
`+0xf0` and expands it into a bitmask for the options dialog (`auStack_188`), snapshots the plugin name
string at `+0x70/+0x78`, runs the dialog loop `FUN_1800063d0(&UNK_18001c290, FUN_18000a960, ...)`,
and for every selected file calls `FUN_180013090(param_1 + 0x88, path, &out)` and appends the resolved
path to the string list at `+0x1d8` (`FUN_180007f0`/`FUN_180004b70`). It then writes the checkbox
state back into `+0xf0` bit by bit and finishes with `FUN_180012cb0(param_1)`.

**`FUN_180006c80` @ `0x180006c80` - the shared work helper for cases 2-5:** clears the 0xc0-byte
table at `+0xf8..+0x1b8` (0x10-byte stride), empties the list header at `+0x1b8`, calls
`FUN_180011b30`, loads two named inputs `FUN_18000b850(&UNK_180019640)` / `(658)` and applies each
with `FUN_18000ba50`, runs `FUN_180009350`, then walks the list entries and processes them.

**`FUN_180012f00` @ `0x180012f00` - message printer used by the default case:** builds a text
buffer, formats with `func_0x000180015bfb` (vsnprintf-shaped), then calls
`FUN_180010d90(&UNK_18001abd0, text)`.

Evidence: logs `swift-run1.log`; decompiles `decomp\swift\fn_1800129d0.c`, `fn_180010ae0.c`,
`fn_180006410.c`, `fn_180006c80.c`, `fn_180012f00.c`.

---

## 4. xref_graph.dll - Qt interface slots beyond `[3]`

F420 resolved xref_graph's main table `0x180023470` up to slot `[3]` (Qt `metaObject` thunk,
demangled) and stopped. This section resolves `[3]..[13]` and the surrounding Qt vtable cluster.

### 4.1 Main table `0x180023470` (48 qwords)

```
[ 0] 180023470 = 0x0000000180005360  -> FUN_180005360  (UI action handler, F420)
[ 1] 180023478 = 0x0000000180002fa0  -> FUN_180002fa0  (0x738 deleting dtor, F420)
[ 2] 180023480 = 0x0000000180028bf8   (.rdata data - Qt meta-object blob)
[ 3] 180023488 = 0x000000018001d6a2   -> thunk -> PTR_?metaObject@QObject...
[ 4] 180023490 = 0x000000018001d6a8   -> thunk -> PTR_?qt_metacast@QObject...
[ 5] 180023498 = 0x000000018001d6ae   -> thunk -> PTR_?qt_metacall@QObject...
[ 6] 1800234a0 = 0x0000000180002d78  -> FUN_180002d78  (deleting dtor via +0x68 view)
[ 7] 1800234a8 = 0x00000001800044d0  -> FUN_1800044d0  (event override)
[ 8] 1800234b0 = 0x000000018001d6b4   -> thunk -> PTR_?eventFilter@QObject...
[ 9] 1800234b8 = 0x000000018001d6ba   -> thunk -> PTR_?timerEvent@QObject...
[10] 1800234c0 = 0x000000018001d6c0   -> thunk -> PTR_?childEvent@QObject...
[11] 1800234c8 = 0x000000018001d6c6   -> thunk -> PTR_?customEvent@QObject...
[12] 1800234d0 = 0x000000018001d6cc   -> thunk -> PTR_?connectNotify@QObject...
[13] 1800234d8 = 0x000000018001d6d2   -> thunk -> PTR_?disconnectNotify@QObject...
[14..] graph-view action strings ("Fit the selected nodes in the view", "Shift-W",
       "Constantly fix the whole graph in the view", "Layout calculation", "Space", ...)
```

Pre-table region `0x180023440..0x180023468` (12 qwords): five more Qt thunks
(`0x18001d6ba..d2`, i.e. timerEvent, childEvent, customEvent, connectNotify, disconnectNotify) then
`0x180028af0` (Qt meta-object dword data: `[0]=1, [1]=0x0003cd1800000000, [2]=0x00028af000028b18`).
So the table sits inside a larger contiguous Qt vtable/thunk region, as F420 noted.

### 4.2 Thunk resolution (`ThunkInfo.java`: `jmp qword ptr [IAT]` -> import symbol)

| Slot | Thunk | IAT | Import |
|---|---|---|---|
| [3] | 0x18001d6a2 | 0x1800210b0 | `?metaObject@QObject@QT@@UEBAPEBUQMetaObject@2@XZ` |
| [4] | 0x18001d6a8 | 0x1800210b8 | `?qt_metacast@QObject@QT@@UEAAPEAXPEBD@Z` |
| [5] | 0x18001d6ae | 0x1800210c0 | `?qt_metacall@QObject@QT@@UEAAHW4Call@QMetaObject@2@HPEAPEAX@Z` |
| [8] | 0x18001d6b4 | 0x1800210c8 | `?eventFilter@QObject@QT@@UEAA_NPEAV12@PEAVQEvent@2@@Z` |
| [9] | 0x18001d6ba | 0x1800210d0 | `?timerEvent@QObject@QT@@MEAAXPEAVQTimerEvent@2@@Z` |
| [10] | 0x18001d6c0 | 0x1800210d8 | `?childEvent@QObject@QT@@MEAAXPEAVQChildEvent@2@@Z` |
| [11] | 0x18001d6c6 | 0x1800210e0 | `?customEvent@QObject@QT@@MEAAXPEAVQEvent@2@@Z` |
| [12] | 0x18001d6cc | 0x1800210e8 | `?connectNotify@QObject@QT@@MEAAXAEBVQMetaMethod@2@@Z` |
| [13] | 0x18001d6d2 | 0x1800210f0 | `?disconnectNotify@QObject@QT@@MEAAXAEBVQMetaMethod@2@@Z` |

### 4.3 Slot [6] `FUN_180002d78` @ `0x180002d78` - deleting destructor through the +0x68 view

```c
longlong FUN_180002d78(longlong param_1,ulonglong param_2)
{
  param_1 = param_1 + -0x68;            // this = object+0x68 -> recover object
  FUN_1800028e0();                     // teardown (same as slot [1])
  if ((param_2 & 1) != 0) {
    if ((param_2 & 4) == 0) {
      func_0x00018001e116(param_1);     // operator delete
      return param_1;
    }
    _guard_check_icall(param_1,0x738);  // size matches F316's 0x738-byte object
  }
  return param_1;
}
```

This is code-level proof that `0x180023488` (= main+0x18, the pointer F316 recorded at object
`+0x68`) is a second interface view of the SAME 0x738-byte object: the slot subtracts 0x68 from
`this`, runs the same teardown as main slot `[1]`, and frees the same size.

### 4.4 Slot [7] `FUN_1800044d0` @ `0x1800044d0` - QObject::event override

```c
undefined8 FUN_1800044d0(longlong param_1,longlong param_2)
{
  undefined8 uVar1;
  if (*(short *)(param_2 + 8) == 0x3e9) {      // QEvent::type at +8 == 1001 (custom)
    FUN_180004650(param_1 + -0x68);            // this is object+0x68 -> object
    return 1;
  }
  uVar1 = _event_QObject_QT__UEAA_NPEAVQEvent_2__Z();   // QObject::event
  return uVar1;
}
```

A custom event of type `0x3e9` is handled by `FUN_180004650`, everything else is forwarded to
`QObject::event`. (Same `-0x68` this-adjustment as slot [6].)

`FUN_180004650` @ `0x180004650` drains a netnode-backed list into the object's vector: it iterates
super-string values (tag `0x53`) of the netnode at object `+0x710` (`param_1 + 0xe2`), compares each
against entries of a vector, appends `{qstring, len, len}` records (0x18-byte stride) through
`FUN_180005010`/`FUN_1800013d0`, releasing refcounted entries when done. In short: slot [7] is the
Qt event hook that processes deferred xref/graph entries queued in a netnode.

### 4.5 +0x68 view summary

Object `+0x68` = `0x180023488` = main table + 0x18, i.e. the Qt `QObject` base-class view of the
plugin object: `[+0x68 view +0]` metaObject, `+8` qt_metacast, `+0x10` qt_metacall, `+0x18` dtor
(via -0x68), `+0x20` event, `+0x28` eventFilter, `+0x30` timerEvent, `+0x38` childEvent,
`+0x40` customEvent, `+0x48` connectNotify, `+0x50` disconnectNotify. This is the F325 interior-view
idiom confirmed in a Qt multiple-inheritance object.

Evidence: logs `xref_graph-run1..4.log`, `xref_graph-memmap.log`; decompiles
`decomp\xref_graph\fn_1800044d0.c`, `fn_180004650.c`, `fn_180002d78.c`.

---

## Relation to the report and limits

- hexmips: extends F57/F330/F383/F507 to the one hex module not yet covered. The init chain is
  `0x1802243e0 -> descriptor 0x1802d7010 -> thunk 0x180226ce0 -> FUN_180227e30`; the license gate
  repeats hexarm's constants (`0x278d00` warning, `0x93a80` cooldown, `interr(0xc7fb)`, feature mask
  `0x180` + dynamic `0x100`/`(n+1)*0x40`); the 0x5a8 state object has main vtable `0x1802d5fb0` and
  FIVE interior interface views over bank `0x1802d5f60` (main = bank+0x50); main slots are configure
  (slot 0), 0x5a8 deleting destructor (slot 1), stub returning 0 (slot 2), failure handler with
  `swi(3)` (slot 3); a second options record sits at `0x1802d7500`.
- objc: corrects the expectation behind F325 for this plugin - object `+0x68` is not a vtable view.
  It is the `"$ objc"` netnode handle: `-1` in the constructor, created by init
  (`netnode_check(obj+0x68, "$ objc", 0, 1)` + `netnode_supset`), and used as a netnode by the
  run-code dispatcher. The object's many small tables (`0x180024880..0x1800249d0`) are independent
  interface tables, not interior views of `0x1800249d8`.
- swift: F420's run dispatcher is now fully documented - `run(code)` switch 0..6, default
  `"Error: unknown run code %d\n"`, with the is-active predicate, options driver, work helper and
  message printer decompiled.
- xref_graph: F420's table is a Qt C++ vtable; slots `[3]..[13]` are now resolved to concrete Qt
  imports (metaObject, qt_metacast, qt_metacall, eventFilter, timerEvent, childEvent, customEvent,
  connectNotify, disconnectNotify), `[6]` is the 0x738 deleting destructor reached through the
  `+0x68` view (proving `+0x68 = main+0x18` from code), and `[7]` is the event override that handles
  custom event `0x3e9` through `FUN_180004650` and forwards everything else to `QObject::event`.
- Limits: static analysis only. Imported IDA/Qt API functions are unresolved externals in these
  imports, so operation names (netnode check/supset, GIL, callui codes, set_hexdsp) are inferred from
  call shape plus the strings/literals read. Addresses, sizes, qword contents and control flow are
  factual.
