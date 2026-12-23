# rust.dll - function-level deep dive (core chain)

Worker: rust-deep. Input: `C:\Program Files\IDA Professional 9.3\plugins\rust.dll` (31,232 bytes,
PE32+ x86-64, image base 0x180000000, .text 0x1000-0x556f, .rdata 0x6000-0x85ff, .data 0x9000-0x98b7).
Method: one import into a private Ghidra 12.2 project (`C:\Users\palaa\code\zerg-work\rust-deep\proj`,
project `rustdeep`) with `-noanalysis`, then a single analysis pass on that same imported program and
selected-function decompilation with `DecompileSelected.java`. No files outside this worker's workspace
and this evidence file were touched. Decompiled text is kept in
`C:\Users\palaa\code\zerg-work\rust-deep\decomp-analyzed\dll_0x<addr>_<addr>.c`; raw no-analysis
outputs in `...\decomp\`; logs in `...\logs\`. Addresses are virtual addresses (image base included).

Note: `rust-plugin-struct.txt` does not exist in `ida-re/evidence`; the descriptor dump below was
produced for this file (PE export walk in `scripts/pe_plugin.py`).

## 1. PLUGIN descriptor @ 0x180009000

Single export `PLUGIN` (ordinal 0), data, RVA 0x9000. Raw qwords:

```
[ 0] 0x0000010100000384   version 0x384 (900), flags 0x101
[ 1] 0x0000000180001010   init = 0x180001010 (code, .text)
[ 2] 0x0                 term
[ 3] 0x0                 run
[ 4] 0x0                 (comment slot in the dbg/swift descriptor pattern)
[ 5] 0x0
[ 6] 0x00000001800064e0   -> "Rust language helper"
[ 7] 0x0
[ 8] 0x0000000180006810   -> 7 code pointers (0x180002d80, 0x180001740, 0x180001740,
                           0x180002ed0, 0x180001740, 0x180002ef0, 0x180002ef0)
                           followed by "Plugins/Rust"
[ 9] 0x0000000180006604   -> "rust"
[10] 0x0000000180006550   -> "$ rust"
[11] 0x00000001800067c0   -> {0x180006800 "strlits_done", -1, 4, 1, 0x41, 0, 0, 1}
[12] 0x1
[13] 0x100
```

Flags 0x101 = PLUGIN_MOD (0x1) | PLUGIN_MULTI (0x100): a modifying, multi-instance plugin whose `init`
returns a `plugmod_t*` object. Qwords [0..7] match the descriptor layout confirmed for swift/dbg
(init at +8, wanted_name at +0x30). Qwords [8..13] are IDA 9.x extension fields; only their pointed-to
content is asserted here, not field names. The .rdata option table at 0x1800063f0 (section 5) is
referenced from the code, and "Plugins/Rust" from the modmerge path.

## 2. init FUN_180001010 @ 0x180001010

```
puVar1 = qalloc_or_throw(0xd8);       // thunk 0x180004028 -> ida.dll!qalloc_or_throw
if (puVar1 == 0) return 0;            // unreachable in practice: allocator throws
return FUN_180001040(puVar1, ...);    // constructor, returns the object
```

Allocates the 0xd8-byte plugin object and hands it to the constructor. The allocation thunk is a
`jmp [IAT]` to `ida.dll!qalloc_or_throw`, so the only allocation-failure path is a C++ exception
(`bad_alloc`, MSVC EH via `__CxxFrameHandler4`), not a null return.

## 3. Constructor FUN_180001040 @ 0x180001040

Lays out the whole object (qword indices as in the decompilation):

```
+0x00  vptr = 0x180006540      -> {FUN_180002c90, FUN_180001650}
+0x08  get_ph()               // processor handle (thunk 0x1800040ca)
+0x10  get_ash()              // assembler handle (0x1800040d0)
+0x18  get_eah()              // extended-address handle (0x1800040d6)
+0x20 .. +0x60 = 0            // 9 zero qwords
+0x68  std::string demangler path (ptr / len / cap at +0x68/+0x70/+0x78)
+0x80  HMODULE librustdemangle.dll (0 until loaded)
+0x88  rust_demangle_callback proc pointer
+0x90  listener-1 vptr = 0x180006520 -> {FUN_180002660, FUN_1800015d0}
+0x98  0
+0xa0  owner back-pointer = this
+0xa8  listener-2 vptr = 0x180006530 -> {FUN_180002690, FUN_1800015d0}
+0xb0  0
+0xb8  owner back-pointer = this
+0xc0  address-size helper object (created later by FUN_1800021b0)
+0xc8  dword netnode flags (bit 0 = strlits_done)
+0xcc  dword ANALYSIS_OPTIONS config value; forced to 1 at the end of the ctor
+0xd0  dword address-size class 0x10/0x20/0x40 (initial 0x40)
+0xd4  byte  config-loaded flag (initial 0)
+0xd5  byte  enabled tri-state (initial 0xff = auto; 0 = off; 1 = on)
+0xd6  byte  demangler enabled (initial 0)
```

Then:
1. `FUN_180002260(this)` - read options/registry (section 5).
2. If the path string is empty, build `idadir(0) + "librustdemangle.dll"` with
   `qmakepath(0x1800091b0, 0x104, ...)` and copy it into the path string.
3. `FUN_180003d70(this+0x80, path, &err)` - load the demangler (section 6). On failure
   `FUN_180002d00("WARNING: %s\n", err)` -> `callui(0x18, 2, ...)`.
4. `hook_event_listener(3, this+0x90, this, 0)` and `hook_event_listener(0, this+0xa8, this, 0)`.
5. `+0xcc = 1`.
6. If `+0xd5 != 0`: `netnode_check("$ rust", 0, 0)`; `+0xc8 = netnode_altval(node, -1, 'A')`.
   (This is the same netnode value that FUN_180002930 writes and FUN_180002bb0 reloads.)
7. Frees the temporary path/error strings and returns `this`.

## 4. Object vtables and listener dispatch

- Main vtable 0x180006540 = {FUN_180002c90, FUN_180001650}.
- `FUN_180002c90(this, mode)` @ 0x180002c90: mode 0 -> `FUN_180001830` (options dialog);
  mode 1 -> `FUN_180002930` (do the strlit work, returns 1); other modes return 0.
- `FUN_180001650(this, flags)` @ 0x180001650: destructor. Restores vptrs, `FUN_180003ff0(this+0x80)`
  (FreeLibrary), `clr_module_data(DAT_1800091a0)`, destroys the +0xc0 helper through its vtable+0x20,
  `remove_event_listener` for both listeners, frees the path string, sets base vtable 0x180006510 and
  `qfree(this)` when flags bit 0 and not bit 2 (bit 2 -> `_guard_check_icall` instead).
- Listener-1 invoke `FUN_180002660(listener, event)` @ 0x180002660: `owner = listener[0x10]`; when
  `owner->+0xd5 != 0` and `event == 3` and `(owner->+0xc8 & 1) == 0` -> `FUN_180002930(owner)`.
- Listener-2 invoke `FUN_180002690(listener, event, va)` @ 0x180002690:
  - event 0x5e: `FUN_180002db0(*va)` - register modmerge handlers for "Plugins/Rust".
  - events 2/4/5: `+0xd0 = FUN_180002170()` (recompute address-size class) and `FUN_1800021b0(this)`.
  - event 0x3e (demangle): section 7.
  - event 0x56: `FUN_180002bb0(this)` - reload `+0xc8` from netnode "$ rust" altval(-1, 'A').
  All other events return 0.

## 5. Config loader FUN_180002260 @ 0x180002260

Runs once (`if (+0xd4 == 0)`):

1. `read_config2("rust", 1, &table_0x1800063f0, 4, 0, 0, 0, this)`.
   The table has four 0x28-byte cfgopt entries:
   `{name, field offset, flags}` =
   `{"ENABLE_RUST", 0xd5, 0x01040002}`, `{"ANALYSIS_OPTIONS", 0xcc, 0x08040002}`,
   `{"DEMANGLER_ENABLED", 0xd6, 0x03040003}`, `{"DEMANGLER_PATH", 0x68, 0x03040001}`
   (third qword low byte 2 = int, 3 = bool, 1 = string; exact bitfield meaning not asserted).
2. `reg_str_get(this+0x68, "RustDemanglerPath", 0)` - registry path override.
3. `get_plugin_options("rust")` returns the plugin option string; it is split on ':' into
   std::strings. Each token is compared to "on" (-> `+0xd5 = 1`) and "off" (-> `+0xd5 = 0`).
   Any other token is a trap path: `FUN_1800020a0("rust: invalid command line option \"%s\"", tok)`
   = `verror(...)` followed by `swi(3)` (int3 / debug break).
4. `+0xd4 = 1`. If `+0xd5 == 0xff` (auto): `FUN_180001e70()` detection; result stored in +0xd5;
   if true, message "RUST: the input file probably contains Rust code".
5. If `+0xd5 != 0`: message "RUST: plugin has been enabled".
   Messages go through FUN_180002620 = `callui(0x18, 0x17, fmt, args)`.

Detection FUN_180001e70 @ 0x180001e70: true if `get_name_ea(BADADDR, "rust_begin_unwind")` is not
BADADDR, or if `bin_search` finds the 6-byte pattern "rustc-" in any of the segments named
"__const", ".rodata", ".rdata" (the same three names scanned by FUN_180002930).

## 6. Demangler loader

- `FUN_180003d70(this+0x80, path, &err)` @ 0x180003d70: if `+0x80 != 0` return 1; else
  `LoadLibraryA(path)` -> `+0x80`; `GetProcAddress(..., "rust_demangle_callback")` -> `+0x88`.
  On load failure: formats `"Failed to load library %s: %s"` (winerr(GetLastError())) into `err`.
  On missing export: `FreeLibrary`, clears +0x80/+0x88, formats
  `"Could not find function rust_demangle_callback in %s"`.
- `FUN_180003ff0(this+0x80)` @ 0x180003ff0: `FreeLibrary` + clear both fields.
- `FUN_180002130` @ 0x180002130: returns `idadir(0) + "librustdemangle.dll"` in global buffer
  0x1800091b0 (shared with the ctor default path).
- `FUN_180003f30(&str, fmt, ...)` @ 0x180003f30: two-pass `qvsnprintf` into a std::string.
- `FUN_180002d00(fmt, ...)` @ 0x180002d00: `callui(0x18, 2, fmt, args)` (warning UI).

## 7. Demangle event path (event 0x3e)

`FUN_180002690` case 0x3e:
- Requires `+0xd6 != 0` and `+0x80 != 0`.
- va layout: `va[0] = int *changed`, `va[1] = qstring *out`, `va[2] = const char *name`,
  `va[4] int == 2` (argument kind check).
- Rejects null/empty names.
- If name starts with `"__"`, advances one byte (keeps one leading '_').
- `strlen`, then walks back over trailing digits; if the byte before them is '_', it is dropped
  too. Copies `name[0 .. cut)` into a temporary std::string.
- `FUN_180003e50(this+0x80, out, prefix)` @ 0x180003e50: if `+0x88 == 0` returns empty string;
  otherwise calls `rust_demangle_callback(prefix, 0, FUN_180003fd0, &tmp)`; nonzero result ->
  demangled string, else empty.
  Callback `FUN_180003fd0(data, size, &tmp)` @ 0x180003fd0 appends via FUN_180001750
  (std::string grow + memmove).
- `FUN_180001510(va[1], out)` moves the result into the output qstring
  (frees the old buffer via qfree).
- If the result is non-empty: `*changed = 1`; return 1.
- Else if original name starts with '_' and `(name[1] + 0xae) & 0xf7 == 0` (legacy Rust marker
  heuristic): calls FUN_180002910. That function is a no-op stub (bytes at 0x180002910:
  `mov [rsp+10h],rdx; xor eax,eax; mov [rsp+18h],r8; mov [rsp+20h],r9; ret`) - the intended
  "RUST: demangling failed for potentially valid symbol" message is never displayed.
- Return 0 otherwise.

## 8. Event 0x5e: modmerge handler registration FUN_180002db0 @ 0x180002db0

Builds std::string "Plugins/Rust" (12 chars + NUL), copies it into a heap buffer, and calls
`create_std_modmerge_handlers(&desc, DAT_1800091a0, &PTR_PTR_180009040, 0, 0)` where the stack
descriptor holds `{arg0, path_ptr, path_len, path_cap, -1, -2, 2}` and `DAT_1800091a0` is the
zero-initialized module-data slot in .data. The 7 code pointers in the descriptor's qword [8]
(0x180006810) are the handler table consumed here. This is the database-merge integration of the
"$ rust" netnode (merge path "Plugins/Rust").

## 9. Core work: FUN_180002930 @ 0x180002930 (vtable mode 1 / first file-open)

1. `+0xc8 |= 1`; `netnode_check("$ rust", 0, 1)`; `netnode_supset(node, -1, &(+0xc8), 8, 'A')`
   (persists the flags dword).
2. `+0xd0 = addr_class(getinf(3))` (see FUN_180002170 @ 0x180002170): `(v & 6) == 0 -> 0x10`,
   `== 2 -> 0x20`, else `0x40` (16/32/64-bit address size; getinf(3) is the database flags field,
   consistent with LFLG_PC_FLAT/LFLG_64BIT, not asserted as the exact INF_ constant).
3. `FUN_1800021b0(this)`: reads int32 at `[get_ph() + 4]` (processor id). 0 -> helper
   FUN_1800030a0, 0xd -> FUN_180003aa0, 0x48 -> FUN_180003870; stores it at +0xc0 and calls its
   vtable[0]. Unknown id leaves +0xc0 = 0 and returns.
4. Wait-box message "Creating Rust-specific string literals" (`callui(0x18, 9, ...)`).
5. For each segment (`get_segm_qty`/`getnseg`), `get_segm_name`; if the name ends with
   "__const", ".rodata" or ".rdata" (table 0x1800063c0 = {0x1800063d8, 0x1800063e0, 0x1800063e8}):
   walk from seg start to seg end:
   - `callui(0x1b)` checks user cancel (stops the address scan of that segment).
   - `get_max_strlit_length(ea, 0, 7)`; if <= `+0xd0 >> 3` (2/4/8): skip via
     `next_that(ea, end, FUN_1800020d0, 0)`.
   - else find `next_that(ea, ea+len, pred, 0)`, span = target-ea (or len when target == -1),
     `consumed = FUN_180001ab0(this, ea, span)`, advance ea += consumed.
   - predicate FUN_1800020d0 @ 0x1800020d0 returns `(arg >> 12) & 1`.
6. `callui(0x18, 10, 0)` closes the wait box.

Candidate converter FUN_180001ab0 @ 0x180001ab0 (span-aware string-literal creation):
- Iterates xrefs to the candidate address (`xrefblk_t_first_to(&xb, ea, 2)` / `_next_to`).
- Code refs (`get_flags_ex(from,4) & 0x600 == 0x600`) are resolved through the +0xc0 helper's
  `vtable+8` method; data refs (`& 0x600 == 0x400`) read the operand value: `get_dword(ea+4)` when
  `+0xd0 == 0x20`, else `get_qword(ea+8)`.
- All references must agree on one referenced length `uVar7` (0 and mismatches abort), and it must
  fit the span; then if `(count > 1 || span - len >= 3)`: adjust a preceding tail item
  (`prev_not_tail`, `del_items`/`create_strlit`), `del_items(ea, 0, len)`, `create_strlit(ea, len)`.
- For every collected data xref source: if it has a data-type flag and its item size differs from
  `+0xd0 >> 3`, `create_data(src, 0x20000800 or 0x30000800, size)` (0x30000800 unless +0xd0 == 0x20).
- Returns the chosen length (or the original span when nothing was converted); always frees its
  vector. Uses stack-cookie check `__security_check_cookie` (0x1800041d0).

## 10. Options dialog: FUN_180001830 @ 0x180001830 (vtable mode 0)

- `enabled = (+0xd6 != 0)`; copies the path string into a 0x104 buffer.
- `FUN_1800017f0("Rust Options\n%/...", FUN_1800020e0, &enabled, buf)` @ 0x1800017f0 is
  `callui(0x1e, format, args)` (ask-form dialog).
  The format embeds `#~D~emangling enabled:C>>` and `#Rust demangler:f2:0:50::>`.
- Callback FUN_1800020e0 @ 0x1800020e0: on field 1, reads the checkbox value and enables/disables
  field 2 (the path edit box) accordingly.
- Loop while the dialog is accepted and the path changed: unload old library (FUN_180003ff0),
  `FUN_180003d70(+0x80, newpath, &err)`; on success store the path string and break; on failure
  warn (`callui(0x18, 2, "WARNING: %s\n")`) and reopen the dialog.
- Finally `+0xd6 = enabled & 1` and `reg_str_set("RustDemanglerPath", 0, path)`; returns 1.

## 11. Netnode flags helper FUN_180002bb0 @ 0x180002bb0

`netnode_check("$ rust", 0, 0)` then `+0xc8 = netnode_altval(node, -1, 'A')`. The constructor does
the same read only when the plugin is enabled; FUN_180002930 writes the value with
`netnode_supset(...)` after setting bit 0. Descriptor qword [11] (0x1800067c0) is the static
descriptor of this option: `{"strlits_done", -1, 4, 1, 0x41, 0, 0, 1}`.

## 12. Trap / failure paths (summary)

- Invalid "rust" plugin option token: `verror` + `swi(3)` (int3) in FUN_180002260 via
  FUN_1800020a0 @ 0x1800020a0 - the only hard trap.
- Allocation failure: `qalloc_or_throw` raises a C++ exception (0x180004028 thunk); init's null
  check is effectively dead.
- Demangler library missing/bad: non-fatal warning; +0x80 stays 0 and the demangle event no-ops.
- Demangling failure: silently returns empty; the "potentially valid symbol" warning is a no-op
  stub (FUN_180002910).
- Netnode open failure: return value of netnode_check is ignored by both readers.
- Long-running segment scan: cancellable through `callui(0x1b)`.
- Destructor free path honours flags bit 2 by calling `_guard_check_icall` instead of `qfree`.

## 13. Function index

| addr | function | role |
|------|----------|------|
| 0x180001010 | init | allocate 0xd8 object, call ctor |
| 0x180001040 | ctor | object layout, config, demangler load, hooks, netnode read |
| 0x180001650 | dtor | vtable reset, unload, unhook, free |
| 0x180002c90 | vtable[0] | mode dispatch: 0 options, 1 run |
| 0x180001830 | options dialog | "Rust Options" form, reload demangler, save registry |
| 0x1800017f0 | dialog show | callui(0x1e, fmt, args) |
| 0x1800020e0 | dialog callback | enable path field when checkbox set |
| 0x180002260 | config loader | read_config2, RustDemanglerPath, option tokens, auto-detect |
| 0x180001e70 | detection | "rust_begin_unwind" symbol or "rustc-" in 3 segments |
| 0x180003d70 | demangler loader | LoadLibraryA + GetProcAddress(rust_demangle_callback) |
| 0x180003ff0 | demangler unload | FreeLibrary + clear |
| 0x180002130 | default path | idadir + librustdemangle.dll |
| 0x180003f30 | error string | qvsnprintf into std::string |
| 0x180002d00 | warning UI | callui(0x18, 2, fmt, args) |
| 0x180002620 | info UI | callui(0x18, 0x17, fmt, args) |
| 0x180002cc0 | wait box | callui(0x18, 9, fmt, args) |
| 0x180002660 | listener-1 invoke | event 3 -> strlit pass once |
| 0x180002690 | listener-2 invoke | events 2/4/5, 0x3e, 0x56, 0x5e |
| 0x180002db0 | modmerge | create_std_modmerge_handlers for "Plugins/Rust" |
| 0x180003e50 | demangle wrapper | call rust_demangle_callback |
| 0x180003fd0 | demangle callback | append chunk to std::string |
| 0x180001750 | string append | grow + memmove |
| 0x180001510 | string move | free old, take new buffer |
| 0x180001a20 | string assign | copy N bytes + NUL |
| 0x180002930 | strlit scan | segment walk, wait box, netnode write |
| 0x180001ab0 | candidate convert | xref convergence -> create_strlit/create_data |
| 0x1800020d0 | scan predicate | bit 12 of argument |
| 0x180002bb0 | netnode reload | altval(-1,'A') into +0xc8 |
| 0x1800021b0 | helper factory | processor-id switch, +0xc0 object |
| 0x180002170 | address class | getinf(3) & 6 -> 0x10/0x20/0x40 |
| 0x1800020a0 | option trap | verror + int3 |
| 0x180002910 | no-op stub | intended demangle-failure message is dead |

[done] rust.dll deep dive written to ida-re/evidence/rust-deep-findings.md: PLUGIN @0x180009000 (v900, flags 0x101), init 0x180001010 -> 0xd8 object ctor 0x180001040, plus 20+ chained functions (config loader 0x180002260, event dispatchers 0x180002660/0x180002690, demangler load 0x180003d70, demangle wrapper 0x180003e50, strlit scan 0x180002930, converter 0x180001ab0, options dialog 0x180001830, dtor 0x180001650) with offsets, callees and trap paths.
