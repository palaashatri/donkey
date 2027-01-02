# Parity with IDA Pro and Ghidra: scorecard and roadmap

Donkey's goal past v1.0 is to be a tool a working reverse engineer can use in place of IDA Pro or
Ghidra for everyday work. This file says what that means, how it is measured, where `main` stands
today, and in which order the gaps are closed. The task-level plans are in
[`IDA_GAP_LEDGER.md`](IDA_GAP_LEDGER.md) (gaps G01 to G32).

**This file is a target and a measurement. It is not a capability list.** A row is "Parity" only
when its measure passes in CI on every platform the row claims. Never cite a planned row, here or
in the ledger, as something Donkey does. What Donkey does today is recorded in
[`DESIGN.md` §17.2](DESIGN.md) and [`SUPPORT_MATRIX.md`](SUPPORT_MATRIX.md).

Donkey is far from parity today. Section 3 says where, row by row.

---

## 1. What parity means

Parity is not a feature count. A capability is at parity when a user doing ordinary work does not
have to leave Donkey for it. Each area has one of four levels:

| Level | Meaning |
|---|---|
| **None** | Not present on `main`. |
| **Basic** | Works on the test fixtures or a narrow subset. A real program hits the limits quickly. |
| **Usable** | Works on real programs in the common case. The limits are stated and show as `Partial` or `Unsupported`, never as a wrong answer. |
| **Parity** | The area's measure (section 2) meets its threshold on the reference corpus, on every claimed platform, in CI. |

Two things Donkey keeps even where the reference tools do not have them:

- **Verified output.** The decompiler prints only IR that passed the verifier, and every result
  marked `Complete` on the differential corpus is executed and compared with the compiled code.
  Parity work must not trade this away for coverage. A wider subset that is sometimes wrong is a
  regression.
- **A headless core.** Everything the desktop app does is available from `donkey-cli` and the RPC
  server.

## 2. How parity is measured

A level changes only on evidence. The evidence is, in order of preference:

1. **Ground truth from the build.** Build an open-source program with symbols and DWARF, keep a
   stripped copy, analyse the stripped copy, and compare with the unstripped one. This measures
   function discovery, names, prototypes, types and ranges with no reference tool at all.
2. **Execution.** The differential corpus interprets lifted IR and compares it with the compiled
   function. This is the only accepted proof that a decompiled result is correct.
3. **An open reference tool's output on the same input**: `llvm-objdump`, `readelf`, `c++filt`,
   `gdb`, `lldb`, `dsymutil`, `qemu-user`, and Ghidra (Apache-2.0) run as an external program.
   Running Ghidra in CI is an **[owner decision]** (download size and time); until then it is a
   local comparison recorded in the PR.
4. **Public documentation** of IDA Pro and Ghidra, for what a capability is expected to do. The IDA side is inventoried in [`IDA_FEATURE_INVENTORY.md`](IDA_FEATURE_INVENTORY.md).

Rules for reference tools:

- IDA Pro cannot run in CI, and its files, signatures, type libraries, SDK headers and output
  cannot be committed. It is compared from its public documentation only.
- Ghidra's source and data are Apache-2.0. Comparing with its output is allowed. Vendoring any of
  it (for example SLEIGH processor specifications) is a new dependency and needs the decision in
  G26.
- A measure never depends on a proprietary file. Fixtures are redistributable, with provenance.

**The measured baseline of Donkey on real binaries, with the commands and the reference tool used, is in
[`AUDIT.md`](AUDIT.md). It is the "before" for every row that cites it.

**The reference corpus (R1)** is defined by G20-T1: permissively licensed programs built in CI
from pinned sources, at `-O0` and `-O2`, for x86-64 first and AArch64 second, each as an
unstripped and a stripped binary. Thresholds are proposed in the ledger and fixed by the owner
after the first measured baseline. A threshold is never lowered to make a row pass.

## 3. Scorecard

State on 2026-12-15: the work integrated on 2026-11-13 (ledger rows G09, G10, G12, G14, G15,
G16 and G17), and the changes below. The measured baseline of the audit that began the Wave 1 work is in
[`AUDIT.md`](AUDIT.md) (measured on `main` at `1a92abf`). On 2026-11-14 the goal 1 to 10 work on
branch `claude/funny-meitner-cpc7oc`, merged into `main` with this change, changed the evidence in
rows 4, 6, 7 and 22 as described there. On 2026-11-15 G04-T5 (goto structuring) changed row 7,
and the G22-T0 plan corrected row 8: the CLI records prototype applications, and nothing applies
them to code yet. G21-T2 (call summaries) changed row 6: calls resolve through callees whose own
calls resolve, and Complete is 184 of the 1,986 sampled functions. A later fix found 7 of those
Complete with a wrong meaning (they read thread-local storage as a fixed address), so Complete is 177. On 2026-11-17 G24-T4 (import stubs, GOT and IAT calls, thunks named) changed row 4. On 2026-11-19 the zeroing idiom (a `xor r, r` or `sub r, r` reads no value of `r`), with G21-T7's C library models, changed row 6: Complete is 183. On 2026-11-20 G22-T2 (the musl 1.2.4 type library, and the C parser's constant expressions and bit-fields it needs) changed row 8. On 2026-11-21 G20-T2 (every function of the R1 corpus of real programs, counted) added its numbers to row 6. On 2026-12-15 G27-T1 (`donkey-cli emulate`, partial) changed row 14. The IDA Pro and Ghidra columns are short
summaries from their public documentation; check the current documentation before relying on a
detail. "Gaps" names the ledger entries that move the row.

| # | Area | IDA Pro | Ghidra | Donkey on `main` | Level | Gaps |
|---|---|---|---|---|---|---|
| 1 | Executable formats | ELF, PE, Mach-O and many more; loader SDK | ELF, PE, Mach-O, COFF, DEX, raw, Intel HEX, S-records, dyld shared cache and more | ELF, PE, Mach-O (32/64-bit, fat), raw; relocatable objects; archives listed; Intel HEX, S-records; ELF cores, Windows minidumps; one image out of a dyld shared cache by `--dyld-image` selector (subcache siblings listed, not opened; slide info reported, not applied), kernel collections as one Mach-O image; raw firmware placed by a user memory map (`--memory-map`/`--fwmap`) with a validated Cortex-M vector table (entry from the reset handler) and peripheral/register/interrupt names from a user-supplied CMSIS-SVD subset (`--svd`, no vendor file bundled; synthetic fixture only; Thumb lifting remains G13). Imports are bound across ELF images from the CLI; one image per project in the desktop app | Usable | G15, G30 |
| 2 | Processors: disassembly | Dozens of processor families | Dozens, described in SLEIGH | Full pipeline for x86, x86-64, AArch64. Decode only for 32-bit ARM (A32 and Thumb), RV64GC, MIPS and PowerPC | Basic | G13, G26 |
| 3 | Processors: decompilation | Hex-Rays decompilers for x86, x64, ARM, ARM64, PowerPC, MIPS, RISC-V, ARC | Every SLEIGH processor, through p-code | x86-64, x86-32 and AArch64, a verified subset | Basic | G13, G26 |
| 4 | Analysis of stripped code | Function discovery from prologues, unwind data and heuristics; no-return, thunks, stack analysis | The same, as a pipeline of analyzers | Functions start at the entry point, exported symbols and call targets. x86 and AArch64 jump tables. Import stubs (ELF PLT, `.plt.got`, GOT, PE IAT and thunks) and one-jump thunks are named, and calls print by the import's name (G24-T4). No-return calls: a fixed list of runtime names bound by ELF symbol version, DT_NEEDED or the PE DLL, and same-image functions propagated from them (G24-T3). No prologue scan. The branch seeds functions from the ELF initialisation and termination functions (`DT_INIT`, `DT_FINI`, the init, fini and preinit arrays, `.init` and `.fini`: on R1, 38 of the 109 starts the stripped builds missed are found, in the glibc x86-64 and AArch64 builds alike; the glibc AArch64 builds then miss none and each glibc x86-64 build misses only `register_tm_clones`), the ELF `.eh_frame`, the PE x64 `.pdata` (G23-T1, T2) the Mach-O `LC_FUNCTION_STARTS` table (G23-T3: the four functions of each stripped fixture, where only the entry was found before), Mach-O compact unwind (G23-T3: on stripped fixtures linked without `LC_FUNCTION_STARTS`, 6 of 6 functions found, 3 before), and the Itanium LSDA (G23-T4, partial: a call inside a protected range gets a `landing_pad` CFG edge, and its handler is seeded as a function of its own): own stripped CLI against its symbols 99.8% recall and 99.9% precision; `bash` and `python3.12` against their `.eh_frame` starts 100% and 100%. Baseline on `main` ([AUDIT.md](AUDIT.md)): 85.8% recall on the stripped own CLI, 33.0% to 88.5% against `.eh_frame` | Basic | G23, G24 |
| 5 | Decompiler: correctness | Not machine-checked | Not machine-checked | Every `Complete` result on the differential corpus is executed against the compiled code | Donkey's strength | G20 |
| 6 | Decompiler: coverage of real code | Nearly every function | Nearly every function | Integer and scalar floating-point subset. A direct call to a same-image integer callee carries its inferred arguments and result (x86-64 System V, Win64 and AArch64: arguments are matched to System V, Win64 or AAPCS64 registers, and on Win64 the 32-byte shadow space comes before the stack arguments) when the callee lifts Complete, its own calls resolved the same way up to 8 levels deep (a recursive callee stays `Partial`), and its own code shows that it restores what its caller keeps (the frame check). On x86-64 and AArch64, a call of a C library import to one of ten functions with an executable model, or on x86-64 one of strcmp, strncmp and memcmp when the caller only tests the result against zero (G21-T7: `strlen`, `memcpy`, `strchr` and the like, each checked against the host C library) carries its prototype, and a call of a no-return import with a fixed prototype (`abort`, `__stack_chk_fail`, `exit`, `__assert_fail` and the like, G21-T5) ends its path without keeping its caller `Partial`. A callee that reads a stack argument the call cannot prove, other calls of imports and other calls stay `Partial` (the integer stack arguments it can prove are passed, G21-T3). Packed single/double SSE arithmetic and moves lift as whole 16-byte values on x86-64 since G08-T3 stage 3 and print as intrinsic forms (`v_add_ps(a, b)` over a `__m128` type; G08-T1, Partial for the MXCSR rounding reason like scalar FP, checked bit for bit against the compiled code on the Windows GCC host), as do packed integer moves and wrap-around add/subtract at 8/16/32/64-bit lanes (whole at their lane width, printing `v_add_epiNN`); the `movq`/`movd` lane moves and the `pshufd`/`punpck` shuffles and unpacks still lift lane-wise (G08-T2, Complete), on the stage 1-2 whole-cell register file. Saturating add/subtract (`paddsb`/`paddsw`/`paddusb`/`paddusw`, `psubsb`/`psubsw`/`psubusb`/`psubusw`), the multiplies `pmullw`/`pmulld`/`pmuludq`, the compares-to-mask `pcmpeqb`/`pcmpeqw`/`pcmpeqd` and `pand`/`por`/`pxor` with a memory source lift as whole 16-byte values printing intrinsic forms (`v_adds_epi8`, `v_mullo_epi16`, `v_mul_epu32`, `v_cmpeq_epi32`; G08-T2 remainder slice, Complete, 42 packed corpus functions), while the saturating horizontal forms, `pmaddubsw` and `pmulhrsw` stay Unsupported. Their VEX forms (`vpaddsb` and the other saturating forms, `vpmullw`/`vpmulld`/`vpmuludq`, `vpcmpeqb`/`vpcmpeqw`/`vpcmpeqd`, `vpand`/`vpor`/`vpxor`) lift at widths 16 and 32 as well (G08-T2 VEX remainder slice, Complete, hand-encoded proof since the corpus has no VEX codegen). The high multiplies (`pmulhw`/`pmulhuw`), `pmaddwd`, `pcmpeqq`, `pandn`/`vpandn` and horizontal `phaddw`/`phaddd`/`phsubw`/`phsubd` lift whole at widths 16 and 32 (G08-T2 high-multiply slice, Complete, 52 packed corpus functions). The packed shifts (`psrlw`/`psllw`/`psraw`, `psrld`/`pslld`/`psrad`, `psrlq`/`psllq`, `psrldq`/`pslldq`) and `pshufb` lift as whole 16- or 32-byte values (legacy and VEX forms, printing `v_srl_epi16`, `v_sra_epi32`, `v_srl_si128`, `v_shuffle_epi8`; G08-T2 shifts slice, Complete, 55 packed corpus functions; counts past the lane width shift to zero or the sign fill, never masked). Re-counted on the Windows GCC host, the -O3 integer corpus (3,340 instructions by objdump, unchanged) now lifts all 36 of its packed integer arithmetic instructions (`paddd` 31, `psubd` 1, `pmuludq` 4), both `pcmpeqd` and all 19 of its packed shifts (`psrldq` 13, `psrlq` 5, `psrld` 1); its five vectorised loops have no Unsupported instruction left and still stay Partial, now only for their undetermined return register, so the row's level does not move. Since G08-T3 stage 4 the VEX-encoded three-operand forms of that packed FP and packed integer arithmetic and the VEX packed moves lift as whole 32-byte values (`vaddps` over `ymm`, `vmovups` YMM load/store, a VEX.128 write zeroes the upper lane, `vzeroupper` a no-op on values; the other VEX forms stay Unsupported), and `__m128`/`__m256` arguments and results by value are seeded and read back whole (System V `ymm0`/`ymm1` arguments, one `ymm0` result), checked bit for bit against the hand-encoded native instructions on the Windows GCC host with the 26 packed corpus statuses unchanged; no other SIMD. Varargs only as the integer arguments of a printf-family constant format (G21-T4). Baseline on `main` at `1a92abf` ([AUDIT.md](AUDIT.md)): Complete 11.0%, InvalidIR 25.8%. Now, on 1,986 fixed sampled functions: 0 InvalidIR, 0 Unsupported, Complete 183 (9.2%). On R1 (G20-T2, every function of 13 builds of zlib, Lua and SQLite, counted not executed; [SUPPORT_MATRIX.md](SUPPORT_MATRIX.md)): on `main` at `3530b46`, Complete 1,269 of 8,406 on x86-64 (15.1%) and 839 of 7,450 on AArch64 (11.3%); with AArch64 calls resolved (G21-T1/T2 for AAPCS64), 1,086 of 7,450 on AArch64 (14.6%), with the C library models on AArch64 (G21-T7 for AAPCS64), 1,130 (15.2%), and with no-return calls resolved (G21-T5), 1,182 of 7,450 on AArch64 (15.9%) and 1,273 of 8,406 on x86-64, and with the stack-protector canary modelled on x86-64 ELF (G21-T8) and sign-only strcmp, strncmp and memcmp models (G21-T7), 1,349 of 8,406 on x86-64 (16.0%); 0 Unsupported or InvalidIR; the first reason of 10,858 of the 13,351 Partial functions is a call with no modelled ABI | Basic | G20, G21, G01, G08 |
| 7 | Decompiler: readability | Merged variables, `for` loops, simplified conditions | Similar | Register aliases merged, copy propagation, `do`/`while`, `break`, `continue`; `for` for a counter set just before the loop and stepped by a constant at the end of its latch (a register, or a memory slot at `-O0`), and for guarded `do`/`while` loops from `-O2`/`-O3` when the entry guard matches the latch test or provably implies it on entry (Windows MinGW GCC 16.2 corpus `c_*`: `-O0` 4→4, `-O2` 0→7 of 10 `do`/`while` loops including `c_sum_array`, `-O3` 0→3 of 5; `-O3` vectorised `while (1)` loops with `goto` scalar tails do not); DWARF names at `-O0`. Before G04-T5, 49.6% (985) of a 1,986-function fixed sample were labelled (not structured), under the 52% bar: 106 irreducible functions that node splitting leaves irreducible and 879 reducible shapes the structurer and fallback reject. With G04-T5, no function of that sample is printed as labelled blocks: 1,073 print without a goto and 913 with gotos (13,758 gotos after W1b copies small blocks in place of gotos and prints two tests as one `&&` or `\|\|` condition, 15,712 before; the largest function has 385; the 1,986-function Ubuntu sample was not re-measured for the guarded `do`/`while` `for` change on Windows). Every printed structure is checked edge by edge against the IR. The gotos are the open gap: most go to a block that is already printed, and reducing them was decided on 2026-11-17 (section 5): small blocks are copied and compound conditions recovered (W1b, done). Measured in [`AUDIT.md`](AUDIT.md), goal 8 and W1 | Basic | G04 |
| 8 | Types | Type libraries for the major platforms; struct, enum and union editors; propagation | Data type archives, C parser, Data Type Manager; propagation | Type store, bounded C declaration parser, prototype applications recorded from the CLI (the decompiler uses a library prototype to type the calls through its import stub, below; user, DWARF and PDB applications do not type calls), struct layouts behind pointer arguments. One type library generated from the musl 1.2.4 headers and shipped (G22-T2); its prototypes are applied to the import stubs of x86-64 Linux musl programs where the import is shown to bind to musl, and shown by the CLI (G22-T3); there is no library for glibc. Calls through those stubs print the prototype's integer and pointer arguments and result on x86-64 System V, labelled and Partial (G22-T4: 14,656 calls in 3,795 of 13,407 functions of six Alpine 3.18 (musl 1.2.4) programs) A Types panel lists a project's type store, shows a type's declaration and ABI size/alignment, and sets a type on a selected local with undo; the store itself is not edited from the UI | Basic | G05, G22 |
| 9 | Debug information | DWARF, PDB | DWARF, PDB | DWARF 2-5; PDB 7.00 for C structs, enums, C++ classes with non-virtual bases, vfptrs and methods, procedures and globals; separate debug files, `.dSYM` lookup, compressed DWARF. A class with virtual bases is reported and left out, and `LF_DERIVED` lists are read but untested | Usable | G06 |
| 10 | Library function identification | FLIRT signatures, Lumina | Function ID, BSim | A signature format, a matcher with naming rules, and a generator for x86-64 and AArch64 ELF objects and shared objects, x86-64 PE COFF objects and archives (import libraries included). One shipped set (musl 1.2.4): it names 34 of 67 known functions of a static musl program and none wrongly. Not wired into the desktop app | Basic | G09 |
| 11 | C++ | Demangling, RTTI, vtables, exception handling | The same | Itanium and MSVC demanglers (both partial); Itanium RTTI and vtables for ELF and MSVC RTTI for x86/x64 PE, virtual bases included; virtual calls through a proven vtable slot named in the decompiler (the call stays indirect); readable names and a Classes window for the image's RTTI in the desktop app. No call-site resolution; the Itanium LSDA call-site table is read (G23-T4, partial: handler code is lifted as its own function and exception semantics are not modelled). no Itanium virtual bases, no vbtable offsets | Basic | G10, G23 |
| 12 | Other language runtimes | Objective-C metadata; Swift, Rust and Go support | Objective-C, Swift, Rust and Go support | Go discovery, Rust and partial Swift demangling: function starts and names from the pclntab (`.gopclntab` on ELF, `__gopclntab` on Mach-O; the 1.2, 1.16, 1.18 and 1.20 layouts) seed stripped Go binaries (G25-T1: on stripped Go 1.23.0 fixtures, every `go tool nm` text symbol but the `runtime.text`/`runtime.etext` markers; build information (Go version, module path and version, build settings; dependency lines not surfaced) is parsed from the named ELF/Mach-O build-info sections and shown by `donkey-cli info`). No PE table location, no Go-specific lifting. Rust demangling only (G25-T2, partial: legacy and v0 names; a versioned v0 name is refused; no Rust-specific lifting or metadata). Swift `$s`/`$S` demangling subset (G25-T4): 50 of 50 docs-derived corpus pairs match (18 transcribed from swiftlang/swift `manglings.txt`, 32 constructed from the ABI Mangling document; no local `swift demangle` verification — no Swift toolchain on the generating host), tried last. Objective-C metadata (G25-T3): class-list, method-list (absolute and relative), category-list and selref reading seeds and names `-[Class selector]`/`-[Class(Category)selector]`/`+[Class selector]` methods in Mach-O images, checked on synthetic hand-built x86_64/arm64 fixtures (no `llvm-objdump` on the generating host); chained-fixup images refused whole; a direct call to a named `objc_msgSend` stub whose selector register provably holds a selref slot's contents in the same block gets a data xref to that slot (synthetic fixtures), while `objc_msgSendSuper`/indirect sends and receiver-to-method association are not done. Swift metadata stays out | Basic | G25 |
| 13 | Debugger | Local and remote debuggers for Windows, Linux and macOS; GDB remote, WinDbg and others | GDB, LLDB and dbgeng connectors; recorded traces | Native on Linux x86-64 and AArch64 and on Windows x64. Hardware watchpoints on Linux x86-64 and conditional breakpoints on Linux (library and CLI). A GDB remote protocol adapter in the library (gdbserver, qemu -g, lldb-server; G14-T1, partial, not in the CLI or UI yet). No macOS, FreeBSD or Windows on Arm | Basic | G14 |
| 14 | Emulation | Appcall, Bochs, plugins | P-code emulator | `donkey-cli emulate` interprets one function's lifted verified IR over a copy of the image's bytes: positional arguments, named register presets and `--map` inputs, bounded steps/stack/memory, the final registers and changed bytes read back, and a diagnostic stop at anything unmodelled (G27-T1: `Emulation.*`, `DecompilerCorpus.EmulationMatchesTheOracle`, `cli.emulate_*`). G27-T2 (partial) adds an opt-in writable image copy (stores land in the copy; the file bytes are never written), a bounded free-less stub heap (CLI default 1 MiB, at most 64 MiB) with deterministic bump addresses for import hooks, and import hooks after the library-model and callee-IR paths (the CLI's `--import-return` answers an unresolved import by name or address with a fixed value, matched before running); an unhooked or declined import still stops with `ir.eval_call`, and no value is invented. G27-T3 (partial) adds the desktop Emulate panel in the Decompiler view (Navigate and palette entries too): the selected function is lifted, verified (unverified IR refused) and emulated on a scheduler thread with typed register presets (others zero), a step cap, the writable-image copy and stub heap, and the outcome, final registers and changed bytes are shown; "Store as comment" keeps the provenance (`emulation: returned return=0x.. steps=N` / `emulation: stopped code=.. steps=N`) as an ordinary project annotation, and "Define written data" writes `1:<count>` when the file-backed writes form one range (`ui.script_emulate` proves the comment round-trip on x86-64; the data path is implemented but not script-proven, and the panel has no positional arguments, mapped inputs or import returns). G27-T4a (partial) adds emulation from a debugger stop in the library and CLI: `emulate_from_stop` (`debug/emulate_start.h`) captures a stopped target's canonicalized registers, flag bits and a bounded stack copy (read only, never written or resumed), starts the lifted IR at the stop's PC translated to a statement boundary, and refuses a non-zero ASLR delta with an absolute in-image operand (`emulation.address_space` -- operands are never guess-adjusted) while register/stack code under a delta runs over memory built at runtime bases; `debug launch --emulate-at-stop` emulates the first stop at a statement boundary and nests the outcome in the debug document (`Emulation.FromMockStop`, `Emulation.AddressSpaceRefusalAndRuntimeSpaceUnderDelta`, `cli.debug_launch_emulate_mock_json`, `NativeDebug.EmulatesFromARealStopWithoutTouchingTheTarget`). G27-T4b (partial) adds the desktop "Emulate from stop" action (Debugger panel button, plus Navigate-menu and palette entries, enabled only while the target is stopped): it runs T4a's capture on the emulation scheduler from the controller's published snapshot registers, reading the stack through `DebugController::read_memory` on the controller thread, starts the stop's function at the stop's static PC, and shows the outcome and the capture's refused registers and runtime-space flag with the core's diagnostics verbatim (`emulation.target_not_stopped` when not stopped, `emulation.address_space` under a delta); a from-stop result stores through the T3 comment/data paths (`ui.script_emulate_stop` proves the not-stopped refusal on every host and a real breakpoint stop's capture, target still stopped afterwards, behind the native-debugger gate; the from-stop comment store itself is not script-proven, because at that ASLR stop the core outcome is the `address_space` refusal) | Basic | G27 |
| 15 | Scripting and API | IDAPython, IDC, C++ SDK | Java and Python scripts, headless analyzer | JSON-RPC server (34 methods: reads, decompile with project renames, local names and local types, the verified IR as `donkey.ir.v2` JSON (G31-T3), make code/data/string, undefine, function edits, bookmarks, bytes and session patches with export to a new file, searches, type list/read-back/apply/clear; writes need `--project --allow-write` and boundary writes re-analyse in the same session), batch mode (single script, and directory batch with a script before and after each file's analysis, G31-T4), optional Python client with a typed wrapper per method, optional stdlib-only MCP stdio adapter over all 34 `serve` methods (G37 #259, read-only by default), C ABI plugins. The desktop Script Console runs the same dispatch against the live session off the render thread (G31-T2, partial: `ui.*` navigation and enqueue-only `debug.*` with consent-gated launch are live-only; the type-store methods refuse live and script-staged patches are session-local); no embedded interpreter | Basic | G31 |
| 16 | Interactive editing | Make code and data, arrays, strings, structures; rename and retype anywhere | The same | Make code, data and undefine with undo; arrays and strings as data ranges, and a user-defined string prints as a literal in the decompiler; rename, comment, bookmark, function boundaries, local names renamed from the decompiler (F2), and local types for parameters and frame slots (CLI, RPC and desktop, shown in the decompiler). No register locals, no inline listing rows | Basic | G12 |
| 17 | Desktop views | Many views and search kinds, command palette | Many views, configurable tools | Overview, sections, functions, disassembly, graph, decompiler, hex editor, strings, xrefs, bookmarks, debugger, diagnostics; a command palette; search for bytes, immediates and regular expressions; symbols; a cross-reference graph; classes; synchronised disassembly/hex/decompiler/graph views on one selection; a theme editor for the built-in theme's colour tokens and font scale, persisted beside the dock layout | Basic | G17 |
| 18 | Patching | Byte patches; assembling an instruction | Byte patches; instruction assembler | Byte patches with original-byte checks and export to a new file. No assembler | Usable (bytes) | G29 |
| 19 | Diffing and version tracking | Lumina; third-party BinDiff and Diaphora | Version Tracking, Program Diff, BSim | CLI function matching between two images (`donkey-cli diff`, G28-T1): masked hashes, instruction fingerprints and call-graph/CFG structure, with ambiguity reported and never guessed, plus an asynchronous desktop Diff view (no cancellation inside `diff_images` yet). Carrying of renames, comments, bookmarks, local names and type applications into a new build in the same project (`donkey-cli project carry`, G28-T2): dry run by default, one transaction on apply, existing work never overwritten, function/code/data annotations never carried, interior/local/DataSlot items only for identical pairs, with the JSON review report as provenance and no schema change | Partial | G28 |
| 20 | Collaboration | IDA Teams | Ghidra Server shared projects | Single-user SQLite projects with crash-safe backup and restore | None | G32 |
| 21 | Managed code and other containers | Dalvik, .NET and more | DEX, Java class files and more | None | None | G30 |
| 22 | Scale | Tuned for very large binaries | Tuned for very large binaries | Files of 64 MiB and more are memory-mapped; generated programs up to 80,000 functions and one real 123 MB library benchmarked. A first bounded incremental re-analysis (G16-T2) re-walks 0–2 of 20,084 functions after a seed edit on the generated benchmark (about 1.4× wall time; a data edit saves nothing there), with full fallback on any doubt. Since the goal 1 to 10 work, the CFG block bound follows the decoded instruction count (with a floor of 200,000); the AArch64 cross build of donkey-cli has 0 functions Unsupported (was 745). The stripped 8.3 MB own CLI analyses in 2.15 s and 645 MiB peak RSS ([AUDIT.md](AUDIT.md)) | Basic | G16 |
| 23 | Signed releases | Signed installers | Unsigned archive | Packages for four operating systems; ad-hoc signed `.app`, unsigned `.exe` | Blocked | G18 |
| 24 | Accessibility | Platform accessibility APIs | Java accessibility | Keyboard-only use; no screen reader | Blocked | G19 |

## 4. Roadmap

The order is by leverage: what makes the most functions of a real program readable first. Inside a
wave, among the tasks that are TODO with their dependencies DONE, take first the one that moves the
measured numbers most, and between tasks of equal effect the first in ledger order (AGENTS.md, "Highest
leverage first"). A wave is not a release.

**Wave 1. Every function decompiles to something useful.**
G20 (measure real programs first, so the rest is ordered by evidence), then G21 (call arguments
and results), G24 (function discovery, no-return, stack depth), G23-T1 to T3 (unwind tables as
function seeds), and the open parts of G04, G05 and G01.

**Wave 2. Names and types appear without the user typing them.**
G09 (library signatures), G22 (type libraries), the open parts of G10 and G06, G23-T4 and T5
(exception tables), G25 (Go, Rust, Objective-C, Swift).

**Wave 3. Breadth.**
G26 (the processor strategy decision), then G13 lifting, G08 (SIMD), G15-T2 (several images in one
project), G30 (more containers).

**Wave 4. Dynamic analysis.**
G14 (remote targets through the GDB remote protocol first, then the missing hosts), G27
(emulation).

**Wave 5. Workflow.**
G12, G17, G31 (scripting inside the app and full API coverage), G29 (assembler), G28 (diffing),
G32 (collaboration).

**Always.** G16 (scale) is measured on every wave: a feature that makes analysis of a large binary
unusable is not done. G18 and G19 wait for the owner.

## 5. Owner decisions that gate parity

These are not for an agent to settle. Stop and report when a task needs one.

| Decision | Blocks | Options are written in |
|---|---|---|
| Processor strategy: hand-written lifters, SLEIGH specifications, or both | Rows 2 and 3 beyond three or four ISAs | G26 |
| Thresholds for the measures, after the first baseline | Calling any row "Parity" | G20, G24 |
| Running Ghidra as a reference in CI | Row-by-row comparison in CI | Section 2 |
| Assembler: LLVM MC, a small own encoder, or SLEIGH | G29-T2 | G29 |
| Scope of managed code (DEX, Java, .NET, WebAssembly) | G30-T4 and T5 | G30 |
| Collaboration model | G32 | G32 |
| Signing certificates; accessibility waiver | Rows 23 and 24 | G18, G19 |

Decided by the owner on 2026-11-17 (the owner asked for the options that make the product the most
complete without weakening `Complete`; the reasons are in the ledger next to each option):

| Decision | Chosen | Recorded in |
|---|---|---|
| No-return propagation | On by default, from proven marks only, bounded | G24, owner decision 1 |
| Pseudocode name of an import call | `abort();` (valid C); lists, call graph and xrefs say `abort@plt` | G24, owner decision 2 |
| Complete with a no-return call | Yes, when it has at least one returning path and every returning path is executed and agrees with the compiled code; with no returning path it stays Partial | G24, owner decision 3 |
| Binding a no-return name to its provider | Both: the ELF symbol version when present, else DT_NEEDED against fixed runtime SONAMEs; the static assumption is accepted and recorded in provenance. Since 2026-11-18 the binding is proven instead: the libraries the loader would load are read and each reference is looked up by glibc's rules; an unfindable library leaves the call unmarked. Analysis does not read the environment (`LD_PRELOAD`, `LD_LIBRARY_PATH`): a user who runs the program with them passes the same directories with `--library-path` (and preloads in the sysroot's `/etc/ld.so.preload`). Where the loader's choice cannot be known from the files (the working directory, hardware-specific copies, two default directories), the call stays unmarked | G24, owner decision 4 |
| Goto reduction | Thread gotos through jump-only blocks, copy small shared blocks (bounded), recover `&&`/`\|\|` | G04-T5 (W1b), `AUDIT.md` W1 |
| Header sources for type libraries | Permissive sources only: musl (MIT) first, FreeBSD (BSD, per file), MinGW-w64 files whose own licence is permissive, MIT win32metadata through a separate reader task; a preprocessor may run at build time; no LGPL or GPL headers; hand-written declarations only where a permissive source has a gap, citing the standard | G22-T2 |

## 6. Keeping this file true

- The PR that moves a row updates this scorecard, the ledger row, `SUPPORT_MATRIX.md` and
  `DESIGN.md` §17.2 together.
- The "Donkey on `main`" column describes `main` only. Work on a branch does not count.
- Update the date at the top of section 3 whenever a row changes.
- If a reference tool gains a capability that matters, add a row and a ledger gap. Do not delete a
  row because it is hard.