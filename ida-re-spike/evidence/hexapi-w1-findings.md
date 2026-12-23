# hexapi-w1 findings - hexx64.dll registration internals and decompiler API objects

Worker: hexapi-w1 (swarm). Target: `C:\Users\palaa\code\zerg-work\hexmods\hexx64.dll`
(3,557,376 bytes, PE32+ x86-64, image base 0x180000000).
Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\hexapi-w1\hexapi-w1`,
one import of hexx64.dll, full auto-analysis, then `DecompileSelected.java` and
`DumpQwords.java` on the addresses below. All decompiled `.c` files cited live under
`C:\Users\palaa\code\zerg-work\hexapi-w1\decomp*\`.

Notation: `FUN_x` = Ghidra auto-name at address x. "observed" = directly in the
decompiled code / data; "inferred" = interpretation from the surrounding evidence.

---

## 0. PLUGIN descriptor (entry point)

`PLUGIN` export VA 0x180349300 (`plugin_t`, 24+ qwords). Evidence:
`ida-re/evidence/hexx64-plugin-struct.txt` (UTF-16LE dump).

| field | value | observed meaning |
|---|---|---|
| [0] | 0x10000000384 | version 0x384 = 900, flags 0x1 |
| [1] | 0x180225560 | **init function** |
| [2] | 0 | term |
| [3] | 0 | help |
| [4] | 0x1802e50f8 | comment "This is a decompilation plugin." |
| [5] | 0x1802e5118 | empty string |
| [6] | 0x1802e5120 | name "Hex-Rays Decompiler" |
| [7] | 0x1802e5134 | empty string |
| [8..11] | "HEXRAYS_VERSION9.3.0.260213" | 32-byte version tag |
| [12..23] | "ROM", ".text", ".rdata", ".got", ".got2", ".got.plt", ... | section-name table |

The two empty strings at [5]/[7] are read from the DLL bytes, not resolved by
Ghidra (the descriptor fields sit in .rdata at 0x1802e50f8..0x1802e5140).

---

## 1. Init chain (PLUGIN -> registration -> hexdsp)

```
PLUGIN[1] = 0x180225560  FUN_180225560 (init)
   -> builds 1-entry array { &UNK_1802e91e0 } and calls FUN_180227f20
      0x1802e91e0: [0] 0x180227e60   [1] 0x1802286a0
                  then "SupportExpriDDisplayed", "AUTHORIZED REGISTRY HEADER..."
   -> FUN_180227f20: (*(code **)*param_1)()   // calls slot 0 only
   -> 0x180227e60 = thunk to FUN_180228fb0   (license/support/edition gate)
      -> FUN_180226760  build 0x5a8 state object
         -> FUN_18029c310 -> FUN_18029ad90  build 0xee0 decompiler core object
      -> license checks (expiry dialogs, edition feature bits)
      -> set_module_data(&DAT_18034b6f4, state)
      -> FUN_1802294f0(state)  registration core
         -> ... hook_event_listener(0/2/3/1, state+0x1f8/0x1c8/0x1e0/0x210)
         -> register_post_event_visitor(3, state+0x228)
         -> register_cfgopts(0x1802e47c0, 27, FUN_180228870, state)
      -> set_hexdsp(FUN_18022da10)   // the hexdsp interface
```

Teardown is the mirror image: the state vtable slot 1 (`FUN_180227950`) runs
`FUN_180226df0`; when license flag byte +0x11e has bit 1 it does
`set_hexdsp(0)` and invokes table 0x1802e96d0 slot 0 (`FUN_180227e70`, the
unregister path). Table 0x1802e96d0 = { 0x180227e70, 0x1802286e0,
"Hex-Rays Decompiler Options\n\n1 <..." }.

---

## 2. Function catalogue

### 2.1 `FUN_180225560` @ 0x180225560 - PLUGIN init
- Stack array `[0] = &UNK_1802e91e0`; calls `FUN_180227f20`.
- Returns 0 when the callee returns -1, else the callee's value.
- No traps, no allocation.
- Evidence: `decomp/dll_0x180225560_180225560.c`.

### 2.2 `FUN_180227f20` @ 0x180227f20 - registrar trampoline
- Body is exactly `(**(code **)*param_1)();` - indirect call of the first
  pointer of the table passed in. No state, no return value.
- This is why only slot 0 of 0x1802e91e0 runs at init; slot 1
  (`FUN_1802286a0`) is the release half of the same interface table.

### 2.3 `FUN_180228fb0` @ 0x180228fb0 - license/support/edition gate
Entry reached from the thunk at 0x180227e60 (Ghidra: `thunk_FUN_180228fb0`).
- Allocates 0x5a8 with `qalloc_or_throw`, builds it with `FUN_180226760`.
  If allocation returns 0 the code still dereferences the null state
  (`plVar8[0xe]`) - OOM crashes here instead of a clean error.
- Fields used: state+0x08 (engine handle), state+0x70 (decompiler object),
  state+0x348 (license record).
- Processor check: `*(int *)(state[1] + 4)` vs `*(int *)(decompiler_obj + 0x10)`.
  On mismatch it formats `"%s: requires %s processor (%s cannot handle it)\n"`
  with the decompiler name (`decompiler_obj+0x18` = "HEXX64") and one of
  x64/MIPS64/ARM64/PPC64/ARC at 0x1802e91c0/1d0/1c8/1dc/1d8 (or
  `DAT_1802d9ba8` = "?").
- Bitness check: `"%s: is a %d-bit database, %s cannot handle it\n"`, width
  0x10/0x20/0x40 derived from `getinf(3) & 6`.
- After a mismatch: `FUN_180228540(decompiler_obj, 0)` looks up plugin options
  by the lower-cased module name (fallback "hexrays"). If options exist:
  `set_database_flag(1,1); qexit(1)` (process exit - the hard trap path).
- Support expiry: if license+0x50 != 0 and license+0x4c == 0:
  `delta = license+0x50 - _time64(0)`. `delta < 1` -> "support expired"
  dialog; `delta < 0x278d00` (30 days) -> "will expire soon" dialog. Both
  build registry key `"<Name>_<version>"` ("SupportExpiredDisplayed" /
  "SupportExpiringDisplayed" + "_9.3.0.260213"), call `reg_int_op` with a
  0x93a80 s (7 day) cooldown, and show the text through
  `FUN_180227d90` -> `callui(0x1c,...)` + `callui(0x30,...)`.
- Hard license expiry: if license+0x4c != 0 and now >= +0x4c ->
  "Sorry, your Hex-Rays license has been expired." dialog.
- Edition feature check: `(*(uint *)(license_product + 0x30) & 0x180) == 0`
  -> `FUN_18024dda0(0xc7fb)` then `swi(3)` (or plain `swi(3)` under a
  debugger). Dynamic mask: `getinf_flag(3,4) ? 0x100 : (getinf_flag(3,2)+1)*0x40`.
- If licensed: `set_module_data(&DAT_18034b6f4, state)`,
  `FUN_1802294f0(state)`. On 0: `state->vtable[1](state,1)`,
  `clr_module_data`, log "Hex-Rays: could not initialize processor
  subsystem", free, return 0. On success: `set_hexdsp(FUN_18022da10)`,
  return state.
- Every non-registered path ends at `LAB_18022924f`:
  `(**(code **)(*state + 8))(state,1)` (release).
- Evidence: `decomp2/dll_0x180227e60_180227e60.c`.

### 2.4 `FUN_180226760` @ 0x180226760 - decompiler state constructor (0x5a8)
- `[0]` vtable `&UNK_1802e8180` (4 slots, see section 5).
- `[1..3]` (0x08/0x10/0x18) = engine handles from imported getters
  (`func_0x1802bcc9f`, `func_0x1802bd353`, `func_0x1802bd359`).
- `[0xe]` (+0x70) = `FUN_18029c310(state)` -> 0xee0 decompiler object.
- `[0x19]` (+0xc8): `eh_vector_constructor_iterator_(ptr, 8, 0x16,
  FUN_180012e30, FUN_1800145a0)` = **22 x 8-byte elements**; element ctor
  zeroes the slot, element dtor is `clear_tinfo_t` -> tinfo_t[22] (inferred).
- `[0x2f]` (+0x178): same iterator, **4 elements** -> tinfo_t[4].
- `[0x33]/[0x34]` (+0x198/+0x1a0) = -1/-1 (BADADDR pair).
- Five sub-interface objects (vtable, 0, back-pointer to state):
  +0x1c8 vtable 0x1802e8130; +0x1e0 vtable 0x1802e8140;
  +0x1f8 vtable 0x1802e8150; +0x210 vtable 0x1802e8160;
  +0x228 vtable 0x1802e8170.
- `[0x69]` (+0x348) = 0x120-byte license/config record, zeroed, +0x11e flag byte.
- Sub-objects created by dedicated constructors, stored at (qword index):
  0x60 FUN_18004a930, 0x61 FUN_180059db0, 0x62 FUN_1802bac10,
  0x63 FUN_1800aefa0, 0x64 FUN_180235d70, 0x65 FUN_1801a1870,
  0x66/0x67 FUN_180175b50, 0x68 FUN_180129b60, 0x6e FUN_180278030 (hx view),
  0x7e FUN_180250630, 0x7f FUN_1802878d0 (mv view), 0x80 FUN_18010d610,
  0x81 func_0x180005430, 0x82/0x83 FUN_1801a69d0/FUN_1801a6a40,
  0x84 FUN_180205fe0, 0x8d FUN_18023ca50, 0x90 FUN_1801302b0,
  0xaa FUN_1802652a0, 0xae FUN_18026d630, 0xaf FUN_18026d6a0.
- Tail: `func_0x1802bcf1b(license + 0x10, decompiler_obj + 0x18, 0x10)` copies
  the module name ("HEXX64") into the license record (observed).
- No traps; allocation failures are handled by the callees.

### 2.5 `FUN_180226df0` @ 0x180226df0 - state destructor
(F383 cites 0x180226f80 as the constructor; in hexx64 0x180226f80 is *inside*
this function - see section 11.)
- First `*param_1 = &PTR_FUN_1802e8180`; last `*param_1 = &PTR_LAB_1802e8120`.
- If `(*(byte *)(license + 0x11e) & 2) != 0`: `set_hexdsp(0)` and call
  table 0x1802e96d0 slot 0 (`FUN_180227e70`).
- Destroys every sub-object listed in 2.4 (each with its own dtor), frees the
  license record (`FUN_1800093f0` + `free`), the tinfo arrays
  (`_eh_vector_destructor_iterator_` 0x16 and 4 with `FUN_1800145a0`),
  removes the four event listeners (`remove_event_listener`), frees the config
  qvector at +0x350 and every qvector at +0x3a8..+0x478, calls the release slot
  of the +0x90 object, etc.
- Evidence: `decomp3/dll_0x180226f80_180226df0.c`.

### 2.6 `FUN_180227950` @ 0x180227950 - state vtable[1] (release)
- Calls `FUN_180226df0()` (state dtor).
- If `param_2 & 1`: `(param_2 & 4) == 0` -> `qfree(state)`;
  else `_guard_check_icall(state, 0x5a8)` (CFG-checked free with the object size).

### 2.7 `FUN_18022ad60` @ 0x18022ad60 - state vtable[0]
- `FUN_18022b8b0()` then `return 1`. `FUN_18022b8b0` is the options editor:
  it reads state+0x238..0x2f8, shows the "Hex-Rays Decompiler Options" dialog
  (`FUN_180227dd0` with the embedded UI string, "To modify default options,
  please edit hexrays.cfg"), writes changed values back and calls
  `FUN_18025ea90` on changes; the `UseExternalGraph` registry value is stored
  at state+0x2d0.

### 2.8 `FUN_1802286e0` @ 0x1802286e0 - state vtable[3] (decompilation failure)
- param_3 = error object: +0x18 error code, +0x20 ea.
- code == -1 and not batch: `FUN_18024df00(state+0x70, &code, 0)`.
- else formats via `FUN_18021c950`, logs `"%a: %s\n"`, and (not batch)
  `FUN_180202f70("Decompilation failure:\n%a: %s\n\nPlease refer to the
  manual to find appropriate actions", ...)`.
- If state+0x538 bit 15 (0x8000) is set: opens the path stored at state+0x520
  (`FUN_180003f80`), writes `#error "%a: %s (funcsize=%d)"` and
  `qexit(0)` - process exit trap.
- Frees the format buffer.

### 2.9 `FUN_1802294f0` @ 0x1802294f0 - registration core
- `FUN_1802229b0(state,1)`, `FUN_180228ab0(state)`.
- Checks `decompiler_obj->vtable[0]()` (0x1802f4840 slot 0 =
  FUN_1802b2710); false -> return 0.
- `FUN_1801264c0(*(decompiler_obj + 0x60) + 0x580)`.
- `FUN_18021f130(state)` - type-table registration (F174).
- installs `_set_invalid_parameter_handler(F_18022c7b0)` once
  (global DAT_18034b6f8 saves the old handler).
- `FUN_18024a0c0(state)`, `FUN_18028c220(state)` (hex-view UI, F174).
- `hook_event_listener(0, state+0x1f8, state, 0)`.
- `is_cvt64()` true -> `FUN_1802832d0(state)`, set bit 0 (`|= 1`) at
  `*(state+0x348)+0x11e`, `FUN_18022ad70`, `FUN_18025ec10`, return 1.
- Else: `hook_event_listener(2, state+0x1c8, state, 0)`,
  `(3, state+0x1e0)`, `(1, state+0x210)`,
  `register_post_event_visitor(3, state+0x228, state)`.
- `FUN_180267260`, `FUN_18027da40(1)`, `FUN_18027ce10`,
  `FUN_18027cd00`.
- `register_cfgopts(&PTR_s_LOCTYPE_BGCOLOR_1802e47c0, 0x1b, FUN_180228870,
  state)`; failure -> `FUN_18024dda0(0xcc9f)` + `swi(3)`.
- Logs the hotkey line ("The hotkeys are %s: decompile, %s: decompile all.",
  "F5" and "Ctrl-F5"), "Hex-Rays Decompiler plugin has been loaded
  (v9.3.0.260213)", and a license line
  `"  License: %s %s (%d user%s)\n"` built from license+0x54..0x59, +0x5a,
  +0x3e.
- Plugin options: if state+0x70 == 0 it uses `get_plugin_options("hexrays")`,
  else it lower-cases `decompiler_obj+0x18` ("HEXX64") and calls
  `get_plugin_options(name)` (fallback "hexrays").
  `FUN_18022a4a0(state, options, state+0x520, 0)` -> state+0x538; under a
  debugger OR 0x8000.
- `FUN_18025ec10(state)`; set bit 1 (`|= 2`) at `*(state+0x348)+0x11e`;
  return 1.
- Trap path: 0xcc9f.

### 2.10 `FUN_180228ab0` @ 0x180228ab0 - decompiler config loader
- `FUN_18022bfd0(license + 0x20, "memcmp;strcasecmp;strcmp;stricmp;
  strncasecmp;strncmp;strnicmp;wcscmp;wcsncmp;wmemcmp")` - stores the list of
  string functions into the license/data record's qvector at +0x20.
- Frees config string at +0x350, `FUN_18022a830(state, "hexrays", 1)`.
- `netnode_check(&node, "$ hexrays", 0, 0)`, `netnode_valobj(node, &v, 8)`
  -> state+0x58c.
- `netnode_supval(node, 0, buf, 0x400)` -> versioned blob. First byte is a
  version char. Old format (< 'M'): raw copy into state+0x238.
  New format: `unpack_dd` sequence into state+0x240, 0x244, 0x248, 0x24c,
  0x250, 0x254, 0x258, 0x25c, then 0x280, 0x284, 0x28c, 0x288, 0x2c8,
  0x290, 0x2d8..., 0x2f8 (version-gated).
- Trap paths: `FUN_18024dda0(0xc918)` (blob longer than 0x60 in old format),
  `(0xc919)` (unknown version below 'P'), `(0xc9f1)` (offset overrun),
  `(0xcdcc)` (nested block overrun), each followed by `swi(3)`.
- Clamps MAX_FUNC_ARGS to 0x100; `UseExternalGraph` registry -> state+0x2d0.
- Key inference: the fields written at state+0x240..0x258 and
  0x280/284/288/28c/290 match cfgopt ids 0x240..0x258 and
  0x280/284/288/28c/290 (section 8), i.e. the blob stores option values at
  offsets equal to their cfgopt ids.

### 2.11 `FUN_1802229b0` @ 0x1802229b0 - database/ABI environment validator
- Reads `getinf_buf(0x62, 0x10)`, `getinf_flag(3,0x20)`, `getinf_flag(3,4)`,
  `getinf(3)`, `getinf(5)`, `get_abi_name()`, `getinf(0x43)`.
- Compares them with the cached copies at state+0x80..0x98 and the ABI string
  at state+0xa0; if changed, re-caches all of them.
- Calls `decompiler_obj->vtable[0x158]()` (slot 43 = FUN_1802b8a30) ->
  state+0x93; if non-zero calls `FUN_18022b870(state)`.
- Calls `FUN_180002070(decompiler_obj+0xb8, +0x108)` and
  `FUN_18020b7f0(+0x118, +0xc8)`; failure -> `FUN_18024dda0(0)` + `swi(3)`.
- `getinf(99)` 0xb0/0x100 -> `FUN_18005e320()` selects state+0x94 = 1/2.

### 2.12 `FUN_180227e70` @ 0x180227e70 - module deinit (0x1802e96d0[0])
- `FUN_1800b0ad0(state,0)`, `FUN_180236450`, `FUN_1802724c0`,
  `FUN_18025acf0(state,-1,1)`.
- `register_cfgopts(0x1802e47c0, 0, FUN_180228870, state)` (0 = unregister).
- `FUN_18027da40(0)`, `FUN_180267e40(state)`,
  `decompiler_obj->vtable[1]()`, `FUN_180261e80(state)`,
  `FUN_180223250(state)`, restore the old invalid-parameter handler.
- Failure to unregister cfgopts -> `FUN_18024dda0(0xcc9f)` + `swi(3)`.

### 2.13 `FUN_180228870` @ 0x180228870 - cfgopt change callback
- `get_module_data(&DAT_18034b6f4)`; sets bit 0 (`|= 1`) at
  `*(state+0x348)+0x11e`.
- No trap; null module data would fault.

### 2.14 `FUN_18022a9a0` @ 0x18022a9a0 - license information dialog
- `qsnprintf(buf,0x28,"com.hexrays.%s", license+0x10)` then `qstrlwr`.
- Loops 0x22 (34) pairs at 0x1802e8300 = { product id, description }:
  IDAPRO/IDA Pro, IDAEDU/IDA Educational, IDAPC/IDA Home for Intel x64,
  IDAARM/IDA Home for ARM, IDAPPC/IDA Home for PowerPC,
  IDAMIPS/IDA Home for MIPS, ...
- On a prefix match: fills a 0x48-byte descriptor with vendor
  "Hex-Rays SA", version "9.3.0.260213", URL "https://www.hex-rays.com",
  the expiry date (`qstrftime "%d %b %Y"` from +0x4c or +0x50),
  "License"/"Support" label, user count +0x3e and the license id +0x5a.
- Formats `"Copyright (c) 2007-2026 Hex-Rays <support@hex-rays.com>\n
  Licensed to: %s %s (%d user%s)\n%s expires at: %s"` and calls
  `callui(0x66, 0, &descriptor)`.
- Trap: no product match -> `FUN_18024dda0(0x226)` + `swi(3)`.

### 2.15 `FUN_180228540` @ 0x180228540 - plugin options resolver
- Copies `obj+0x18` (module name), lower-cases it, `get_plugin_options(name)`.
- If not found and param_2 != 0: fallback `get_plugin_options("hexrays")`.

### 2.16 `FUN_18029ad90` @ 0x18029ad90 - decompiler core object constructor (0xee0)
- `FUN_1802be76c(0xee0)` = operator new with `_callnewh` loop (throws on
  failure; `FUN_1802bf3ac`).
- `[0]` vtable `&PTR_FUN_1802f4840` (~0x230 bytes; 70 slots dumped; e.g.
  slot 0x2b (byte +0x158) = FUN_1802b8a30, slot 0x33 (+0x198) = FUN_18029b710).
- `[1]` = 0xee0 (own size); `[3]` (+0x18) = "HEXX86" or "HEXX64" from
  `getinf_flag(3,4)`; `[6]` (+0x30) = 0xc11d0; `[10]` (+0x50) = 4;
  +0x54 = 4; `[0xb]` (+0x58) = 8; +0x5c = 0x10; `[0xc]` (+0x60) = state.
- Embedded 2-slot interface at +0x160: vtable `&PTR_FUN_1802f4830`
  = { FUN_1802b49c0, FUN_1802278d0 }, +0x168 = 0, +0x170 = self.
- Many BADADDR fields +0x178..+0x2bc, +0x2c4 = -1, +0xec4 = -1.
- Destructor `FUN_1802a3650`: calls `vtable[0x198/8](obj, 1)`.
- This is the "decompiler object" that the state holds at +0x70; its vtable
  slot 0 is the capability check run by the registration core, and slot
  +0x158 is queried by the environment validator.

### 2.17 `FUN_180278030` @ 0x180278030 -> `FUN_180274f20` - pseudocode view object (0x19f0)
- `FUN_1802be76c(0x19f0)`, then `FUN_180274f20(obj, state)`.
- FUN_180274f20 builds a long chain of 9 small action-listener objects at
  +0x2b6.. (each `{vtable, 1, self}`, e.g. PTR_FUN_1802eef90,
  PTR_FUN_1802ef040, PTR_FUN_1802ef068, PTR_FUN_1802ef348, PTR_FUN_1802ef2a8,
  PTR_FUN_1802ef2d0, PTR_FUN_1802eea40, PTR_FUN_1802ef2f8, PTR_FUN_1802ef320),
  then registers the pseudocode-view actions:
  hx:Rename, hx:SetType, hx:GenPseudo, hx:CreateCFile, hx:JumpPseudo,
  hx:ResTypeInfo, hx:CallDecomp, hx:XrefDecomp, hx:StockComments,
  hx:AddPseudoCmt, hx:DelPseudoCmt, hx:CollapseItem, hx:ExpandItem,
  hx:CollapseDecls, hx:ExpandDecls, hx:MarkDecompiled, hx:UnmarkDecompiled,
  hx:Copy2Asm, hx:ToggleShowCasts, hx:ToggleSSEIntrinsics, hx:AddEmptyLine,
  hx:JumpNextParen, hx:JmpXref, hx:JumpGlobalXref, hx:JumpNewPseudo,
  hx:EditCmt, hx:EditBlockCmt, hx:DelOrphanCmts, hx:GenHtml,
  hx:ToggleSkippableInsn, hx:UserDefinedCall, hx:SendIDB, hx:ExtractFunc.
- Each action record carries key/hotkey/menu path strings, e.g.
  "Ctrl-F5" Create C file, "Ctrl-~" Produce C file, "Alt-Enter" Jump to
  pseudocode in a new view, "Numpad+/-" expand/collapse,
  "/,Numpad/" edit comment.
- Stored at state+0x370 (index 0x6e); destroyed by `FUN_18027b0f0`.

### 2.18 `FUN_1802878d0` @ 0x1802878d0 -> `FUN_180283dd0` - microcode view object (0x850)
- `FUN_1802be76c(0x850)`, then `FUN_180283dd0(obj, state)`.
- FUN_180283dd0 builds a chain of ~30 helper objects (each
  `{vtable, 1, self}`), then registers the microcode-view actions:
  mv:ToggleDisplayNumorig, mv:ToggleDisplayValnums, mv:ToggleViewShort,
  mv:ToggleDisplayEA, mv:GenMicro ("Generate microcode", Ctrl-Shift-F8),
  mv:RaiseMicro ("Raise maturity level"), mv:LowerMicro,
  mv:HighestMicro, mv:JmpXref, mv:JmpXrefFrom (Ctrl-J),
  mv:JumpToDisasm, mv:EditBlockCmt, mv:EditCmt, mv:InsertInsn,
  mv:DeleteInsn, mv:Refresh, mv:DisplayChains, mv:DisplayVdTypes,
  mv:DisplayMCGraph ("Display microcode graph..."),
  mv:DisplayCTree ("Display ctree..."), mv:StructuralAna.
- Calls `FUN_1802298c0(*obj, FUN_18028a290)` and
  `hook_event_listener(3, obj+0xff*8, obj, 0)`,
  `hook_event_listener(1, obj+0x102*8, obj, 0)` (+0x7f8 / +0x810).
- Stored at state+0x3f8 (index 0x7f); destroyed by `FUN_18028a820`.

### 2.19 Small sub-object constructors (all use operator new `FUN_1802be76c`)
| ctor | object | vtable/notes |
|---|---|---|
| FUN_18004a930 | size not recovered; 25 bytes initialised | no explicit vtable |
| FUN_180059db0 | >=0xc0 (24 qwords zeroed) | no explicit vtable |
| FUN_1802bac10 | vtable at +0x40 = PTR_FUN_1802f7af8; -1 fields; back-pointer +0x00/+0x48 |
| FUN_1800aefa0 | 0x28 | state back-pointer at +0x20 |
| FUN_180235d70 | 0x1e8 | vtable at +0x8 = PTR_FUN_1802eaa48; circular sentinel node at +0x100 (0x10-byte node, links to itself, flags 0x101 at +0x18) |
| FUN_180175b50 | 0x10 | `{0,0}` |
| FUN_180129b60 | 0x18 | zeroed |
| FUN_180250630 | vtable at +0x40 = PTR_FUN_1802ebe20; state at +0x00; -1 at +0x58/+0x60 |
| FUN_1802652a0 | 0x30 | vtable PTR_FUN_1802ed4e0; +0x08 = 0x28; +0x10 = 0x4000001; +0x18 "HEXRAYS"; +0x20 "Hex-Rays Decompiler"; +0x28 state - product/edition descriptor |
| FUN_18026d630 | 0x28 | embedded 0x28 list sentinel (self-linked, 0x101 at +0x18) at +0x10; +0x20 = 1 |
| FUN_18026d6a0 | 0x18 | +0x08 = -1, +0x0c = 0 |
| FUN_180205fe0 | 0x30 (6 qwords zeroed) | no explicit vtable |
| FUN_1801302b0 | returns 0 unless getinf(99) is 0xb0/0x100, then FUN_180204020(state) | conditional object |
| FUN_18010d610 | not decompiled (stored at +0x80) | - |

---

## 3. State object layout (0x5a8), consolidated

```
+0x000  vtable 0x1802e8180
+0x008  engine handle A
+0x010  engine handle B
+0x018  engine handle C
+0x040  ... zero
+0x070  0xee0 decompiler core object (vtable 0x1802f4840)
+0x0c8  tinfo_t[22]        (8-byte elements, dtor clear_tinfo_t)
+0x178  tinfo_t[4]
+0x198  BADADDR (qword)
+0x1a0  BADADDR (qword)
+0x1c8  event listener 2  {vtable 0x1802e8130, 0, state}
+0x1e0  event listener 3  {vtable 0x1802e8140, 0, state}
+0x1f8  event listener 0  {vtable 0x1802e8150, 0, state}
+0x210  event listener 1  {vtable 0x1802e8160, 0, state}
+0x228  post-event visitor {vtable 0x1802e8170, 0, state}
+0x300  sub-object 0x60
+0x308  sub-object 0x61
+0x310  sub-object 0x62
+0x318  sub-object 0x63
+0x320  sub-object 0x64 (0x1e8)
+0x328  sub-object 0x65
+0x330  sub-object 0x66
+0x338  sub-object 0x67
+0x340  sub-object 0x68
+0x348  license/config record (0x120)
+0x350  config string qvector {ptr,len,cap}
+0x370  pseudocode view 0x19f0
+0x3f0  sub-object 0x7e
+0x3f8  microcode view 0x850
+0x400  sub-object 0x80
+0x408  sub-object 0x81
+0x410  sub-object 0x82
+0x418  sub-object 0x83
+0x420  sub-object 0x84
+0x468  sub-object 0x8d
+0x480  sub-object 0x90
+0x520  output-path buffer (FUN_180003f80)
+0x538  uint flags (options result; 0x8000 under debugger)
+0x550  sub-object 0xaa
+0x570  sub-object 0xae
+0x578  sub-object 0xaf
+0x580  counter (incremented in event 0x1f)
+0x588  uint flags (used by event handlers; bits 0x10, 0x20, 0x200, 0x400,
        0x800, 0x1000 observed)
+0x58c  int from "$ hexrays" netnode value
+0x598  tree root (lookup in event 0x60)
+0x5a8  end
```

License/config record (0x120) fields:
```
+0x010  module name ("HEXX64" copied 0x10 bytes from decompiler_obj+0x18)
+0x020  qvector: string-function list ("memcmp;strcasecmp;...")
+0x03e  ushort: user count
+0x04c  int: support period (0 = none)
+0x050  int: support expiry
+0x054  edition/version bytes 0x54..0x59
+0x05a  license id string
+0x11e  byte flags: bit0 set by the cfgopt callback and the is_cvt64 branch;
        bit1 = registration done / hexdsp live (checked by the destructor)
```

---

## 4. `hexdsp` interface - `FUN_18022da10` @ 0x18022da10

- Installed by `set_hexdsp(FUN_18022da10)` after successful registration;
  removed by `set_hexdsp(0)` in the destructor. So in this build the
  decompiler service interface (`hexdsp_t`) is **one dispatcher entry**, not
  an array of individual function pointers.
- Signature (from use): `retval FUN_18022da10(int opcode, void *a, void *b,
  void *c, void *d, ...)`.
- Opcode space: cases 0..0x273 (0x274 = 628 slots), with 625 present cases;
  0xa8, 0x26c and 0x26d are absent. So the interface has ~625 methods.
- Structural observation: the switch is organised in repeated blocks of
  13 opcodes. Example: the "create a 0x10-byte node" implementation appears at
  opcodes 0xc, 0x19, 0x26, 0x33, 0x40, 0x4d, 0x5a, 0x67, 0x74
  (0xc + 13k, k=0..8) - nine repetitions - and many other cases repeat with
  the same 13 stride (e.g. 0x1, 0xe, ...).
- Concrete opcodes:
  - **7**: handshake. If `*param_3 == 0xdec0de00000004` it writes
    `*(param_3[1]) = FUN_18022da10` and returns 0xdec0de (the caller gets the
    hexdsp pointer). Observed in FUN_18025c370 case 7.
  - **0x80**: allocate a 0x18 object `{0, 0, 0xffffffff}`.
  - **0x81/0x82**: free/destroy that object.
  - **0x83..0x8e**: calls into the 0x180207xxx/0x180208xxx/0x180209xxx
    object API (FUN_180207520, FUN_180207740, FUN_180207210, FUN_1802075d0,
    FUN_1802095d0, FUN_1802091a0, FUN_1802090d0, FUN_1802081a0,
    FUN_18020a6f0, FUN_1802082e0, FUN_180207d10, FUN_180208a00).
  - **0x93..0x99**: id-based calls (FUN_180220e40, func_0x18021ff20,
    func_0x180221170, func_0x180222ee0, func_0x18021e1a0, func_0x18021ee80,
    func_0x1800a6080).
  - **0xa4..0xa7, 0xa9, 0xaa**: object factories using
    `FUN_180224e80()` (global context) + FUN_18021db30/FUN_18021de00/
    FUN_18021ec20/FUN_18021cd70/FUN_180220a90/FUN_18021c460, then
    `func_0x1802bcbd3` copies the result into param_2.
  - **0xcb..0xdf**: a compact family FUN_1800014b0, FUN_180001880,
    FUN_1800015c0, FUN_180001620, FUN_180001540, FUN_180002460,
    FUN_1800024d0, FUN_180002390, FUN_180001980, FUN_180002260,
    func_0x180001e20, func_0x180001e50, FUN_180001ea0, FUN_18010dac0,
    func_0x180001a20, func_0x180001920, func_0x1800018e0,
    func_0x1800020b0, FUN_180001bd0, FUN_180001a50, func_0x180001f70.
- Trap paths: null required arguments -> `FUN_18024dda0(code)` + `swi(3)`
  (or bare `swi(3)` under a debugger) with codes
  0xc83a, 0xcd9a, 0xcd9b, 0xcd9c, 0xcd9d, 0xcd9e, 0xcd9f, 0xcda0, 0xcda1,
  0xcda2 observed. Allocation failure -> `FUN_180002760` + `FUN_1802bf706`
  (&UNK_1803430f0) + `swi(3)` (C++ exception path).
- Evidence: `decomp2/dll_0x18022da10_18022da10.c`.

---

## 5. Vtables

| address | slots | meaning |
|---|---|---|
| 0x1802e8180 | 4: FUN_18022ad60, FUN_180227950, FUN_180005430, FUN_1802286e0 | state vtable: [0] configure, [1] release, [2] trivial (returns 0), [3] decompilation failure |
| 0x1802e8120 | - | state base vtable (set by the destructor at the end) |
| 0x1802e8130 | 2: FUN_1802677c0, FUN_1802278d0 | listener for event 2 |
| 0x1802e8140 | 2: FUN_180229da0, FUN_1802278d0 | listener for event 3 |
| 0x1802e8150 | 2: FUN_18022a0e0, FUN_1802278d0 | listener for event 0 |
| 0x1802e8160 | 2: FUN_18025c370, FUN_1802278d0 | listener for event 1 |
| 0x1802e8170 | 2: FUN_180228650, FUN_180061690 | post-event visitor for event 3 |
| 0x1802e8110 | 2: (base) | listener base vtable (dtor sets it) |
| 0x1802f4840 | ~70 slots | decompiler core object vtable |
| 0x1802f4830 | 2: FUN_1802b49c0, FUN_1802278d0 | decompiler core embedded listener (+0x160) |
| 0x1802d9ee8 | - | visitor base vtable |

---

## 6. Event listener sub-objects

Each sub-object is `{vtable, 0, state}`; the handler receives
`(self, event_code, args)`. The state is reached at `self+0x10` (or `self+8`
for the post-event visitor).

- `FUN_1802677c0` (event 2, breakpoints): code 0x13 with `*param_3` 0/1
  toggles a breakpoint: it reads the name at the address with
  `callui(0x451, ea)`, parses it with `qsscanf` as `$<ea>`, `get_func`;
  on enable it decompiles the function via
  `FUN_1800b1fd0` and installs it with `FUN_180265070`, on disable
  `netnode_supdel`. Codes 0x14/0x15 clear state+0x588 bits 0xa/0xb/0xc/0xe
  and call `callui(0x18,10,0)` when bit 0xb was set.
- `FUN_180229da0` (event 3): handles 1, 0xd/0x32, 0x1e, 0x12/0x14/0x16/
  0x18/0x1a/0x1c/0x1d, 0x1f, 0x20/0x21/0x23/0x27/0x29, 0x22, 0x2a, 0x2b,
  0x2c, 0x31, 0x34, 0x35, 0x40, 0x48, 0x4c, 0x50/0x52, 0x51 by calling
  FUN_1800bc780, FUN_18023fa80, FUN_180267b80, FUN_180245740,
  FUN_180238bd0, FUN_180265300, FUN_180241900, FUN_1800b8480,
  FUN_1800baf40, FUN_18023fb90, FUN_18025fb50 and setting state+0x588
  bits 0x10/0x20.
- `FUN_18022a0e0` (event 0): 0x1c (set_tinfo on flags 0xc2000000),
  0x56 (state+0x588 |= 0x30, calls embedded vtable at state+0x1e0 with
  0x1f/0x48, then refresh), 0x5e FUN_180282d60, 0x5f FUN_1801fba70,
  0x60 tree lookup at state+0x598 then FUN_1802835d0.
- `FUN_18025c370` (event 1): UI actions. 7 = hexdsp handshake (writes
  FUN_18022da10), 0x3e/0x40 mark function dirty, 0x49 comment edit
  (`strcmp`, `FUN_180251190`), 0x4c `callui(0x3d)`, 0x50 JumpExplored/
  JumpEnter, 0x51 refresh all functions, 0x88, 0x8a cross-reference jump
  (`callui(0x90/0x83)`), 0xab "Pseudocode-" named args, 0xaf xrefs to
  address, 0xb1 add "ea" arg.
- `FUN_180228650` (post-event visitor 3): on code 0xb, if state+0x588 bit
  0x10 is clear calls FUN_1802229b0(state,0), then FUN_1800603d0 and
  FUN_180060bc0 (refresh caches).

---

## 7. Config options registered at init

`register_cfgopts(&table, 27, FUN_180228870, state)` in the registration core;
table at 0x1802e47c0, records of 0x28 bytes `{name, id, flags, 0, 0}`:

```
 0 id=0x240 LOCTYPE_BGCOLOR          flags=0x8040002
 1 id=0x244 VARDECL_BGCOLOR          flags=0x8040002
 2 id=0x248 FUNCBODY_BGCOLOR         flags=0x8040002
 3 id=0x24c MARK_BGCOLOR             flags=0x8040002
 4 id=0x250 BLOCK_INDENT             flags=0x40002
 5 id=0x254 COMMENT_INDENT           flags=0x40002
 6 id=0x258 RIGHT_MARGIN             flags=0x40002
 7 id=0x284 MAX_NCOMMAS              flags=0x40002
 8 id=0x288 MAX_STRLIT_LENGTH        flags=0x40002
 9 id=0x25c HEXOPTIONS              flags=0x40002
10 id=0x280 DEFAULT_RADIX           flags=0x40002
11 id=0x28c MAX_FUNCSIZE            flags=0x40002
12 id=0x290 MAX_FUNC_ARGS           flags=0x40002
13 id=0x350 CMPFUNCS               flags=0x3040001
14 WARNINGS (nested table ptr)      flags=0x6
15 OPTIMIZATIONS (nested table)     flags=0x6
16 id=0x2f8 OPT_VALRNG_SWITCH_NCASES flags=0x4040002
17 id=0x2c8 PARSE_FMT_MODE          flags=0x1040002
18 id=0x2d4 PSEUDOCODE_DOCKPOS       flags=0x4040002
19 id=0x2c9 PSEUDOCODE_SYNCED        flags=0x3040003
20 id=0x2ca PSEUDOCODE_SYNC_XPOS     flags=0x3040003
21 id=0x2cb DISPLAY_WAIT_BOX         flags=0x3040003
22 id=0x2cc COLLAPSE_LVARS           flags=0x3040003
23 id=0x2cd GENERATE_EA_LABELS       flags=0x3040003
24 id=0x2ce AUTO_UNHIDE             flags=0x3040003
25 id=0x2cf GENERATE_EMPTY_LINES     flags=0x3040003
26 DISABLE_USERCALL (nested table)   flags=0x6
```

Entries 14, 15 and 26 store a pointer in the id field (0x180225250,
0x1802252e0, 0x180225370) - nested option groups.

---

## 8. Traps and hard exits observed

| code | site | meaning |
|---|---|---|
| 0xc7fb | gate FUN_180228fb0 | decompiler edition/feature not licensed |
| 0xcc9f | registration / deinit | register_cfgopts (un)registration failed |
| 0x226  | license dialog FUN_18022a9a0 | unknown product id (34-entry table) |
| 0 | FUN_1802229b0 | ABI/type-system validation failed |
| 0xc918 | config loader | "$ hexrays" blob too long for old format |
| 0xc919 | config loader | unknown blob version (< 'P') |
| 0xc9f1 | config loader | versioned field overrun |
| 0xcdcc | config loader | nested block overrun |
| 0xc83a, 0xcd9a..0xcda2 | hexdsp dispatcher | null required argument |
| qexit(1) | gate | processor/bitness mismatch path with plugin options |
| qexit(0) | state vtable[3] | "#error" file written for a failed decompilation |

All `interr` traps are `FUN_18024dda0(code)` followed by `swi(3)`; when a
debugger is attached only `swi(3)` is executed (the interr call is skipped).

---

## 9. Notes on earlier findings (context cross-check)

- F27 described the init chain as init -> FUN_180227f20 -> FUN_180227e60
  gate. In the fully analysed program 0x180227e60 is a thunk to
  FUN_180228fb0; the gate body and its behavior match F27/F330 (same
  support-expiry logic and edition feature check). The table at 0x1802e91e0
  is 2 entries + strings, so slot 1 (`FUN_1802286a0`) is part of the same
  interface table.
- F27 said the descriptor flags are 0x1: confirmed from the descriptor dump
  (0x10000000384).
- F383 (hexarm) cites `FUN_180226f80` as the state constructor and
  `UNK_1802e70c0` as its vtable. In hexx64, 0x180226f80 lies inside
  `FUN_180226df0` (the destructor), the constructor is `FUN_180226760`, and
  the state vtable is 0x1802e8180; 0x1802e70c0 is a string
  ("is_net_compound_statement_and_above_label..."). Addresses shift between
  modules of the shared code base, so this is a per-module difference, not a
  contradiction of the shared-source conclusion.
- F383's containers: confirmed as `eh vector constructor iterator`
  (FUN_1802be4d0 = MSVC `_eh_vector_constructor_iterator_`) with 8-byte
  elements, 0x16 and 4 elements, element dtor `clear_tinfo_t`; i.e. fixed
  tinfo_t arrays, not dynamic containers.

---

## 10. Evidence index (my workspace)

- `decomp/dll_0x180225560_180225560.c` - init
- `decomp2/dll_0x180227e60_180227e60.c` - gate (thunk -> FUN_180228fb0)
- `decomp2/dll_0x180227f20_180227f20.c` - registrar trampoline
- `decomp2/dll_0x1802294f0_1802294f0.c` - registration core
- `decomp2/dll_0x180226760_180226760.c` - state constructor
- `decomp2/dll_0x18022da10_18022da10.c` - hexdsp dispatcher
- `decomp3/dll_0x180226f80_180226df0.c` - state destructor
- `decomp3/dll_0x180228870_180228870.c` - cfgopt callback
- `decomp3/dll_0x18022a9a0_18022a9a0.c` - license dialog
- `decomp3/dll_0x180228540_180228540.c` - plugin options resolver
- `decomp4/dll_0x180227950_180227950.c` - state release
- `decomp4/dll_0x1802286e0_1802286e0.c` - failure handler
- `decomp4/dll_0x1802677c0_1802677c0.c`, `dll_0x180229da0_180229da0.c`,
  `dll_0x18022a0e0_18022a0e0.c`, `dll_0x18025c370_18025c370.c`,
  `dll_0x180228650_180228650.c` - event handlers
- `decomp4/dll_0x180274f20_180274f20.c` - hx view
- `decomp4/dll_0x180283dd0_180283dd0.c` - mv view
- `decomp5/dll_0x18029c310_18029c310.c`, `dll_0x1802229b0_1802229b0.c`,
  `dll_0x180228ab0_180228ab0.c`, `dll_0x180227e70_180227e70.c`,
  `dll_0x18022b8b0_18022b8b0.c`
- `decomp6/dll_0x18029ad90_18029ad90.c`, `dll_0x1802a3650_1802a3650.c`
