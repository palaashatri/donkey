# procs-body-w87 findings - second-level callees for st7, st9, st20, z8, m740, m7700

Worker: procs-body-w87 (swarm worker). Scope: six processor modules under
`C:\Program Files\IDA Professional 9.3\procs\` - st7, st9, st20, z8, m740, m7700.
Private Ghidra 12.2 project: `zerg-work/procs-body-w87/procsbodyw87` (imports `-noanalysis`,
8 GB heap). Decompiles: `zerg-work/procs-body-w87/decomp/<module>/`.

Method: the init bodies (LPH[6] - F455/F447 etc.) and the documented notifiers (F490/F457/F480/
F448/F463/F493) were re-decompiled first; every callee of those bodies was enumerated. In these six
modules every callee with a substantive body is already documented, and the rest are import thunks
(verified at byte level: `ff 25` jmp [IAT]). I therefore scanned each DLL's `.text` for MSVC
function prologues preceded by `cc` padding, kept starts whose address has ZERO hits in the report
and in all 3,095 evidence files (collision index built from the whole corpus), and picked one
substantive new function per module. Each chosen address is additionally referenced from a 32-bit
RVA dispatch table in `.rdata` (entry recorded per section), the same table form that holds the
documented handler/string triples - i.e. these are interface-table methods with no section of their own.
All six decompiles are trap-free in their own bodies (`interr`/`swi` count = 0); the five whose
epilogue calls the stack-cookie checker are noted.

| module | chosen callee | predecessor | corpus hits | table reference |
|---|---|---|---|---|
| st7 | **FUN_1300039a0** | `cc` at 0x13000399f | 0 | rva32 entry at 0x13000b270 |
| st9 | **FUN_130007530** | `cc` at 0x13000752f | 0 | rva32 entry at 0x130013300 (next to documented FUN_1300079e0) |
| st20 | **FUN_130002020** | `cc` at 0x13000201f | 0 | rva32 entry at 0x13000a1b0 |
| z8 | **FUN_130005320** | `cc` at 0x13000531f | 0 | rva32 entry at 0x13000b45c + direct call from FUN_130005570 |
| m740 | **FUN_130002730** | `cc` at 0x13000272f | 0 | rva32 entry at 0x130009180 |
| m7700 | **FUN_1300046b0** | `cc` at 0x1300046af | 0 | rva32 entry at 0x13000b324 |

## st7 - FUN_1300039a0 @ 0x1300039a0 (interrupt/entry directive parser; same template in m7700)

- Parentage: 32-bit RVA entry at 0x13000b270 in the `.rdata` code/string table bank whose earlier
  entries start at 0x13000b24c (documented in procs-body-w84 as a dispatch table; neighboring
  entries include documented FUN_1300037c0/F712). No direct call instruction - reached through the
  table (indirect dispatch).
- Behavior: parses one line of the module's `.cfg` text (param_3) as an interrupt-vector or entry
  definition. First tries `qsscanf(line,"interrupt %1023s %I64i%n",name, &ea, &consumed)`; on 2
  fields and processor flag bit 2 (`*(byte*)(ph+0x50)&4`) it creates an item at `ea`
  (`create_data(ea,0x10000000,2,BADADDR)` word when `getseg(ea)` is null or `seg+0x2b==0`, else
  `create_data(ea,0x20000000,4,BADADDR)` dword), reads `get_word`/`get_dword` and a mask
  (0xffff/0xffffffff). If the value is the mask or `!is_mapped(value)` it runs
  `set_name(ea,name,0x1000)`; otherwise `op_offset(ea,0,get_default_reftype(),BADADDR)` plus
  `add_entry(value,value,name,1)`. Remaining text after `%n` is `skip_spaces`-trimmed and stored
  with `set_cmt(ea,rest,1)`.
- Fallback: `qsscanf(line,"entry %1023s %I64i%n",...)`; if 2 fields, flag bit 2 and `is_mapped(ea)`,
  calls vtable slot `+0x30(ph,&ea,name,rest)`; on 0 result `add_entry(ea,ea,name,1)` and the
  remainder as comment. Unrecognized lines go to vtable slot `+0x28(ph,line)`.
- Offsets: processor flag byte `+0x50` bit 2; vtable slots `+0x28`/`+0x30`; segment byte `+0x2b`;
  stack: 1023-byte name, qword ea, int `%n`.
- Trap paths: none in the body; epilogue is the stack-cookie check that leads to the gsfailure core
  FUN_130004020 (F714 family).
- Evidence: `decomp/st7/dll_0x1300039a0_1300039a0_st7.dll.c`.

## st9 - FUN_130007530 @ 0x130007530 (area/memory-layout directive handler, 0x218 lines)

- Parentage: 32-bit RVA entry at 0x130013300 in the same `.rdata` handler table as the documented
  register-name writer FUN_1300079e0 (F455, entry 0x13001330c). No direct call site.
- Behavior: skips lines starting with ';'. Parses `qsscanf(line,"area %1023s %1023s %a:%a",a1,a2,&s,&e)`.
  Builds a qstring `"RAM=%zu ROM=%zu EPROM=%zu "` (26-byte literal at 0x13000efc0), appends
  `(*(*ph+8))(ph)` (the processor name via vtable slot 8) and `"=%zu"` (dword 0x757a253d), then
  re-scans the caller-supplied descriptor string (param_2[0]) with that format to recover four
  sizes. The second token (a2) is classified against `RAM`/`EPROM`/`ROM` (strings at
  0x13000efdc/0x13000efe0/0x13000efe8) and the processor name, each class receiving the
  token-length delta correction; if all four are zero `param_2[1]=0`, else the quadruple is
  published through FUN_130007f80. When processor flag bit 1 (`*(byte*)(ph+0x50)&2`) is set it
  probes the segment through vtable slots `+0x38`/`+0x40`, builds an 8-pair sreg record
  (`_UNK_13000f370`/`_UNK_13000f378` sentinel pairs, one field set to -1), checks the `STACK` keyword
  (0x13000efec) and calls 0x130008622 with a `(flag^1)*0x20+1` selector to install the segment.
- Offsets: processor flag byte `+0x50` bit 1; vtable `+8`/`+0x38`/`+0x40`; qstring vector via
  qvector_reserve/memmove/strlen.
- Trap paths: none in the body; epilogue cookie check FUN_1300087d0 (documented __security_check_cookie,
  F718).
- Evidence: `decomp/st9/dll_0x130007530_130007530_st9.dll.c`.

## st20 - FUN_130002020 @ 0x130002020 (ioport configuration reload; same template in m740)

- Parentage: 32-bit RVA entry at 0x13000a1b0. No direct call instruction.
- Behavior: reads the device string with `netnode_qsupstr(**(ph+0xd8), ph+0x88, -1, 0x53)`; returns if
  empty. Compares the name (`+0x90` length, `+0x88` pointer, "" default) against `"NONE"` (strcmp);
  when not NONE it reads the ioport text through `(+0x80)->vtable[0x48](buf,0x104)`, resets parser
  state (`+0xc0=0`, `vtable[0x10]`, `+0xd0=0`), destroys the old vector (`FUN_130002ae0`, qfree,
  `+0xa0=0`, `+0xb0=0`), parses it with `read_ioports(ph+0xa0, ph+0x88, buf, &ctx)` and, if
  `(*(byte*)(ph+0xd0)&1)` and count `+0xa8` != 0, walks 0x58-byte records calling
  `(+0x80)->vtable[0x20](record[0], name_at_+8_or_"", name_at_+0x20_or_"")`.
- Offsets: sub-object `+0x80`; qstring `+0x88`/`+0x90`; vector `+0xa0`, count `+0xa8`, capacity
  `+0xb0`; `+0xc0`; flags `+0xd0`; netnode handle `*(ph+0xd8)`; record stride 0x58 with fields
  +0, +8/+0x10, +0x20/+0x28.
- Trap paths: none; epilogue gsfailure cookie check FUN_130003310.
- Evidence: `decomp/st20/dll_0x130002020_130002020_st20.dll.c`.

## z8 - FUN_130005320 @ 0x130005320 (RVA -> section executable probe)

- Parentage: 32-bit RVA entry at 0x13000b45c, and a direct `call` from FUN_130005570 (0x130005570;
  itself not yet documented). Predecessor `cc` at 0x13000531f.
- Behavior: walks the module's own PE headers (`IMAGE_DOS_HEADER` at 0x130000000): checks `MZ`
  (0x5a4d), `e_lfanew`, PE signature 0x4550 and PE32+ magic 0x20b, then iterates
  `NumberOfSections` entries of 0x28 bytes. For the section with
  `VirtualSize <= rva < VirtualAddress+VirtualSize` (rva = param_1-0x130000000) it returns
  `((VirtualAddress+VirtualSize)<<8) | 1` when the Characteristics dword (+0x24) has the
  executable bit (IMAGE_SCN_MEM_EXECUTE high bit), else `(end<<8)`. Returns 0 (masked) when no
  section matches or the header is not PE32+.
- Offsets: DOS `e_magic`/`e_lfanew`; section entry fields +8 (VirtualSize), +0xc (VirtualAddress),
  +0x24 (Characteristics).
- Trap paths: none (pure header walk, no interr/swi, no cookie).
- Evidence: `decomp/z8/dll_0x130005320_130005320_z8.dll.c`.

## m740 - FUN_130002730 @ 0x130002730 (ioport configuration reload; twin of st20 FUN_130002020)

- Parentage: 32-bit RVA entry at 0x130009180. No direct call instruction.
- Behavior: identical template to the st20 section above - `netnode_qsupstr(**(ph+0xd8),
  ph+0x88,-1,0x53)`, strcmp against `"NONE"` (0x130006350), `(+0x80)->vtable[0x48](buf,0x104)`,
  vector reset (`FUN_130003020`, qfree, `+0xa0/+0xb0` cleared), `read_ioports(+0xa0, +0x88, buf,
  &ctx)`, then per 0x58-byte record `vtable[0x20](record[0], record+8 name, record+0x20 name)` when
  `(*(byte*)(ph+0xd0)&1)` and `+0xa8` count. Same offsets as st20; the only differences are the
  import thunks and the gsfailure epilogue FUN_1300039f0.
- Trap paths: none; epilogue gsfailure cookie check FUN_1300039f0.
- Evidence: `decomp/m740/dll_0x130002730_130002730_m740.dll.c`.

## m7700 - FUN_1300046b0 @ 0x1300046b0 (interrupt/entry directive parser; twin of st7 FUN_1300039a0)

- Parentage: 32-bit RVA entry at 0x13000b324. No direct call instruction.
- Behavior: line-for-line the same template as the st7 section: `qsscanf` `"interrupt %1023s
  %I64i%n"` / `"entry %1023s %I64i%n"` (same format strings at 0x1300083b8/0x1300083d8),
  create_data word/dword by segment state, name/entry/offset/comment application, fallback to
  vtable `+0x28`, entry path through vtable `+0x30`. Only the thunk addresses differ.
- Offsets: processor flag byte `+0x50` bit 2; vtable `+0x28`/`+0x30`; segment byte `+0x2b`.
- Trap paths: none; epilogue gsfailure cookie check FUN_130004da0.
- Evidence: `decomp/m7700/dll_0x1300046b0_1300046b0_m7700.dll.c`.

## Cross-module notes

- Two more shared source templates confirmed: st7/st20-style pairs here - {st7, m7700} interrupt/entry
  parser and {st20, m740} ioport reload. Prior waves already recorded five cross-module twins
  (F546, F575, F612), so the procs DLLs clearly come from a small template set with per-module data.
- All six chosen addresses are zero-hit in the 3,095-file corpus at the time of writing; the
  reference tables themselves are only partially documented (st7 bank 0x13000b24c in w84).
