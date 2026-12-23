# hexxcore - four registration callees of hexx64.dll (finding F87)

Target: `C:\Program Files\IDA Professional 9.3\plugins\hexx64.dll`. These four functions are
callees of the decompiler registration core `FUN_1802294f0` (F87 in the report). Decompiled with
Ghidra 12.2 (private project `zerg-work/hexxcore/project`, program imported once with
`-noanalysis`, then analyzed and decompiled in one `-process` run). Addresses are
image-base-relative VAs (PE image base 0x180000000). Raw decompiler output:
`zerg-work/hexxcore/out/dll_0x<addr>_<addr>.c`.

## FUN_18021f130 @ 0x18021f130 - built-in type table initializer

Fills the decompiler state object `param_1` with its stock and vector types: it calls
`get_stock_tinfo` for slots +0xc8, +0xd0, +0xd8, +0xe0, +0xe8, +0xf0 (stock type ids 0, 2, 4, 5,
7, 9), then resolves the named types `va_list` (stored at +0xf8) and `__m64` (via
`FUN_18021e270(8, 0x30, "__m64")`, stored at +0x128) through `get_type_ordinal`/`get_idati` and
`create_tinfo`. It then walks a fixed 3-record table at `0x1802e4382`; each record is 0x20 bytes
`[type code at -2][table index at -1][kind byte at 0][name ptr +6][name ptr +0xe][name ptr
+0x16]`: `__m128i`/`__m128`/`__m128d` (code 0x10, index 13, kind 0x1d),
`__m256i`/`__m256`/`__m256d` (code 0x20, index 16, kind 9) and
`__m512i`/`__m512`/`__m512d` (code 0x40, index 19, kind 9). Each name is parsed with
`FUN_18005ff00(0x7d5, ...)` (a type parser returning 0x18-byte entries `{ordinal, tinfo, u16,
u8}`; type codes passed are 7 for the first, the record's kind byte for the second and 0x30 for
the third name) and the resulting tinfo is copied to `param_1+0xc8+index*8` for index
base..base+2, i.e. slots 13-21. On the last record it finishes the type model: it fills
+0x100..+0x120 with int/pointer types chosen by whether the language model sizes at
`[param_1+0x70]+0x50` and `+0x54` are 8 bytes, and resolves `wchar_t`, `WCHAR`, and then
`wchar16_t` or `wchar32_t` (selected by `get_tinfo_size` being 2 or 4) into the array at +0x178.
Notable literals: `"va_list"`, `"__m64"`, the nine vector names, `"wchar_t"`, `"WCHAR"`,
`"wchar16_t"`, `"wchar32_t"`, parse flags `0x7d5`, internal error code `0xcda5` (raised via
`FUN_18024dda0`, or `int3` when no debugger is attached) on failed allocations. This is how the
registration core gets the builtin, vector and wide-char type slots that the decompiler later
uses; the +0x70 model check shows it adapts to the language's data model.

## FUN_18028c220 @ 0x18028c220 - hex-view (mbui) UI registration

One-shot registration of the plugin's hex-view UI, guarded by the flag byte at
`[param_1+0x3f8]+0x840` (set to 1 on entry). It reads the netnode `"$ mbui.view_id"` altval
(default 0x41) and keeps the maximum in the global `DAT_18034967c`; then it registers the 21
0x40-byte UI elements from `+0x2a0` to `+0x7e0` (0x540 bytes) with `callui(0x7f, element)`,
raising internal error `0xce93` on failure. It adds three menu items via `callui(0x81, ...)`:
`"View/Open/Hex"` -> `"mv:GenMicro"`, and `"Edit/Comments/"` -> `"mv:EditBlockCmt"` and
`"mv:EditCmt"`. Finally, once per process (`DAT_180349678 == -1`), it registers the place class
`&PTR_PTR_180349690` with `internal_register_place_class(..., 3, &PLUGIN, 0x3a2)` and registers
the location converter `"mbui_place_t"` -> `FUN_180289460` against the `idaplace_t` class name.
Participation in registration: it wires the hex view's element callbacks, menu actions and
place type/location converter into IDA's UI, i.e. the visible half of the decompiler plugin's
hex view.

## FUN_180267260 @ 0x180267260 - UI notification forwarder

A very short forwarder: it calls the UI dispatch pointer `callui_exref` with notification id
`0x449` and the qword stored at `param_1+0x550`. Ghidra reports an unrecovered jump table at
`0x180267276` ("too many branches", indirect jump treated as call), so the visible body is a
thin dispatch stub into a switch-based UI handler rather than the whole function. No strings,
no type or class registration of its own; within the registration core it is one of the UI
notification steps (hex-view element at +0x550) executed during decompiler setup.

## FUN_18027da40 @ 0x18027da40 - IDC exposure of the `cfunc_t` object

Registers or unregisters the decompiler's IDC surface, toggled by `param_1`: when 0 it calls
`del_idc_func` (failure -> internal error `0xc9d0`) and otherwise `add_idc_func` (failure ->
`0xc9b8`) for the three 5-qword descriptors at `0x1802f00e0`: `"decompile"` -> 0x18027d8b0,
`"cfunc_t.__dtor__"` -> 0x18027d710, `"cfunc_t.__getattr__"` -> 0x18027d780. In both cases it
then calls `add_idc_class("cfunc_t", 0)` and binds the class methods with
`set_idc_dtor("cfunc_t.__dtor__")` and `set_idc_getattr("cfunc_t.__getattr__")`. Notable
literals: `"decompile"`, `"cfunc_t"`, `"cfunc_t.__dtor__"`, `"cfunc_t.__getattr__"`, error
codes `0xc9b8`/`0xc9d0`. Participation in registration: it publishes the decompiled-function
object (`cfunc_t`) and the `decompile` IDC function to IDC/IDAPython, so script callers can
invoke and introspect the decompiler through the same registration core (F87).
