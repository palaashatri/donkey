# procs-body-w39 findings - one deeper notifier callee for java, dalvik, cli, wasm, script, ia

Worker: procs-body-w39. Scope: for each of **java, dalvik, cli, wasm, script, ia** (all under
`C:\Program Files\IDA Professional 9.3\procs\`), one direct callee of the module's LPH[6]
notifier that no earlier procs-body wave documented, with behavior, offsets and trap paths.
Nothing else. All addresses are image-base-relative (PE base 0x130000000).

Method: private Ghidra 12.2 project `C:\Users\palaa\code\zerg-work\procs-body-w39\ghidra`
(project `w39`); the six DLLs imported with `-noanalysis` in one batch, then analyzed per DLL,
and decompiled by address with `ida-re\tools\ghidra-scripts\DecompileSelected.java`.
Decompiled output: `zerg-work\procs-body-w39\decomp\<module>\`. Every chosen address was
searched against the report and all `ida-re\evidence\*` files: **0 prior hits for all six**
(see Cross-checks). Helper callees of the chosen functions were decompiled too where a claim
depends on them.

| module | notifier (earlier F entry) | notify case | chosen callee | role |
|---|---|---|---|---|
| java | FUN_1300080a0 (F528/F550) | 0x4a | **FUN_130013a40** | name-at-position -> EA resolver |
| dalvik | FUN_1300045d0 (F528/F559) | 0x35 | **FUN_13000b830** | DEX opcode -> comment/help text |
| cli | FUN_13000a260 (F528/F553) | 0x13 | **FUN_130006af0** | operand output routine (kind dispatch) |
| wasm | FUN_13000af50 (F528/F556) | 0xb | **FUN_130006960** | per-instruction analysis pass (references) |
| script | FUN_1300020e0 (F528/F562) | 1 | **FUN_1300011c0** | processor-script error reporter |
| ia | FUN_130004330 (F528/F565) | 0x11 | **FUN_130003760** | instruction output routine |

## java.dll - FUN_130013a40 @ 0x130013a40 (notify 0x4a)

- Call site: case 0x4a - `lVar13 = FUN_130013a40(module, param_3[1], param_3[2], param_3[3])`;
  the result is stored through `*param_3`; the notifier maps **-1** to its own -1 return,
  **-2** to return 0, anything else to `*out = result; return 1`.
- Behavior: resolves the symbol **name at a given position** (`param_3` string, `param_4` index)
  to an EA for instruction `param_2`.
  Requires `param_4 < strlen(name)` and `getseg(param_2) != 0`. The fragment object from
  `FUN_1300138b0(module, ea, 0, pos)` has a kind byte at `+0xb8` (`[0x17]` of the qword
  object):
  kind 1 with ph flags byte bit 0 clear returns -1; kind 2 searches the name for the string at
  `*(ph+0x30)` and forces the class to 0x82 when found at or before the index.
  The character at the index must be `.`, `/` or `is_valid_cp(c,2,0)`; the token is then extended
  backwards and forwards over identifier characters, and rejected when it ends in `\\`+NUL.
  The token is copied into a 0x800-byte stack buffer clamped to 0x7ff and NUL-terminated.
  For classes 2/9 `FUN_1300092b0(module, token, end)` is tried first; a non-negative result is
  returned as `result + *(module+0x8185)`.
  Otherwise the instruction is decoded (`decode_insn`) and, when the kind's sign bit is set and
  the StackMap netnode `+0x81a9` exists, the operand key (operand value, or value minus
  `*(module+0x818d)`) is read with `netnode_supval(node, key, buf, 10)`; a 10-byte record whose
  u16 at +4 resolves through `FUN_130013670(module, idx, module+0x826a, 0x8000, 0xd)` to a name
  equal to the token returns `key + *(module+0x818d)`.
  Last resort: `FUN_130016d80(module, token)` normalizes the name, then `get_name_ea(-1, name)`;
  for class 2 with a dot and a failed lookup the name is truncated at the last dot and the
  suffix retried when the prefix resolves to `*(module+0x811d)`.
- Offsets: module `+0x18` ph (ph`+4` flags byte, ph`+0x30` segment-suffix string),
  `+0x811d` special EA, `+0x8185` and `+0x818d` code bases, `+0x81a9` StackMap netnode,
  `+0x826a` name buffer (0x8000). Stack cookie `DAT_130025140`.
- Trap paths: no `interr`/`swi`. The only non-returning call is a **dead** range guard:
  `if (0x7ff < sVar4) FUN_130019990()` is unreachable because `sVar4 = min(uVar8, 0x7ff)`
  immediately before; `FUN_130019990` is `FUN_1300199a4(8)` (a runtime-error stub).
- Cross-reference: the same StackMap netnode `+0x81a9` and name buffer `+0x826a` are used by
  F575's StackMap commenter - two independent reads of the same Java bookkeeping.
- Evidence: `decomp\java\dll_0x130013a40_130013a40_java.dll.c`,
  `dll_0x130019990_130019990_java.dll.c`.

## dalvik.dll - FUN_13000b830 @ 0x13000b830 (notify 0x35)

- Call site: case 0x35 - `uVar9 = FUN_13000b830(*(longlong **)param_3, *(longlong *)(param_3 + 2));
  return uVar9 & 0xff;`. `param_1` is a qstring (ptr/len/cap at +0/+8/+0x10), `param_2` the
  insn_t.
- Behavior: the **opcode-to-comment table** for DEX instructions: it switches on
  `u16(insn+0x18) - 0x1e` and selects a fixed help text:
  cases 0..3 (opcodes 0x1e..0x21) monitor-enter / monitor-exit / checkcast / instanceof;
  0x10..0x14 (0x2e..0x32) the cmp family "Compare. Yields 0 if equal, 1 if second is larger,
  -1 if first is larger"; 0x21..0x27 (0x3f..0x45) aget "Get element from array";
  0x28..0x2e (0x46..0x4c) aput "Store into array element"; 0x2f..0x35 (0x4d..0x53) iget
  "Get class instance variable"; 0x36..0x3c iput; 0x3d..0x43 sget "Get static class variable";
  0x44..0x4a sput. Any other opcode returns 0 (no comment).
  On a match: empty text clears the qstring length (`param_1[1] = 0`) and returns 1; otherwise
  `FUN_130004350(qstring, text, strlen)` appends it (qvector_reserve when capacity < len+1,
  length field set to len+1 including the NUL, memmove, NUL-terminate) and returns 1.
- Offsets: insn `+0x18` opcode; qstring `+0` data, `+8` length, `+0x10` capacity.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `decomp\dalvik\dll_0x13000b830_13000b830_dalvik.dll.c`,
  `dll_0x130004350_130004350_dalvik.dll.c`.

## cli.dll - FUN_130006af0 @ 0x130006af0 (notify 0x13)

- Call site: case 0x13 - `uVar8 = thunk_FUN_130006af0((longlong *)*param_3, param_3[1], param_3,
  param_4); lVar4 = (uVar8 & 0xff) * 2 - 1;`. `param_1` is the outctx, `param_2` the operand
  record; the byte at `param_2+1` selects the operand kind:
  - **0**: return 0 (nothing printed);
  - **5**: outctx vtable `+0x10` (print operand), return 1;
  - **7**: outctx `+0x70` (print reference) after `FUN_1300014e0(outctx+0x1c, value)` resolves
    the address; when that fails `FUN_130006990` is used instead;
  - **8**: outctx `+0x10`, then for each of the `param_2+8` entries prints `','`, `' '` and
    `get_word(base + 2*i)` in decimal through `+0x68`;
  - **9**: switch-case list - per case a space (`FUN_130002080(0x20)`), a separator, the dword
    target computed as `base + *(outctx+0x1d) + u16(outctx+0xfa) + get_dword(case)`, an
    `is_loaded` check and target printing through `+0x70`; an unloaded case prints
    `"%a: bad switch case %d"` (`FUN_130006930`), color 0x400 and
    `"<bad switch, truncated>"`; a failed target print falls back to brackets around the hex
    address plus `remember_problem(2, ...)`;
  - **10**: `FUN_1300070d0(outctx, operand, *(uint *)(param_2+8))` - the metadata-token
    printer: it switches on `token & 0xff000000` and reads records from the private
    **"$ cli"** netnode (`module+0x90`) with supval tag **0x61** (sizes 4, 0x14, 0x1c, 0x400)
    or altval tag **0x72**, formats names (`FUN_130005420`/`FUN_1300057f0`,
    `FUN_130008560` + `idb_utf8` for the 0x400-byte form) and prints them with attributes
    0x22 / 0xb; the 0x70000000 class prints a reference through `+0x70` or, on failure, `'['`
    hex `']'` + `remember_problem(2, name, 0)`; an unknown class prints `'T'` + the hex token.
- Offsets: operand record `+1` kind, `+8` count, `+0x10` value; outctx sub-context `+0xe0`
  (`param_1+0x1c`), `+0xe8` (`[0x1d]`), name `+0xf0` (`[0x1e]`), u16 `+0xfa`; outctx vtable
  `+0x10`, `+0x18`, `+0x30`, `+0x38`, `+0x40`, `+0x58`, `+0x60`, `+0x68`, `+0x70`.
- Trap paths: the default arm (any other kind) does `interr(0x2880)` when no debugger is
  attached, otherwise `swi(3)`.
- Evidence: `decomp\cli\dll_0x130006af0_130006af0_cli.dll.c`,
  `dll_0x1300070d0_1300070d0_cli.dll.c`.

## wasm.dll - FUN_130006960 @ 0x130006960 (notify 0xb)

- Call site: case 0xb - `uVar4 = FUN_130006960(module, *param_3, param_3, param_4)`; the
  notifier returns 1 when it is non-zero and -1 otherwise. `param_2` is the insn_t.
- Behavior: the **per-instruction analysis pass** - it creates code/data references for one
  wasm instruction. A pending byte at `module+0x130`, when set, first calls
  `FUN_130006f20` and is cleared. On the opcode `u16(insn+0x18)`:
  - 0/0xe/0x10/0x12: nothing; 2: `add_cref(ea, ea+len, 0x15)` (flow);
  - 4/5: target from `FUN_130006300(module, ea)` (RB-tree at `module+0x148` keyed by EA,
    node key +0x20, mapped target +0x28) -> `add_cref(ea, target, 0x13)` when valid (not -1/0);
  - 10: that direct cref, then a range lookup in the RB-tree at `module+0x158`
    (node key +0x20, target vector +0x28, count +0x30) adds cref 0x13 for every target; if
    `FUN_1300064d0(module+0x138, &ea)` finds no entry and the segment byte `+0xb8` is 2,
    adds a cref to the instruction end (0x15);
  - 0xb/0xc/0xbc: valid target, then only when the instruction at `ea+len` fails to decode or
    is not itype 10 (call) is `add_cref(ea, target, 0x13)` added;
  - 0xd: the same range-tree walk, one cref 0x13 per target;
  - 0xf/0x11: `index = insn+0x30` into the table `module+0xb0` (count `+0xb8`, stride 0x10);
    a non-zero entry gives `add_cref(ea, entry[0], 0x10)`, otherwise
    `FUN_130004ae0("failed to resolve call @0x%I64x for index %u\n", ...)`;
  - 0x19/0x1a/0x1b: `FUN_1300066d0(module, insn, 0)`;
  - 0x1c/0x1d: index into `module+0xc8` (count `+0xd0`, stride 0x48) -> `add_dref(ea,
    *(rec+8), 3 or 2)`;
  - 0x21c and the default arm handle operand types at `+0x29`/`+0x51`/`+0x79` equal 8 by
    calling `FUN_1300066d0(module, insn, slot)`; the default arm warns
    `"unhandled call at 0x%I64x\n"` when `has_insn_feature(opcode,2)`;
  - every path ends with `add_cref(ea, ea+len, 0x15)`.
  `FUN_1300066d0` (helper) is the stack-variable annotator for calls at auto state 0x28 with
  `getinf_flag(10,0x200)`: it matches the function start against the type table
  (`module+0xb0`/`+0xb8`), takes the type record at `module+0x98 + entry[2]*0x30`, inspects the
  operand record `insn + (slot+1)*0x28`, and creates/resolves the frame variable
  (`insn_create_stkvar`), tagging it with tinfo properties 0xc/0xb and the name
  `"$param%zu"`/`"$local%zu"`, then `op_stkvar(ea, operand_offset)`.
- Offsets: insn `+0x10` ea, `+0x18` opcode, `+0x1a` len, `+0x22` feature byte,
  `+0x29`/`+0x51`/`+0x79` operand types, `+0x30` operand value; module `+0x98`/`+0xa0`,
  `+0xb0`/`+0xb8`, `+0xc8`/`+0xd0`, `+0x130` pending byte, `+0x138`, `+0x148`, `+0x158`
  RB-trees.
- Trap paths: `FUN_130006960` itself has none. Its helper `FUN_1300066d0` has
  `interr(0x28f7)` + `swi(3)` when an operand's `+8` value is not 8-byte aligned
  (`value & 7 != 0`). The warnings go through `FUN_130004ae0` = `callui(0x17, ...)` (F567).
- Evidence: `decomp\wasm\dll_0x130006960_130006960_wasm.dll.c`,
  `dll_0x130006300_130006300_wasm.dll.c`, `dll_0x1300064d0_1300064d0_wasm.dll.c`,
  `dll_0x1300066d0_1300066d0_wasm.dll.c`.

## script.dll - FUN_1300011c0 @ 0x1300011c0 (notify 1)

- Call sites (notify case 1): `FUN_1300011c0(param_1+0x338, 0x130006190, ...)` after a failed
  `notify_term` extlang resolution, and `FUN_1300011c0(param_1+0x338, 0x1300061a0, ...)` after a
  failed `FUN_1300033b0`.
- Behavior: the processor-script **error message formatter**. `param_1` is the qstring holding
  the error text (data +0, length +8); `param_2` is an optional context string:
  - `param_2 == 0`: `"Processor module script error: %s"` with the qstring text (or the empty
    string `DAT_1300052e2` when empty);
  - otherwise: `"Processor module script error in '%s': %s"` with `param_2` and the qstring
    text.
  Each is forwarded to `FUN_130001200`, which is
  `callui(0x18, 2, format, va_list)` - the UI message channel (callui code 0x18).
- Offsets: qstring `+0` data pointer, `+8` length.
- Trap paths: none - no `interr`/`swi`.
- Evidence: `decomp\script\dll_0x1300011c0_1300011c0_script.dll.c`,
  `dll_0x130001200_130001200_script.dll.c`.

## ia.dll - FUN_130003760 @ 0x130003760 (notify 0x11)

- Call site: case 0x11 - `thunk_FUN_130003760((longlong *)*param_3); lVar13 = 1;`.
  `param_1` is the outctx.
- Behavior: the IA-64 **instruction output routine**. `module = outctx[0x4d]` (+0x268);
  `*(module+0x15e0) = 0` clears the cached label pointer. `FUN_1300031c0(module,
  &operand_ptr)` fetches the first operand: it copies the operand record into the module's
  0x168-byte scratch insn at `+0x1478` (caching record fields at `+0x1480`/`+0x1488`), decodes
  it with `FUN_130001be0` (F567) and returns false when the decode fails.
  The slot value `*(module + 0xb8 + *(int *)(module + 0xd0) * 8)` drives the prefix: when
  `(module+0xb4 & 0x20) == 0` and `(value & 0x3f) != 0`, it prints `'('`, the register name
  from `(outctx[0x4e]+0x38)+0x800+(value&0x3f)*8` (attr 0x21) and `')'`, then the predicate
  count from `getinf(0x28)` through `+0x28(outctx, outctx+3, count-1)`; the line suffix is
  0xfffffffe, else -1.
  `+0x120(outctx)` prints the mnemonic. Up to 5 operand positions are then emitted with
  `','`/`' '` separators: for itype 9 at positions 2/3 the register comparison is printed via
  the global functors `PTR_FUN_13001b598(&DAT_13001b590, slot_value, ...)` and
  `PTR_FUN_13001b558(&DAT_13001b550, slot_value, ...)` (difference of two register values);
  otherwise `+0x128(outctx, index)` prints the operand, and from position 5 on the record is
  built with `FUN_130001410` and printed by `FUN_1300036a0(0x13, ...)`. When the slot is the
  last of the template (`DAT_13001a710 + (itype>>1)*0x18`) the unit name `&DAT_13001d9d8`
  (length 9) is printed.
  `+0x138(outctx)` closes the operand list. Unless flag bit 0xb of `outctx[0x5a]` (+0x2d0) is
  set, the dref chain from the operand EA is printed: `get_first_dref_from` ->
  `get_name_expr(buf, ea, 0, dref, -1, 1)`, first item via `FUN_1300036d0`, following items
  separated by `&DAT_13001d9dc`, at most 0x10 entries while
  `(get_flags_ex(dref,4) & 0x600) == 0x400` and `(flags & 0xf00000) == 0x500000` (a chain of
  dword reads). With no dref chain and `module+0x15e0 != 0` it prints color 4, the name at
  `outctx[0x4f]+0x30`, a space and the cached label. `+0x78(outctx, suffix)` ends the line.
- Offsets: outctx `+0xe0` operand array, `+0x268` module, `+0x270` register-name table
  struct (names +0x38, bank base +0x800), `+0x278` name slot, `+0x2d0` flags; module
  `+0x15e0` label pointer, `+0xd0` slot, `+0xb4` flags, `+0xb8` slot values, `+0x1478`
  scratch insn, `+0x1480`/`+0x1488` cached record fields.
- Trap paths: none in this function or in `FUN_1300031c0`/`FUN_130001be0`.
- Evidence: `decomp\ia\dll_0x130003760_130003760_ia.dll.c`,
  `dll_0x1300031c0_1300031c0_ia.dll.c`.

## Cross-checks and summary

- Six callees, one per module, each a direct callee of the LPH[6] notifier: java name resolver
  (0x4a), dalvik opcode comment table (0x35), cli operand output with metadata-token printer
  (0x13), wasm analysis pass (0xb), script error reporter (1), ia instruction output (0x11).
- Zero prior hits: each chosen address was searched in the report and every earlier
  `procs-body-*` findings file (and all evidence markdown/decomp) - all six absent. The two
  helper addresses re-used from earlier findings (`FUN_130004ae0`, the StackMap netnode
  fields) are cited as corroboration, not as subjects.
- New trap facts: `interr(0x2880)` + `swi(3)` (cli operand kind default) and
  `interr(0x28f7)` + `swi(3)` (wasm stack-operand misalignment) extend the 0x28xx processor
  assertion block of F552/F567. dalvik, script and ia have no traps; java's only non-returning
  call is the unreachable range guard `FUN_130019990`.
- The shared `param_2 == 0x59` gate of the LPH[6] initializers is unchanged (F369/F528); this
  wave documents only notifier callees, not the initializers.
