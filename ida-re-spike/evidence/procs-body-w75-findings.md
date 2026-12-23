# procs-body-w75 - six deeper init-chain callees (st7, st9, st20, z8, m740, m7700)

Scope: for each of the six processor modules, the slot-[0] notifier of the LPH[6] init object was
re-decompiled and one direct callee with no section of its own in the report or evidence corpus was
documented. Private Ghidra 12.2 project: `zerg-work/procs-body-w75` (6 programs, `-noanalysis`
import, 8 GB heap). Decompiles retained in `zerg-work/procs-body-w75/decomp/`. Import thunks were
resolved from each DLL's own PE import table (`resolve_thunk.py`), so `func_0x...` names below are
the ida.dll / CRT imports they really are.

## st7 - notifier FUN_130002d80, chosen FUN_1300040f0 @ 0x1300040f0 (notify case 0x60)

- Behavior: the acquire/wait half of the module's thread-safe one-time init. Takes the once-flag
  pointer, takes the SRW lock, and loops: if the flag is 0 it sets it to -1 and returns; if it is
  already non-zero and != -1 it copies the published init counter into the calling thread's TLS
  slot and returns; while it is -1 it sleeps on the condition variable.
- Offsets: once flag 0x13000a160 (passed in from the notifier), published counter 0x13000a108,
  SRW lock 0x13000a170, condition variable 0x13000a168, per-thread slot
  `*(TEB:0x58 + __tls_index*8) + 4`. The notifier case 0x60 then stores the 24-byte record
  {proc+0x78, 0x53, -1} at 0x13000a148/0x13000a150/0x13000a158 and calls the completion half
  FUN_130004084 (documented as F688) before `cvt64_node_supval_for_event(param_3, 0x13000a148, 1)`.
- Trap paths: none - no `interr`/`swi`; the "could not recover jumptable" warning is the usual
  IAT-indirect `WakeAllConditionVariable` artifact.
- Collision check: no section of its own anywhere. It is named only inside F688's evidence
  (`procs-body-w74-findings.md`, as the acquire half of the pair whose completion half is the
  subject) and in w71's family note; the same numeric address is also dalvik's LPH[6] in F528
  (different DLL). Documented here for st7 for the first time.
- Evidence: `decomp/dll_0x1300040f0_1300040f0_st7.dll.c`, parent
  `decomp/dll_0x130002d80_130002d80_st7.dll.c`.

## st9 - notifier FUN_130006f80, chosen FUN_1300082e0 @ 0x1300082e0 (notify case 0x5e)

- Behavior: the "Processor specific" modmerge registration template. Builds the 0x12-char string
  "Processor specific" in a temporary qvector (reserve 0x13/1, memmove 0x12, NUL at +0x12),
  duplicates it with qalloc_or_throw(0x13)/memcpy, and fills a stack descriptor
  {the case-0x5e argument, qstring{ptr,len,cap}, dword -1, dword 2, dword 3}. It frees the
  temporary, runs a TLS once-guard on 0x13001217c (FUN_1300088a0 wait, FUN_130008c74 init with
  &UNK_130009910, FUN_130008834 publish), and calls ida.dll
  **create_std_modmerge_handlers(&desc, 0x130012140, 0x130012090, 0, 0)**.
- Offsets: descriptor +0 argument, +0x8/+0x10/+0x18 qstring, +0x20 0xffffffff, +0x24 2, +0x28 3;
  handler table 0x130012090; module data 0x130012140; once guard 0x13001217c; init table
  0x130009910; temp qvector at stack -0x58/-0x50/-0x48.
- Trap paths: none - no `interr`/`swi`; allocation failure throws through `qalloc_or_throw`.
- Collision check: 0x1300082e0 has ZERO hits in the report and all evidence files.
- Evidence: `decomp/dll_0x1300082e0_1300082e0_st9.dll.c`, parent
  `decomp/dll_0x130006f80_130006f80_st9.dll.c`.

## st20 - notifier FUN_130002070, chosen FUN_130003374 @ 0x130003374 (notify case 0x60)

- Behavior: the publish/completion half of the one-time init. Takes the SRW lock, increments the
  global init counter, writes it both through the caller's once-flag pointer and into the calling
  thread's TLS slot, releases the lock and wakes all waiters on the condition variable.
- Offsets: counter 0x130009108, once flag 0x130009160 (notifier call site), SRW lock 0x130009170,
  condition variable 0x130009168, per-thread slot `*(TEB:0x58 + __tls_index*8) + 4`. The notifier's
  wait half is 0x1300033e0; after the pair it stores the record {proc+0x78, 0x53, -1} at
  0x130009148/0x130009150/0x130009158 and calls `cvt64_node_supval_for_event(param_3, ..., 1)`.
- Trap paths: none - no `interr`/`swi`; same WakeAll jumptable artifact.
- Collision check: no section of its own. It is described only inside st20's FUN_130002f80
  modmerge section (`procs-body-w72-findings.md`); the wait half is in w71's family note. First
  standalone documentation.
- Evidence: `decomp/dll_0x130003374_130003374_st20.dll.c`, `dll_0x1300033e0_1300033e0_st20.dll.c`,
  parent `decomp/dll_0x130002070_130002070_st20.dll.c`.

## z8 - notifier FUN_130003950, chosen FUN_130002c10 @ 0x130002c10 (notify case 0xf)

- Behavior: the case-0xf message emitter. Builds a temporary qstring from the third argument
  (the name text), then calls FUN_130002600(message-context, &"end of '%s'" @ 0x1300079c8, name)
  which forwards to vtable +0xa8(ctx, code 4, format, va_list) - i.e. it prints
  `end of '<name>'`. If the qstring is empty the shared empty literal at 0x1300079fb is used; the
  temporary is freed with qfree.
- Offsets: stack qstring at -0x28/-0x20/-0x18 {ptr,len,cap}; format 0x1300079c8; empty literal
  0x1300079fb; message code 4; outctx vtable slot +0xa8. Notifier passes
  (proc_state /*unused*/, *param_3 /*outctx*/, param_3[1] /*name*/).
- Trap paths: none - no `interr`/`swi`.
- Collision check: no z8 section. The numeric address is shared with fr's LPH[6] (F458/w11),
  m7700's operand dispatcher (F686, subject at m7700), nec850 (w55) and was on w46's rejected list
  for st7; w73 explicitly noted "z8's notifier case 0xf calls its own 0x130002c10, a different
  function". Different DLL, different body - documented for z8 here.
- Evidence: `decomp/dll_0x130002c10_130002c10_z8.dll.c`, context
  `dll_0x130002600_130002600_z8.dll.c`, parent `decomp/dll_0x130003950_130003950_z8.dll.c`.

## m740 - notifier FUN_130002780, chosen FUN_130003ac0 @ 0x130003ac0 (notify case 0x60)

- Behavior: the acquire/wait half of the one-time init, identical in shape to st7's (above): lock,
  loop on the once flag (0 -> set -1 and return; != -1 -> publish counter into TLS and return;
  -1 -> SleepConditionVariableSRW).
- Offsets: counter 0x130008108, once flag 0x130008160, SRW lock 0x130008170, condition variable
  0x130008168, per-thread slot `*(TEB:0x58 + __tls_index*8) + 4`; completion half 0x130003a54,
  record at 0x130008148/0x130008150/0x130008158.
- Trap paths: none - no `interr`/`swi`.
- Collision check: no section of its own. Named in w28's guard-pair note
  (FUN_130003ac0/FUN_130003a54 around FUN_130003f14) and in w71's family note; the full body was
  never documented for m740.
- Evidence: `decomp/dll_0x130003ac0_130003ac0_m740.dll.c`, parent
  `decomp/dll_0x130002780_130002780_m740.dll.c`.

## m7700 - notifier FUN_130003930, chosen FUN_130001010 @ 0x130001010 (notify case 10)

- Behavior: one opcode-fetch step of the ana/decoder path. Clears the error flag at proc+0x104,
  fetches a byte with insn_get_next_byte: a plain byte is the opcode; 0x42 and 0x89 are two-byte
  prefixes (second byte fetched, opcode = b1<<8 | b2); 0x00 followed by 0xea means a one-byte
  escape that sets insn+0x18 = 0xd and bumps the length insn+0x1a. The opcode is looked up in the
  module's descriptor table (FUN_130001880); a NULL entry returns 0; otherwise the descriptor's
  opcode word is written to insn+0x18 and FUN_130001180(proc, insn, descriptor+4) decodes the
  operands. Returns insn+0x1a (current instruction length).
- Offsets: insn +0x10 byte-stream cursor, +0x18 opcode word, +0x1a length, proc +0x104 error
  flag; descriptor entry {opcode word, dword operands spec at +4}.
- Trap paths: none in the body - no `interr`/`swi`; unknown opcodes fail by returning 0.
- Collision check: no m7700 section. 0x130001010 is a heavily reused numeric address across procs
  DLLs (m740 main decoder F679/w70, st20 F532/w23, cli F552/w30, pdp11 F622/w52, hppa and
  tms320c5 w26, mc6812 w18); m7700's own copy was never documented.
- Evidence: `decomp/dll_0x130001010_130001010_m7700.dll.c`, parent
  `decomp/dll_0x130003930_130003930_m7700.dll.c`.

## Cross-checks

- Six subjects, each a direct callee of its module's slot-[0] notifier (call sites: st7 0x60,
  st9 0x5e, st20 0x60, z8 0xf, m740 0x60, m7700 10).
- Every address was screened against the report and all evidence .md files in both `0x` and bare
  hex form. Only st9 0x1300082e0 has zero hits; the other five have no section of their own and
  their prior mentions are listed per module (numeric collisions with other DLLs are called out
  separately from same-DLL mentions).
- Trap survey: none of the six chosen bodies contains `interr` or `swi`.
- Cross-module twins seen: the TLS once-init wait/publish pair (st7, st20, m740) and the
  "Processor specific" modmerge registration template (st9 here; z8/st20/m740 copies documented
  earlier) - consistent with the shared-source-template pattern of F546/F575/F612.
