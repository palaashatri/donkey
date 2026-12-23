# procs-body-w66 findings

Worker: procs-body-w66. Scope: one level deeper in the init chain of sh4, i860, m88k, m32c,
crest1, openrisc (`C:\Program Files\IDA Professional 9.3\procs`). Every chosen address was
re-grepped against the report and all evidence files before documenting.

Tooling for the shipped module: private Ghidra 12.2 project
`C:\Users\palaa\code\zerg-work\procs-body-w66\ghidra` (program `i860.dll`, imported with
`-noanalysis`), `analyzeHeadless` + `DecompileSelected.java` by address. Decompiled C retained in
`C:\Users\palaa\code\zerg-work\procs-body-w66\decomp`.

## sh4 - does not ship as a DLL

- No `sh4.dll` exists. The SuperH module ships as **`sh3.dll`** (70,144 bytes), and its processor
  list contains the SH-4 targets: "Renesas SH-4 (little endian)" and "Renesas SH-4 (big endian)"
  (also SH-3 BE and SH-2A BE; ASCII at file offset 0xc9c0). So SH-4 is served by sh3.dll, whose
  init chain was already documented (`sh3 0xc68`, "$ sh3" netnode, F468).
- Full-install name search (`sh4|m88k|m32c|crest|openrisc`) found no sh4 file anywhere.

## i860 - LPH 0x130007000, notifier FUN_130002c00, chosen FUN_130001520 @ 0x130001520

- Call site: notifier `FUN_130002c00` case 0xa -> `FUN_130001520(param_1, *(undefined8 *)param_3)`.
- Behavior: the **primary i860 instruction decoder** (ana_insn). It rejects non-aligned input
  (`if (param_2 == 0 || (*(byte *)(param_2 + 0x10) & 3) != 0) return 0;` - `insn_t.ea` at +0x10 must
  be 4-byte aligned), fetches the instruction dword with `insn_get_next_dword` and caches it at
  `processor+0x7c` (the high halfword is read back at +0x7e). It then dispatches on
  `word >> 0x1a` (bits 26-31, the primary opcode field) and fills the insn_t: itype at +0x18, the
  three 0x28-byte operand slots at +0x28/+0x50/+0x78, a per-operand kind byte (slot+1, values 1-5),
  a 5-bit register index (slot+6), and a value/address field (slot+0x10). It returns
  `-(itype != 0) & 4`, i.e. 4 (instruction size) when an opcode was set, 0 otherwise.
- Main opcode groups (word >> 0x1a -> itype): 0/1/4/5 -> 0x29 (with load/store address masking:
  signed low 16 bits AND mask at `*(*(proc+0x20)+0x10)`, bit 0 cleared when 0x10000000 set);
  2 -> 0x27; 3/7 -> 0x48 (branch with signed 21-bit displacement `(bits16-20)*0x800 + low11`);
  8/9 -> 0x19; 0xa/0xb -> 0x20; 0xc -> 0x28 only if the local helper at 0x130001c90 succeeds;
  0xd -> 0x1a; 0xe -> 0x47; 0xf -> 0x41; 0x10 -> 0xd; 0x11 -> 0x4c; 0x12/0x13 -> helper calls
  (0x130001150 / 0x130001000); 0x14-0x17 -> 0xe/0xf; 0x18/0x19 -> 0x38; 0x1a -> 0xc; 0x1b -> 0x10;
  0x1c/0x1d -> 7/8; 0x1e/0x1f -> 10/11; default -> 2/1 or 0x4a/0x4b; 0x28-0x2b -> 0x43/0x44;
  0x2c -> 0x46; 0x2d -> 9; 0x2e/0x2f -> 0x45; 0x30/0x31/0x33 -> 3/4; 0x34/0x35/0x37 -> 5/6;
  0x38/0x39/0x3b -> 0x2d/0x2e; 0x3c/0x3d/0x3f -> 0x4e/0x4f. Groups 6, 0x32, 0x36, 0x3a, 0x3e set
  no itype and return 0.
- Offsets: processor+0x7c instruction dword (+0x7e high halfword), processor+0x20 address-mask
  source (+0x10), processor+0x78 config bits (checked in case 0x18/0x19), insn+0x10 ea, insn+0x18
  itype, insn+0x28/+0x50/+0x78 operand slots (stride 0x28; slot+1 kind, slot+6 register,
  slot+0x10 value), insn+0x2d/+0x55/+0x7d operand size/type bytes (initialized to 2, then 0/1/2),
  insn+0x51/+0x56 second-operand presence/register, insn+0x79/+0x7e/+0x88 branch operand
  kind/register/target.
- Trap paths: **none** - no `interr` and no `swi` in this callee. Unrecognized encodings are the
  graceful `return 0`; there is no debugger branch here.
- Collision note: i860's case-0xd callee `FUN_1300022c0` was deliberately NOT chosen because F539
  already documented `FUN_1300022c0` in spc700.dll (same numeric address, different DLL).
  `FUN_130001520` has zero prior hits.
- Evidence: `decomp\dll_0x130001520_130001520_i860.dll.c`,
  `decomp\dll_0x130002c00_130002c00_i860.dll.c`.

## m88k - does not ship as a DLL

- No `m88k.dll` and no 88000-related processor file in the install; the 69-DLL procs inventory
  (F333) has no such module. Content scan of every procs DLL for `m88k` found nothing.

## m32c - does not ship as a DLL

- No `m32c.dll`. The Renesas module ships as **`m16c.dll`** (148,992 bytes), whose processor list
  contains target `m32c80` with display name "Renesas M32C/80" (alongside m16c60/m16c20/m16ctiny/
  r8c/m16c80/r32c100; ASCII at file offsets 0x15e68 and 0x15f40), and **`cfg\m32c80.cfg`** ships.
  m16c's init chain and printers were already documented (F435, F471, F509).

## crest1 - does not ship as a DLL

- No file matches `crest`. The only hit in the install is the substring inside the string
  "specrestrict" in ida.dll (offset 0x19f370c) - a false positive, not a module.

## openrisc - does not ship as a DLL

- No OpenRISC file (`openrisc`, `or1k`, `or32`) ships anywhere in the install; content scans of
  the procs DLLs and ida.dll/ida32.dll found no OpenRISC names. Nothing to document beyond the
  negative.

## Cross-checks and summary

- Shipped: i860.dll only (of the six). sh4 -> sh3.dll, m32c -> m16c.dll (+ m32c80.cfg);
  m88k, crest1, openrisc have no shipped module.
- i860: notifier FUN_130002c00 case 0xa -> FUN_130001520, the full instruction decoder; no traps;
  instruction word cached at processor+0x7c; 4 or 0 returned as instruction size.
