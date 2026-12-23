# dalvik_user.dll - function-level deep dive of the core chain

Worker @dalvik-deep. Scope: `C:\Program Files\IDA Professional 9.3\plugins\dalvik_user.dll`
(389,120 bytes, ImageBase `0x180000000`) - the Dalvik/Android debugger backend and DEX
metadata consumer. The descriptor/init level was already documented in F117
(`dalvik-plugin-findings.md`); this file goes inside the functional chain:
**init -> constructor -> DEX metadata parsing -> address/source-item resolution -> JDWP
register tracking**.

## Provenance / method

- Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\dalvik-deep\dalvik-deep-project`
  (one import with `-noanalysis`, then one analysis pass, 8 GB heap).
- Decompiler: `C:\Users\palaa\code\ida-re\tools\ghidra-scripts\DecompileSelected.java`
  (outputs in `C:\Users\palaa\code\zerg-work\dalvik-deep\decomp\`).
- Supplemental private script `zerg-work\dalvik-deep\scripts\Inspect.java` (string/xref/vtable/
  callee listing only; no modification of the program).
- The shared projects `ida-re\ghidra-dll-project` and `ida-re\ghidra-project`, the report and
  the swarm board were not touched.

## 0. Object graph (verified)

`PLUGIN` descriptor @ `0x18005E000`, init @ `0x1800010B0`. The descriptor's packed first
qword is `0x13000000384` = version `0x384` (900), flags `0x130` (per the F120 correction).
`init` allocates one **0x640-byte `dbg_plugmod_t`** and builds four sub-objects inside it:

| address (offset in plugmod) | object | vtable/table |
|---|---|---|
| `plugmod+0x000` | plugmod object | vtable `0x18004BC88` |
| `plugmod+0x068` | debugger-event listener object | vtable `0x18004BCC0` |
| `plugmod+0x078` | `dbg_t` interface, published to the global `dbg` pointer | (fields, no vtable) |
| `plugmod+0x0E0` | `debugger_t` (the real backend), constructed by `FUN_18000a740` | vtable `0x18004B270` (76 entries) |
| `plugmod+0x628` | notification-listener block | `0x18004AFE0` = `{0x180006230, 0x180003F00, "remote ..."}` |
| `plugmod+0x638` | self pointer | - |

`FUN_1800047F0` (plugmod vtable slot 2, called at `+0x10`) simply `return param_1 + 0xE0;`
- that is how the event dispatcher obtains the `debugger_t`. `FUN_1800047B0` is the
singleton accessor: `get_module_data(0x18005E220)` then virtual `+0x10`, i.e. the same
`debugger_t`; it traps with `interr(0xD0D)` / `swi(3)` if the plugin is not initialized.

## 1. Init `FUN_1800010B0` @ `0x1800010B0` (1,076 bytes)

Callees: `qalloc_or_throw`, `get_ph`, `get_ash`, `get_eah`, `FUN_18000a740`,
`set_module_data`, `netnode_inited`, `netnode_check`, `netnode_qsupstr`, `netnode_supval`,
`hook_event_listener`, `get_dbctx_id`, `FUN_1800072A0`, `FUN_180005120`, `qfree`.

Behaviour and structure offsets (plugmod base):

- `+0x00` vtable `0x18004BC88`; `+0x08` `ph`; `+0x10` `ash`; `+0x18` `eah`.
- `+0x78` = `0x1F` (register/bit width word), `+0x80` = `"dalvik"`, `+0x88` = `0xF`,
  `+0x90` = `"dalvik"`, `+0x98` = flags word `0x23FA00605C73`, `+0xA0` =
  `"General registers"`, `+0xA8` = 1, `+0xB0` = register-class data, `+0xB8` =
  `0x100000000001`, `+0xC0` = pointer to `self+0xD1`, `+0xC8` = `0x3F0000`, `+0xD1` = 0.
- `+0x68` = vtable `0x18004BCC0`; `+0xE0` = `FUN_18000a740(&plugmod[0x1C])`;
  `+0x628` = `0x18004AFE0`; `+0x630` = 0; `+0x638` = self.
- `set_module_data(0x18005E220, plugmod)` - `0x18005E220` is the module-data key read by
  `FUN_1800047B0`.
- Only when `*(int *)(ph + 4)` is `0x3C` (DEX) or `-1`: 15 saved super-values from table
  `0x18004AC20` are restored into netnode `"$ dalvik debugger "` via
  `netnode_qsupstr`/`netnode_supval` (entry stride 5 qwords; tag `0x53`; a stored short
  `!= 0,1,2` is clamped to 1), flags `|= 0x80000000000` at `+0x98`, then
  `hook_event_listener(1, &plugmod[0xC5], plugmod, 0)` (notification events) and
  `hook_event_listener(8, &plugmod[0xD], plugmod, 0)` (debugger events), and
  `*dbg_exref = plugmod + 0xF` publishes the `dbg_t` at `+0x78`. Otherwise the object is
  destroyed through vtable slot 1 and NULL is returned.
- No trap in init itself; `qalloc_or_throw` can throw on OOM.

## 2. Constructor `FUN_18000A740` @ `0x18000A740` (1,150 bytes)

Called by init on `debugger_t` at `plugmod+0xE0`. Callees: `FUN_18003C010` (base ctor),
`qmutex_create`, `FUN_180046380` (0-init alloc), `FUN_180039720`,
`FUN_18000AE20`, `qgetenv`, `FUN_1800043A0`, `qvector_reserve`, `FUN_1800196B0`,
`FUN_18003F5D0`, `qfree`.

Behaviour and offsets (debugger_t base):

- `*this = 0x18004B270` (vtable), after `FUN_18003C010(this)` runs the base constructor.
- `+0x2D0` = `qmutex_create()` (`[0x5A]`); `+0x348` = 0x28-byte self-linked list head
  (`[0x69]`, allocated by `FUN_180046380(0x28)` plus a 0x10-byte link node).
- `FUN_180039720(this + 0x2B8)` initializes the **type-info engine**; `+0x378` stores the
  pointer `this+0x2B8` (`[0x6F]`).
- `FUN_18000AE20(this + 0x368, this)` initializes the **dex_info container** (section 3);
  `+0x380` stores the pointer to the DEX metadata cache at `+0x460` (`[0x70]`).
- DEX metadata cache at `+0x460`: `[0x8C] = -1`, byte `+0x46C = 0`, rest zero (opened later
  by `FUN_180021180`).
- `+0x4B0` = tree node; `+0x4F0` byte = 0 (DEX-info-loaded flag); `+0x4F8` = JDWP host
  qstring (default `"localhost"` from `qgetenv("JDWP_HOST")` when set, else literal),
  `+0x500` length, `+0x508` capacity; `+0x510` = 0 (port); `+0x518` = 100; `+0x528` = -1.
- Register tables: vector at `+0x1F8` (0x20-byte entries; data `[0x3F]`, count `[0x40]`,
  capacity `[0x41]`) and vector at `+0x210` (0x18-byte entries; data `[0x42]`, count
  `[0x43]`, capacity `[0x44]`). The ctor appends one class entry named `"IP"` (string
  `0x18004ABF4`) and one register descriptor `{name="IP", type=0x13, flags=0x201}`, then
  `FUN_1800196B0(this+0x1F8, &"General registers", 1)` registers the class
  `"General registers"` with one register.
- `FUN_18003F5D0(this, "dalvik")` sets the interface name.
- No explicit trap; `qalloc_or_throw`/`FUN_180046380` failures are the only abort paths
  (the 0x28/0x10 allocations are NULL-checked).

## 3. `dex_info_t` constructor `FUN_18000AE20` @ `0x18000AE20` (554 bytes)

Called from the ctor with `&debugger_t[0x368]`. It zeroes the block and allocates ten
**intrusive-container sentinel blocks** with `FUN_180046380`; each block is self-linked
(`[0] = [8] = [0x10] = self`, `short [0x18] = 0x0101`) - IDA's qtree/qlist header pattern.
It also creates the container mutex.

Offsets relative to `dex_info` (`= debugger_t+0x368`):

| dex_info offset | absolute | content |
|---|---|---|
| `+0x00` | `+0x368` | owner `debugger_t*` |
| `+0x08` | `+0x370` | `qmutex_create()` - locked by all lookups |
| `+0x20` | `+0x388` | `0x11` default capacity |
| `+0x40` | `+0x3A8` | sentinel block, 0x40 bytes |
| `+0x50` | `+0x3B8` | sentinel block, 0x30 bytes |
| `+0x78` | `+0x3E0` | sentinel block, 0x38 bytes - **B-tree root** used by `FUN_1800141C0` |
| `+0x88` | `+0x3F0` | sentinel block, 0x30 bytes |
| `+0x98` | `+0x400` | sentinel block, 0x30 bytes |
| `+0xA8` | `+0x410` | sentinel block, 0x50 bytes |
| `+0xB8` | `+0x420` | sentinel block, 0x40 bytes |
| `+0xC8` | `+0x430` | sentinel block, 0x48 bytes |
| `+0xD8` | `+0x440` | sentinel block, 0x48 bytes |
| `+0xE8` | `+0x450` | sentinel block, 0x48 bytes |

Note `debugger_t+0x388` is later reused as the Android **SDK version** int and `+0x38C` as
the **ART flag** (section 8); the attach path overwrites the default capacity field.

## 4. DEX metadata cache

### `FUN_180021180` @ `0x180021180` (1,031 bytes) - open/validate `$ dex_*` netnodes

Callees: `netnode_check`, `netnode_exist`, `FUN_180020A00`, `FUN_18000D660`,
`FUN_180021880`, `qvector_reserve`, `memmove`, `qfree`, `interr`.

`param_1` = cache at `debugger_t+0x460`:

| cache offset | content |
|---|---|
| `+0x00` | `$ dex_meta` netnode |
| `+0x08` | DEX version dword |
| `+0x0C` | "optimized" flag byte/dword |
| `+0x10` | vector of DEX section offsets |
| `+0x18` | section count |
| `+0x20` | capacity |
| `+0x28` | `$ dex_cmn` netnode |
| `+0x30` | vector of `$ dex_var` netnodes |
| `+0x38` | var-netnode count |
| `+0x48` | initialized byte |
| `+0x49` | "checked" byte |

First call (`+0x48 == 0`): opens `"$ dex_meta"` with `netnode_check(..., create=0)`, requires
it to exist, calls `FUN_180020A00` to parse it; if the section count is 0 it executes
`interr(0x4E8A)` or `swi(3)` (int3) when no debugger is present. Then opens `"$ dex_cmn"`,
and loops 1..count building `"$ dex_var%u"` (format `"%u"` at `0x18004D76C`), pushing each
netnode handle into the `+0x30` vector; the loop stops at the first missing `$ dex_varN`.

Second call (`+0x48 != 0`): if `+0x49` is already set -> `interr(0x4E89)` / `swi(3)` trap;
otherwise re-opens the three netnode families with `create=1` and sets `+0x49 = 1`.

### `FUN_180020A00` @ `0x180020A00` (404 bytes) - parse `$ dex_meta`

Callees: `netnode_hashval`, `netnode_qgetblob`, `unpack_dw`, `unpack_dq`,
`qvector_reserve`, `qfree`.

- `netnode_hashval(meta, "dex_version", cache+0x08, 4, tag 0x48)` - 4-byte DEX version.
- `netnode_hashval(meta, "optimized", &tmp, 4, 0x48)` - boolean at `+0x0C`.
- `netnode_qgetblob(meta, &blob, index 1, 0, 1)` - the DEX section table:
  first `unpack_dw` = section count, then that many `unpack_dq` deltas accumulated into
  the `+0x10` vector of absolute section offsets (count stored at `+0x18`).

## 5. DEX class/method lookup

### `FUN_1800138B0` @ `0x1800138B0` (294 bytes)

Callees: `netnode_supval`, `FUN_18001F800`, `FUN_180021980`, `memset`,
`__security_check_cookie`, `interr`.

- `dex_info+0x18` holds the metadata cache pointer (`0x460`).
- `netnode_supval(cache->cmn_netnode (+0x28), method_id, buf4, 4)`: method super-value.
- `FUN_18001F800(cache, method_id)` = upper-bound search over the sorted `$ dex_var`
  netnode-id vector (`cache+0x30` data, `cache+0x38` count) -> 1-based DEX var index.
- `netnode_supval(var_netnode[index-1], buf4[0], buf200, 200)`: 200-byte class blob.
- `FUN_180021980(out, var_netnode[index-1], ...)`: reads the class record as a string.
- If the index is out of range: `interr(0x4E90)` or `swi(3)`.

### `FUN_180021980` @ `0x180021980` (328 bytes) - netnode super-value -> qstring

Callees: `netnode_supval`, `netnode_qgetblob`, `qvector_reserve`, `memmove`, `qfree`,
`__security_check_cookie`. If the super-value is 9 bytes and starts with `0x00`, the
remaining 8 bytes are a netnode id whose blob is fetched with `netnode_qgetblob` (flag
`0x400` in the output metadata); otherwise the value is copied as a NUL-terminated string
(length-1 bytes) into the qstring. Used to read DEX class descriptors.

### `FUN_18001F800` @ `0x18001F800` (36 bytes)

Linear scan of the sorted vector at `param_1+0x10` (count `+0x18`) counting elements
`<= param_2`; returns the 1-based index. Maps a method id to its `$ dex_varN` netnode.

## 6. Address -> method/source-item resolution

### `FUN_18000F160` @ `0x18000F160` (148 bytes) - find method entry by EA

Callees: `qmutex_lock`, `FUN_180014360`, `qmutex_unlock`. Locks `dex_info+0x08`, searches
the tree for the EA, and fills out `{byte found, entry*, entry[1], entry[0x2A] qword =
0x150, entry[0x0C] qword = 0x60}` with the bytecode index
`((EA - entry[0x150]) >> 1) + entry[0x60]` - i.e. **EA is converted to a DEX code-unit
index** (2-byte code units), the bytecode-address mapping.

### `FUN_1800141C0` @ `0x1800141C0` (414 bytes) - tree lookup/insert of method entries

Callees: `FUN_180016390`, `FUN_180009F10`. Classic intrusive red-black tree search keyed
by `(param_2, param_3)`; node layout: `+0x19` leaf/colour byte, `[4]` = key1, `[5]` = key2,
`[6]` = int entry index. On hit returns `index * 0x188 + dex_info[0x0C]` (the 0x188-byte
DEX method records), otherwise inserts via `FUN_180009F10` and writes `+0x30 = -1`.

### `FUN_18001FD80` @ `0x18001FD80` (363 bytes) - resolve EA to source item

Callees: `get_func`, `FUN_18000F160`, `qmutex_lock`, `FUN_1800141C0`, `qmutex_unlock`,
`FUN_1800043A0`, `__security_check_cookie`. Gets the function start for an EA, finds the
method entry, then copies string fields of the 0x188-byte record into the caller's
structure: `+8` (method name), `+0x10/+0x18` qstring, `+0x28/+0x30` qstring,
`+0x40/+0x48` qstring, and the int at `+0x58` (class index). No trap (returns false).

### `FUN_18001F3D0` @ `0x18001F3D0` (768 bytes) - `find_source_items(ea, size, level)`

Callees: `FUN_1800047B0`, `FUN_18001FD80`, `FUN_180011D80`, `FUN_18001DDD0`,
`qalloc_or_throw`, `FUN_180046380`, `memcpy`, `qfree`, `FUN_180005120`, `interr`.

- `level == 2` (module/source module): resolves the EA with `FUN_18001FD80`, allocates a
  **0x78-byte source-item object** with vtable `0x18004E458`, copies three qstrings
  (offsets `+0x28`, `+0x40`, `+0x58` in the object) and a dword.
- `level == 3` (source file): `FUN_180011D80` maps EA -> file record, then
  `FUN_18001DDD0` builds the 0x30-byte item.
- `level` 4/6 return empty; any other level -> `interr(0x470)` / `swi(3)`.

### `FUN_180020DE0` @ `0x180020DE0` (915 bytes) - `dex_source_file_t::read_file`

Callees: virtual `param_1[+0x10]` (file name), `strlen`, `memmove`, `callui(0x461)`
(path resolution), `qfileexist`, `fopenRT`, `callui(0x70)`, `qgetline`, `replace_tabs`,
`qvector_reserve`, `qfclose`, `get_errdesc`, `FUN_1800043A0`, `FUN_1800072A0`.

Clears the cached line vector, resolves the file name through the UI, opens it, and reads
all lines into **0x20-byte records**: `+0x00` text pointer, `+0x08` length, `+0x10`
capacity, `+0x18` byte flag (1), `+0x1C` int `-1` (line index placeholder). Tabs are
expanded via `replace_tabs`. Errors are formatted into the caller's qstring:
`"source file not found: %s"`, or the OS error text from `get_errdesc`. Returns 1/0.

## 7. Register tracking (IDC API -> JDWP)

### IDC registration (`FUN_1800052E0` @ `0x1800052E0`, 413 bytes)

On successful attach it registers five IDC functions from table `0x18004B4F0`
(stride 5 qwords = 0x28: `{name, fn, argloc, 0, 0}`):

| IDC name | function | argloc |
|---|---|---|
| `dalvik_get_local` | `0x180005230` | `0x18004AF74` |
| `dalvik_get_instance_fld` | `0x1800051E0` | `0x18004AF78` |
| `dalvik_get_array_size` | `0x1800051A0` | `0x18004AF7C` |
| `dalvik_get_array_elem` | `0x180005160` | `0x18004AF80` |
| `dalvik_get_local_typed` | `0x180005280` | `0x18004AF84` |

The wrappers (`0x180005160`-`0x180005280`) all fetch the singleton with `FUN_18000F500`
(which returns the function-pointer block `0x18004BE70`) and tail-dispatch through it:
`+0x08` get_local, `+0x10` get_instance_fld, `+0x18` get_array_size, `+0x20` array_elem,
`+0x30` get_local_typed. Block `0x18004BE70` = `{2, 0x180007B80, 0x180007B90,
0x180007E70, 0x180008020, 0x180008170, 0x180007710, "Unknown exc..."}`.
`dalvik_get_local` is a thin wrapper over `get_local_typed` with a NULL target type.

### `FUN_180007710` @ `0x180007710` (1,125 bytes) - `dalvik_get_local_typed` core

Callees: `FUN_1800047B0`, `FUN_1800124E0` (thread lookup), `FUN_180030D40` (method type
parse), `FUN_1800141C0`, `get_func`, `find_regvar`, `FUN_18001AA80`, `FUN_180014A80`,
`strcmp`, `strchr`, `qvector_reserve`, `FUN_1800043A0`, `qfree`, `FUN_180005120`,
`__security_check_cookie`.

1. `ctx = dalvik_singleton()`; `thread = FUN_1800124E0(ctx, ctx->current_tid (+0x520))`.
2. `FUN_180030D40(&ctx->type_engine (+0x2B8), &parsed, thread[1])` parses the current
   method's type; `parsed+0x10/+0x18/+0x20` = name ptr, id, object/class key.
3. Locks `ctx+0x370`, `FUN_1800141C0(ctx+0x368, name, id)` -> 0x188-byte DEX method record;
   if flag byte `record+0xA8 & 2` is set, `code_ea = record[0x150] - 2*record[0x60]`
   (bytecode address reconstruction), else `-1`; then `get_func(code_ea)`.
4. `find_regvar(func, start, end)` - if the user defined a register variable, its name
   replaces the requested one.
5. Iterates the **local-variable vector at record+0x90** (`data`, `count`, stride 0xF
   qwords = 0x78). Record fields used: `+0x00` start EA, `+0x08/+0x10` name,
   `+0x20/+0x28` type signature, `+0x38/+0x40` generic signature, `+0x50` span,
   `+0x54` int, `+0x60` value, `+0x68` value, `+0x70` tag byte.
6. If the current EA is inside `[start, start+span)`: type fallback logic - empty type
   logs `"The type of variable '%s' is unknown, fallback to 'int'"` and uses default
   `"I"` (`0x18004D4EC`); a target type not in `"[BCLFDIJSVZstglc"` logs
   `"Wrong target type '%s' specified"`. Then `FUN_18001AA80` reads the value over JDWP
   and `FUN_180014A80` formats it into the result string (on failure `"%s\n"` is logged).
7. Stack canary `DAT_18005E100` is checked. No `interr`, but the `FUN_1800047B0` and
   `FUN_1800124E0` callees trap (below).

### `FUN_18001AA80` @ `0x18001AA80` (504 bytes) - `update_var_slot` / JDWP value read

Callees: `FUN_1800124E0`, `FUN_180030D40`, `FUN_1800300D0`, `FUN_18003E990`, `qfree`.

- Re-resolves the thread record and the current method type, verifies that the parsed
  `[2]/[3]` keys match the requested `(name, id)` pair.
- Checks the value address range `[*rec, *rec + rec[10])` against the frame value; sets
  the valid byte `rec+0x58 = 1`, picks the target type tag (`rec+0x60`; explicit override or
  `rec[4]/[5]` signature), and with object-ID safety checks active
  (`DAT_18005E28C` and Android SDK `ctx+0x388 < 0x1C` or mode 2, ART flag `ctx+0x38C`)
  forces the tag to `'I'`, re-reads, and validates the object id (8-aligned, `> 0x100`,
  not `0xCCCCCCCC` on non-ART). A bad id restores the tag and logs
  `"dalvik_debmod_t::update_var_slot() bad object ID=0x%x"`.
- Finally calls `FUN_1800300D0(ctx+0x2B8, rec, thread[1], object_id)` - the JDWP
  value reader (1,112 bytes).

### `FUN_18001CAF0` @ `0x18001CAF0` (3,223 bytes) - `aloc_var_get_tinfo` (type inference)

Callees: `FUN_1800047B0`, `FUN_18001EAB0`, virtual `+0x18` (var name), `FUN_18001AA80`,
`FUN_18001BC30`, `FUN_18000D8F0` (thread/frame ids), `FUN_18001E9A0` (tag probe),
`FUN_1800300D0`, `FUN_18002CB40` / `FUN_18002FB40` / `FUN_18001F720` (object-class
resolution/cache), `FUN_18000B2A0`, `qvector_reserve`, `memset`, `FUN_1800043A0`,
`__security_check_cookie`.

- Reads the variable record at `((ctx_record)+8)->[6]`: `+0x58` valid byte, `+0x50/+0x54`
  thread/frame ids, `+0x00` value, `+0x20/+0x28` name qstring, `+0x70` "resolved" flag.
- If the value has no tag yet, probes JDWP tags in priority order
  `'c' (99), 'I' (0x49), 'J' (0x4A), 'S' (0x53), 'B' (0x42), 'D' (0x44), 'F' (0x46)`
  and finally object tags; each hit writes the tag and value into the record, stores a
  one-tag string in `record+0x20`, and calls `FUN_18001BC30` to publish the value.
- Object ids are resolved through the type cache `ctx+0x2B8` and the class-name cache
  `FUN_18001F720(ctx_type_cache+0x368, ...)`; unknown objects become `'L'`
  (`Ljava/lang/Object;`), integers become `'I'`.
- Global gate `DAT_18005E28C`: mode 1 refuses to guess when SDK `< 0x1C`, mode 2 always
  refuses. Stack canary. No explicit `interr`.

### `FUN_18001C540` @ `0x18001C540` (636 bytes) - `aloc_var_read_value`

Callees: `FUN_1800047B0`, `FUN_18001EAB0`, `FUN_180022EF0`, `FUN_18001AA80`,
`FUN_180020480`, `get_tinfo_property`, `FUN_180021F70`, `dstr_tinfo`, `clear_tinfo_t`,
`callui(0x1B)`, `qfree`.

Validates the record, reads the value with `FUN_18001AA80`, converts the returned
`jdwp_value_t` by tag: `'B'` byte, `'C'/'S'` 2 bytes, `'D'/'J'/'L'/'['/'c'/'g'/'l'/'s'/'t'`
8 bytes, `'F'/'I'` 4 bytes, `'Z'` bool; any other tag clears the tinfo and fails (returns 0).
It builds a `tinfo_t` from the variable signature (`FUN_180020480`, `FUN_180021F70`) and
notifies the UI (`callui(0x1B)`).

### `FUN_180007B90` @ `0x180007B90` (728 bytes) - `dalvik_get_instance_fld`

Callees: `FUN_1800047B0`, `FUN_18002CB40`, `FUN_180013730` (class tree), `strcmp`,
`FUN_180013C80` (field value), `FUN_180014A80`, `qfree`, canary. Validates the object id
(same safety rules as above), requires type tag `1` (class object), iterates class field
records (stride 0xE qwords = 0x70) matching the field name; fields: `+0x10/+0x18` name,
`+0x28/+0x30` signature, `+0x40/+0x48` generic, `+0x58` int, `+0x60/+0x68` value. No trap.

### `FUN_180008020` @ `0x180008020` (335 bytes) - `dalvik_get_array_elem`

Callees: `FUN_1800047B0`, `FUN_18002CB40`, `FUN_1800134C0` (array element read),
`FUN_180014A80`, `qfree`, canary. Requires type tag `3` (array) and a non-negative index;
reads and formats the element. No trap.

### `FUN_1800124E0` @ `0x1800124E0` (224 bytes) - thread record lookup

Searches the thread vector at `ctx+0x530` (stride 0x28 dwords, count `ctx+0x538`) for the
tid. On a miss it logs `"update threads, tid=%d was missed"`, refreshes the thread list,
retries, and otherwise executes `interr(0x45E)` or `swi(3)`.

## 8. Attach / JDWP transport

### `FUN_1800180E0` @ `0x1800180E0` (567 bytes) - `debugger_t` vtable slot 9 (`+0x48`)

Callees: `FUN_180021180`, `FUN_180014CE0`, `FUN_18000D9E0`, `FUN_180013140`,
`FUN_180012DC0`, `FUN_180021590`, `FUN_1800076D0`, `FUN_180005120`.

- Opens the DEX metadata (`debugger_t+0x460`); on failure reports
  `"IDB doesn't contain DEX information, it's impossible to debug it"` and returns 0.
- Sets `+0x4F0` = 1 (DEX info loaded), port: `param_3` (a uint) remapped
  `0x5D8A -> 0x5D6B`, stored at `+0x510`; `+0x270` = `debug_exref[2] & 1`.
- Reads the Android version string (fallback `"UNKNOWN"`) via `FUN_180013140`, the SDK
  int and ART flag via `FUN_180012DC0`; logs
  `"Target Android version %s, SDK version of the framework %d%s"` (with `" (ART)"`),
  stores `+0x388` = SDK and `+0x38C` = ART, warns for SDK 0x1C/0x1D ("This version of
  Android restricts reading of local variables..."), then prints the object-ID safety
  message depending on `DAT_18005E28C`.
- Ends with `FUN_180021590` which installs the three custom argloc handlers
  (`install_custom_argloc(0x18004D570)`, `(0x18004D610)`, `(0x18004D6C0)`) for the
  `"Java locals"` / `"Java instance field"` / `"Java variable"` IDC locations, plus a
  `callui(0x449)` callback.

### `FUN_180034370` @ `0x180034370` (925 bytes) - JDWP connect + handshake

Callees: `qmutex_lock/unlock`, socket layer `FUN_180040CE0` (transport factory),
`FUN_180040CD0` (connect), `FUN_180040E30` (write), `FUN_180040D20` (read), `strcmp`,
`FUN_1800340C0` (JDWP error reporter), `FUN_180039390` (Version), `FUN_180033A40`
(IDSizes), `FUN_180038F00` (Capabilities), `FUN_180036E10`, `FUN_1800076D0`,
`FUN_180005120`, canary.

Transport object (`param_1`, uint array): `+0x20` connected byte, `+0x30` mutex,
`+0x38` error flag byte, `+0x50` transport handle, `+0x58/+0x5C` version ints,
`+0x60`/`+0x78` ID-size fields. Sends the 14-byte `"JDWP-Handshake"`,
reads the 14-byte echo with a 10,000 ms timeout, compares it, then negotiates Version,
ID sizes and Capabilities. Failure messages: `"JDWP error: %s"`,
`"The connection has been gracefully closed by peer.\nCheck that IDA is the only debugger for the target."`,
`"Check that port %d is free for IDA debugger."`. `FUN_1800340C0` (102 bytes) special-cases
socket error `0x102` (already connected) and reports through `FUN_180005120`/`FUN_1800076D0`.

### `FUN_180039390` @ `0x180039390` (649 bytes) - JDWP `VirtualMachine.Version`

Sends command set 1/command 1 (`FUN_180034130`), parses the reply: 4-byte big-endian
jdwp major/minor (`+0x58`), 4-byte version (`+0x5C`), then ID-size bytes via
`FUN_180037450` into `+0x60` and `+0x78`. Logs `"<%d (%s)"` with the version string.

## 9. Event dispatcher `FUN_180005650` @ `0x180005650` (2,854 bytes)

`debugger_t` vtable slot 0 (listener object at `plugmod+0x68`, `param_1 = plugmod+0x68`).
It first gates on `dbg_t` fields (`plugmod+0x88` register word and `plugmod+0x98` flags)
matching the event target, then `param_1 - 0x68` -> plugmod, `plugmod->vtable[2]`
(`FUN_1800047F0`) -> `debugger_t`, and switches on the IDA debugger event id:

| case | meaning | action |
|---|---|---|
| 0 | `ev_init_debugger` | `FUN_1800052E0` (attach + IDC registration) |
| 1 | `ev_term_debugger` | deletes the 5 IDC functions, `FUN_18003BF50(0)`, calls vtable `+0x68`/`+0x50` |
| 2 | read memory | vtable `+0x40` |
| 3 | write memory | vtable `+0x78`, on >0 calls `FUN_180007460(plugmod, 1)` |
| 4 | read registers | vtable `+0x88` |
| 5 | write registers | vtable `+0x70` |
| 8/9/0xB/0xC/0xF/0x10/0x11 | thread/reg/name queries | vtable `+0x90`, `+0x98`, `+0xA0`, `+0xA8`, `+0xC0`, `+0xC8`, `+0xD0` |
| 0x18/0x19 | breakpoint set/query | `+0x128`, or `plugmod vtable +0x28` for multi-breakpoints |
| 0x2A | `ev_bin_search` | vtable `+0x238` |
| 0x2B | dynamic register set | `serialize_dynamic_register_set(this+0x3F*8)` / `deserialize_dynamic_register_set` |
| 0x2C | set dbg options | `plugmod vtable +0x30`, then `FUN_180007460` |

Trap path: case 0 with `param_3[3] == 0` (no process info) executes `interr(0x5F2)` or
`swi(3)` when no debugger is present. All other cases return 0 when the gate fails.

## 10. Global state used by the chain

| global | meaning |
|---|---|
| `DAT_18005E100` | `/GS` stack canary (checked by most large functions) |
| `DAT_18005E220` | module-data key -> plugmod (read by `FUN_1800047B0`) |
| `DAT_18005E28C` | object-ID safety mode: 0 off, 1 restrict when SDK < 0x1C, 2 always restrict |
| `DAT_18005E280` | JDWP protocol logging switch |
| `DAT_18005E2B0/0x2B8` | Android SDK path string used for `adb` resolution |
| `DAT_18005E34C` | default target-type buffer (empty) |
| `DAT_18004D4EC` | `"I"` default int signature |
| `debug_exref` | debug flags: bit 0x10000 general log, 0x40000 DEX source-item-provider log |
| `dbg_exref` | global `dbg_t*`; the plugin publishes `plugmod+0x78` |

## 11. Trap paths (summary)

| function | trap |
|---|---|
| `FUN_1800047B0` | `interr(0xD0D)` / `swi(3)` when module data is missing |
| `FUN_1800124E0` | `interr(0x45E)` / `swi(3)` when the tid is still missing after refresh |
| `FUN_180021180` | `interr(0x4E8A)` (no section table) / `interr(0x4E89)` (double open) / `swi(3)` |
| `FUN_1800138B0` | `interr(0x4E90)` / `swi(3)` when the method/class index is out of range |
| `FUN_18001F3D0` | `interr(0x470)` / `swi(3)` for an unsupported source-item level |
| `FUN_180005650` | `interr(0x5F2)` / `swi(3)` for `ev_init_debugger` without process info |
| `FUN_180034370`, `FUN_180039390`, `FUN_180007710`, `FUN_180007B90`, `FUN_180008020`, `FUN_18001CAF0`, `FUN_180021980`, `FUN_1800138B0`, `FUN_18001FD80` | `__security_check_cookie` stack-cookie abort |

Every `interr(n)` is followed by an unreachable `swi(3)` (int3) path used when IDA is not
running under a debugger; the IDA kernel turns `interr` into a fatal message otherwise.

## 12. Limits / open questions

- The `$ dex_meta`/`$ dex_cmn`/`$ dex_var` blobs are produced by IDA's DEX processor/loader,
  not by this DLL; the exact blob schema beyond "count + accumulated offsets" and
  "class supers" was not fully decoded.
- `FUN_1800300D0` (JDWP value reader) and the declaration parser `FUN_180030D40` were only
  read at the call-contract level, not fully reversed.
- Field/class names come from IDA's `$ dex_*` netnode strings, so names like "IP",
  "General registers" are literal; the 0x188-byte method record's remaining fields are
  still unnamed.
