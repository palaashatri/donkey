# procs-body-w55 findings - deeper init-chain callees for v850/nec850, tms320c5, tms320c3, h8500, mn103, m70k

Worker: procs-body-w55. Scope: one notifier callee per module that no earlier wave documented.
Private Ghidra 12.2 project: `C:\Users\palaa\code\zerg-work\procs-body-w55\ghidra-project`
(`procs_body_w55`), DLLs imported with `-noanalysis` and decompiled on demand with
`DecompileSelected.java`. Every chosen address was grepped over the report and all
`ida-re\evidence\*.md` first; each has 0 prior hits. Addresses are image-base-relative
(PE base 0x130000000) and belong to the named DLL only - the same numeric address is reused by
unrelated processor DLLs.

## v850 - nec850.dll, chosen FUN_130005050 @ 0x130005050 (notifier case 10)

- Module naming: IDA ships the V850 core as **nec850.dll** (the V850 is NEC's core; the
  descriptor section F435 and the `V850` cfg pattern directory confirm it). No `v850.dll` exists.
- Parent: notifier FUN_130009dc0 (F435), case 10 -> `FUN_130005050(param_1,*param_3)`.
- Behavior: the V850 instruction-width dispatcher.
  - Reads the first byte of the raw instruction through `*(byte *)(insn+0x10) & 1`; odd => returns 0.
  - Fetches the first halfword with `func_0x130014d99(insn)`. If `(word & 0x600) == 0x600` it fetches
    a second halfword and folds both into one 32-bit value `CONCAT22(second, first)` - i.e. the
    V850's 16-bit vs 32-bit instruction forms are distinguished by bits 0x600 of the first
    halfword.
  - Calls the full decoder `FUN_130002c10(proc, opcode32, insn)`. That decoder is a ~1,450-line
    table/bitfield state machine: it indexes descriptor tables at `&UNK_130017b30` (stride 4) and
    `&UNK_130017b70`/`&UNK_130017bb0` (stride 8), keys on `opcode >> 5 & 0x3f`, honours the
    sub-architecture level `*(int *)(proc+0xbc)` (V850 variants), and fills the instruction record
    fields at `+0x18` (itype/opcode id), `+0x29`/`+0x2d` (operand types), `+0x2e`, `+0x30`,
    `+0x38`, `+0x48` (flags), `+0x51`/`+0x55`/`+0x56`, `+0x58`, `+0x60`, `+0x68`, `+0x70`,
    `+0x79`/`+0x7d`/`+0x7e`, `+0x80`, `+0xa1`/`+0xa5`/`+0xa6`.
  - On decoder success it emits an out-line from format `&UNK_130017c00`, stores the proc handle in
    the vararg block (`uStack_18 = param_1`, `uStack_20 = 0`), reads 4 bytes at index 0xb
    (`func_0x130014d81(0xb,4)`) and prints through `func_0x130014dab(&block, insn, value)`.
  - Returns the instruction length `*(ushort *)(insn+0x1a)` on success, 0 otherwise.
- Offsets: insn+0x10 raw bytes, insn+0x1a length, insn+0x18/+0x29/+0x2d/+0x2e/+0x30/+0x38/+0x48/
  +0x51/+0x55/+0x56/+0x58/+0x60/+0x68/+0x70/+0x79/+0x7d/+0x7e/+0x80/+0xa1/+0xa5/+0xa6
  (decoder output fields), proc+0xbc (V850 sub-architecture level).
- Trap paths: none in FUN_130005050 or FUN_130002c10 (no interr/swi); the only trap on this branch
  is the parent notifier's `interr(0x2860)` + `swi(3)` in the case-0x56 processor-name loop.
- Evidence: `decomp\nec850\dll_0x130005050_130005050_nec850.dll.c`,
  `dll_0x130002c10_130002c10_nec850.dll.c`, `dll_0x130009dc0_130009dc0_nec850.dll.c`,
  `logs\nec850-*.log`.

## tms320c5 - chosen FUN_1300022d0 @ 0x1300022d0 (notifier case 0xb)

- Parent: notifier FUN_130003a90 (F453), case 0xb -> `FUN_1300022d0(param_1,*param_3)`.
- Behavior: the C5x instruction-analysis pass.
  - Looks the instruction up in the processor handle's descriptor table
    (`proc_handle = *(param_1+0x10)`, count/start `+0x68`, end `+0x6c`, array `+0x70`,
    stride 0x10, flags dword at entry+8). Out-of-range => flags 0 and it marks `param_1+0x84 = 1`.
  - Stores `~(byte)flags & 1` at `param_1+0x84` (a "no operands"/stop flag) and emits operands
    from the record's `+0x28` and `+0x50` operand slots via FUN_130002670 when flags bits 8/9
    (forward) or 4/8 (backward) are set; bit 0xe forces an instruction option (`func_...3fef(6,...)`).
  - Delayed-branch/return recognition: while the flag is set and the device index
    `*(int *)(param_1+0x78) != 1`, it looks at the next instruction; for opcodes with `0x600`
    bits it pattern-matches `0x32000`, `0xbe21`, `(v & 0xefff) == 0xef00` and suppresses the
    "not a return" marking; otherwise it marks the instruction end (`func_...3fb9(start, end, 0x15)`).
  - For itypes 0x36/0xbf/0xc0 it sets sreg 0xd to the operand value when the operand type byte at
    `+0x29 == 5`, else to -1.
- Offsets: insn record +0x18 itype, +0x1a length, +0x10 raw bytes, +0x28/+0x50 operand slots,
 +0x29 operand type; proc object +0x10 handle, +0x78 device index, +0x84 flag.
- Trap paths: none (no interr/swi); parent notifier's `interr(0x2860)`/`swi(3)` is the C5x
  processor-name loop.
- Evidence: `decomp\tms320c5\dll_0x1300022d0_1300022d0_tms320c5.dll.c`,
  `dll_0x130003a90_130003a90_tms320c5.dll.c`, `logs\tms320c5-*.log`.

## tms320c3 - chosen FUN_130005490 @ 0x130005490 (notifier case 0x5e)

- Parent: notifier FUN_130004200 (F453), case 0x5e -> `FUN_130005490(*param_3)`.
- Behavior: the C3x notification/message emitter (same source template as other procs' case-0x5e
  helpers, e.g. nec850 0x13000cf80).
  - Builds a 0x13-byte qstring: allocates 0x13 bytes, copies 0x12 bytes from `&UNK_130016e78`,
    NUL-terminates at +0x12.
  - Fills a message record on the stack: EA value at `[0]` (`uStack_40 = param_1`), a string
    triple (ptr/len/cap) at `[2..4]`, and fields `uStack_20 = -1`, `uStack_1c = 2`,
    `uStack_18 = 3` (type/colour slots, inferred).
  - One-time TLS-guarded registration of the message subsystem: if the thread-local index at
    `__tls_index` is unset and global `0x130019174` is -1, it calls `FUN_130005dd4(&UNK_130006a30)`
    and `FUN_130005994(0x130019174)`.
  - Dispatches `func_0x13000581a(&record, uRam_130019150, 0x130019090, 0, 0)` - processor global
    handle 0x130019150, descriptor 0x130019090.
  - Frees the temporary qstring.
- Offsets: stack record as above; globals 0x130019150 (proc), 0x130019174 (TLS init flag),
  0x130019090 (message descriptor); stack canary `_DAT_1300190c0` checked by FUN_1300058b0.
- Trap paths: none (no interr/swi); a canary mismatch would go through the CRT security cookie
  check (not IDA's interr path).
- Evidence: `decomp\tms320c3\dll_0x130005490_130005490_tms320c3.dll.c`,
  `dll_0x130004200_130004200_tms320c3.dll.c`, `logs\tms320c3-*.log`.

## h8500 - chosen FUN_130001da0 @ 0x130001da0 (notifier case 0x3b)

- Parent: notifier FUN_130003db0 (F441/F442), case 0x3b -> `FUN_130001da0(*param_3)`.
- Behavior: the H8/500 "operand target resolver" over an address range.
  - Input is a `{start, end}` pair (`*param_1`, `param_1[1]`); non-null range required.
  - Calls FUN_130002740 (range setup) then walks instructions with the H8/500 decoder
    `func_0x13000489b(record, ea)` and the range iterator `func_0x130004817(ea,end,&UNK_130001eb0,0)`.
  - For opcodes 0x48/0x49 (`(ushort)(itype-0x48) < 2`) it captures the operand qword
    `uStack_158`, stops the scan and then writes it back with
    `func_0x1300048bf(param_1, 0, 0, value)`.
  - If the range ends on 0x41/0x42 it resolves the operand text via `FUN_130002cb0` and looks the
    name up in a map (`func_0x130004859`), taking the mapped record's `+0x30` field as the value.
- Offsets: range +0x0/+0x8; decoder record fields consumed at +0x18 (itype); map record +0x30;
  stack canary `_DAT_13000a0c0` checked by FUN_130004a40.
- Trap paths: none (no interr/swi) - unlike its sibling case 0x10 (the h8500 sreg-change
  annotator documented in an earlier wave), this callee is trap-free.
- Evidence: `decomp\h8500\dll_0x130001da0_130001da0_h8500.dll.c`,
  `dll_0x130003db0_130003db0_h8500.dll.c`, `logs\h8500-*.log`.

## mn103 - does not ship as a DLL

A recursive search of `C:\Program Files\IDA Professional 9.3` for `*mn103*` returns nothing: no
`mn103.dll` in `procs\`, no descriptor, no cfg pattern. The shipped `procs\` set is the 69-DLL
inventory of F333 (78k0 ... z80) and contains no MN103 module, so there is no init chain, LPH
table or notifier to go deeper on. Nothing to document beyond the absence.

## m70k - does not ship as a DLL

A recursive search for `*m70k*` also returns nothing. The Mitsubishi 740/7700/7900 modules that do
ship are `m740.dll`, `m7700.dll`, `m7900.dll` (already documented in F414-F455 waves); they are
separate processor modules, not an M70K build. No `m70k.dll`, descriptor or pattern file exists in
this install, so no init-chain body can be analyzed.

## Cross-checks and summary

- Four shipped modules went one level deeper: nec850 (V850) 0x130005050, tms320c5 0x1300022d0,
  tms320c3 0x130005490, h8500 0x130001da0 - all direct notifier callees and all with 0 prior hits
  in report + evidence.
- Two requested modules (mn103, m70k) are not shipped in IDA 9.3 at all.
- Shared idioms reconfirmed: the processor handle descriptor table (`+0x68/+0x6c/+0x70`, stride
  0x10) in both V850 and C5x, and the identical case-0x5e message-emitter template in nec850 and
  tms320c3.
- New traps: none in any of the four chosen callees.
