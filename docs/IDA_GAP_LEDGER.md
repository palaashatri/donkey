# IDA Pro gap ledger and plan

What Donkey lacks before it can be compared with IDA Pro, and a plan to close
each gap in tasks small enough for one pull request each. It is written for
coding agents, including ones that need explicit direction: every task says
which files to touch, which tests prove it, which commands to run, and when
it is done.

- **Baseline (2026-10-31):** M0-M11 are met for the claimed features, and 23 of
  the 26 acceptance projects pass. The release-candidate scope is in
  `docs/DESIGN.md` §17.2, and measured results are in `docs/SUPPORT_MATRIX.md`.
- **Not a claim:** this file plans work. Nothing here is implemented until its
  row says DONE with evidence. Do not cite this file as a capability anywhere.
- **The goal is parity with IDA Pro and Ghidra** for everyday work.
  `docs/PARITY.md` has the scorecard (where `main` stands, area by area), how
  parity is measured, and the order of the work. G01 to G19 are planned task
  by task in section 5. G20 to G32 (section 5a) are planned at gap level, and
  each starts with a task that writes its detailed plan.

Read sections 1-3 before taking any task.

**Open-PR hostile review (2026-12-12).** An adversarial review of the open
main-based PRs (164, 168, 169, 171, 194, 205, 206, 210, 211, 213, 221, 223,
224), read against each format/ABI ground truth, found five blocked and
eight mergeable with notes. Blocked: #169 (dyld cache fileoff convention
inverted vs the stated invariant; image-info `size`/`vmOffset` unchecked;
total path bytes unbounded), #171 (Stage A pairs on CRC32 alone; Stage C
quadratic over call chains), #194 (does not compile on macOS at head;
`raw_write` corrupts neighbouring page protections; Mach port leak), #206
(DWARF dedup key (name, size, kind) merges distinct same-name types;
merged-table validation can fail the whole import), #224 (AArch64 probe
clobbers `x24` before the call; return-register lookup hardcodes `rax`).
Mergeable with notes: #164 (per-call memory snapshot does not bound nested
work; unwritten registers read as 0 instead of failing; `r8w`/`r8b`
preset widths), #168 (zero-length legacy element demangles to the empty
string; Rust-vs-C++ hash ambiguity claim needs qualifying), #205 (`cmp wN`
index width unchecked against the succeeding `xN` table load), #210
near-clean (`%S`/`%C`/`%b` and `__fscanf_chk`/`__sscanf_chk` unmodelled),
#211 (needs rebase + clang-format), #213 ("by id" can confuse same-name
structs; per-frame deep copies; selected id persists across documents),
#221 (combined in-text + gap/data-pointer fixtures untested), #223 (merge
into the current G20 row; CI bytes not measured). Every one of these PRs
was also CONFLICTING against the then-current `main`, so each merge still
needs a rebase and green CI.

---

## 1. Rules (non-negotiable)

These come from `AGENTS.md` and `docs/DESIGN.md`. Breaking one makes the PR
wrong even if CI is green.

1. **Never fake a result.**
   - Never print pseudocode by string formatting or from a language model.
     The decompiler prints only IR that passed `verify_ir`.
   - Never return a hard-coded value to make a test pass.
   - Never mark something Complete that you did not verify. If you are
     unsure, mark it Partial and say why in a note.
2. **Never weaken a test to get green.**
   - Do not delete, skip, disable or loosen an assertion, a
     `PASS_REGULAR_EXPRESSION` or a threshold.
   - Do not add `GTEST_SKIP` for a platform where the feature is claimed.
   - If a test fails, the code is wrong until you prove the test is wrong.
     If the test is wrong, explain why in the PR description.
3. **Untrusted input.**
   - Every reader of file bytes (PDB, signature files, demangler input,
     RPC messages) is bounds-checked with `donkey/core/checked.h` and returns
     `Result<T>` with a stable diagnostic code.
   - No recursion without a depth limit, and no allocation sized from file
     data without a cap.
   - Add a fuzz target for every new parser (see `fuzz/fuzz_binary.cpp`).
4. **Licences.**
   - Allowed: MIT, BSD, Apache-2.0, zlib, Boost, public domain. No GPL, LGPL
     or AGPL code or libraries. For example, Keystone (GPL-2) and libiberty's
     demangler (LGPL) are forbidden.
   - Do not copy code, signature files, type libraries or SDK headers from
     IDA, Hex-Rays, Binary Ninja or any closed tool.
   - You may read public format specifications and documentation. Implement
     from the specification in your own words.
   - Record every new dependency in `THIRD_PARTY_NOTICES` and the SBOM
     template `packaging/sbom/donkey.spdx.json.in`. The `sbom.valid` test
     checks the SBOM.
5. **Architecture.**
   - The headless core (`src/`, `include/donkey/`) never includes SDL or
     ImGui. The `deps.core_has_no_ui_links` test enforces this.
   - UI code never parses binaries or writes SQL.
   - No file I/O or analysis on the render thread.
   - Source lists are explicit in `CMakeLists.txt`; `GLOB_RECURSE` is not
     allowed.
6. **Project database.**
   - A schema change bumps `PRAGMA user_version` in `src/project/project.cpp`
     and adds a migration from every older version.
   - Add a test that opens a project saved by the previous version.
7. **Honesty in docs.**
   - The PR that changes what Donkey can do also updates:
     - `docs/SUPPORT_MATRIX.md`
     - the truth table in `docs/DESIGN.md` §17.2
     - this ledger's row
   - State what is not done in the same sentence as what is done.
8. **One task per PR.**
   - Branch name: `agent/<area>/<task-id>-<topic>`, e.g.
     `agent/ir/G01-T1-float-ops`.
   - Never push to `main`.
   - Do not combine tasks. A small, finished, tested PR is worth more than a
     large, half-working one.

## 2. How to take a task

1. Pick, among the tasks of the current wave in section 5 whose status is TODO and whose
   dependencies are all DONE, the one that moves the measured numbers most (AGENTS.md,
   "Highest leverage first"); between tasks of equal effect, take the first in this ledger's
   order. Inside a gap, its **[ground truth]** and **[oracle]** tasks still come first, as
   "Measure before you build" says: they are what the effect is measured with, and the
   differential corpus checks **[oracle]** tasks automatically.
2. Read every file the task lists before editing. Read the tests next to them.
3. Write the tests first, from the task's "Tests" list. Run them and see them
   fail.
4. Implement. Keep the change inside the files listed unless you must touch
   another. If you do, say why in the PR.
5. Run the full verification in section 3. All of it.
6. Update the docs listed in rule 7, and set the task's status to DONE with
   the test names.
7. Open the PR with the template in section 6.

Stop and report instead of guessing when:

- a test cannot pass without breaking a rule
- you would need a dependency that is not on the allowed list
- the task needs a decision marked **[owner decision]**
- CI fails on a platform you cannot reproduce, after two attempts. Put the
  log excerpt in the PR.

## 3. Verification commands

Run these on Linux before every PR. Each must end with 0 failures.

```bash
cmake --preset headless-linux
cmake --build --preset headless-linux --parallel
ctest --preset headless-linux --output-on-failure --parallel 8
```

```bash
# Clang as well, because macOS and Windows on Arm use it:
cmake -S . -B build/clang-headless -G Ninja -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ -DDONKEY_BUILD_UI=OFF -DDONKEY_WARNINGS_AS_ERRORS=ON
cmake --build build/clang-headless --parallel
ctest --test-dir build/clang-headless --output-on-failure --parallel 8
```

```bash
# Desktop and UI scripts (needs Xvfb):
cmake --preset dev-linux -DDONKEY_UI_SMOKE_TEST=ON
cmake --build --preset dev-linux --parallel
XDG_RUNTIME_DIR=/tmp/xdg xvfb-run -a -s "-screen 0 1600x1000x24" ctest --preset dev-linux --output-on-failure --parallel 4
```

```bash
# Formatting, exactly as CI checks it:
python3 -m pip install clang-format
find include src apps tests -type f \( -name '*.h' -o -name '*.cpp' \) -print0 | xargs -0 clang-format --dry-run --Werror
```

```bash
# Decompiler corpus counts (after the headless tests):
cmake -DREPORT=build/headless-linux/tests/decompiler-corpus-report.json -P cmake/checks/corpus_summary.cmake
```

For any change to the AArch64 lifter or decoder, also run the aarch64 build
under qemu. The steps are in section 7.

---

## 4. The ledger

Status values:

- **TODO**
- **IN PROGRESS (branch)**
- **DONE (evidence: test names, CI run)**
- **BLOCKED (reason)**

P0 is the most important, P3 the least.

| ID | Gap | IDA Pro | Donkey today | P | Status |
|---|---|---|---|---|---|
| G01 | Floating point (x86 SSE scalar, AArch64 FP) | Decompiles float/double code | The IR has exact floating-point operations (G01-T1). x86-64 scalar SSE (G01-T2) and the AArch64 scalar `s`/`d` forms, including `fmadd`/`fmsub` (G01-T3), lift to them. Packed FP arithmetic and moves lift lane-wise on x86-64 and are Partial for the MXCSR reason (G08-T1); other packed and vector forms stay Partial (G08) | P0 | IN PROGRESS (T1 and T2 DONE; T3 verified under qemu-aarch64 with GCC, and not yet verified with Apple Clang or on CI runners) |
| G02 | x86 integer gaps | Full integer semantics | Complete for the x86 integer gaps: adc/sbb, double-width mul/div, bit operations, bsf/bsr, flags across blocks (G02-T1 to T4) | P0 | DONE (G02-T1 to T4) |
| G03 | AArch64 integer gaps | Full | Complete for the AArch64 integer gaps (G03-T1 to T4). The Partial corpus functions left are FP and SIMD, owned by G01 and G08 | P0 | DONE (G03-T1 to T4) |
| G04 | Decompiler readability | Clean C with merged variables, `for` loops, simplified conditions | Register aliases merged (T1); copy propagation and dead-register removal (T2); one-block loops as do-while, break, continue and integer negation (T3, partial); a while loop whose counter is set just before it and stepped by a constant at the end of its latch prints as `for` (T3, unit-tested; O0 counted loops with counters in memory print as `for` (`c_sum_array`)); guarded `do`/`while` loops from `-O2`/`-O3` print as `for` when the guard matches the latch test (folded into the `for`) or proves it holds on entry (guard kept outside) with no `continue` skipping the step and a provably dead-after-step constant `add`/`sub` step (T3, partial: on Windows MinGW GCC 16.2, `for` counts move 4→4 at `-O0`, 0→7 of 10 `do`/`while` loops at `-O2` including `c_sum_array`, and 0→3 of 5 `do`/`while` loops at `-O3`, 0 `oracle_rejections`; `-O3` vectorised `while (1)` loops with `goto` scalar tails such as `c_sum_array` do not); parameters and frame slots take their DWARF names at -O0 (T4) Default rules also copy bounded chains of small blocks (four blocks, eight statements) and recover joins after a returning arm (synthetic evidence; corpus numbers unchanged). Override store, stack-string recovery and decompiled-text search exist in the library only, with no CLI or desktop caller and overrides not applied or saved. | P0 | IN PROGRESS (T0, T1, T2, T4 DONE; T3 PARTIAL; T5 DONE (goto reduction W1b decided 2026-11-17 and done: small-block copies and compound conditions): no function of the 1,986 list is printed as labelled blocks, 913 are printed with gotos (13,758 gotos since the library scope of G24-T3 (#76); 13,713 at `e49d58f`, CI run 44264049339, and 15,712 on `main` before W1b), see G04-T5. Structuring (goal 8, merged): loops are natural loops, a reverse-postorder copy is structured when the layout fails, and `if (c) break;` prints. Dominator-tree fallback structurer, bounded copies of return blocks, and node splitting of irreducible functions are in. Measured labelled share on the fixed 1,986-function sample before T5: 49.6% (985; bar 52%, met); with T5, 0. 106 irreducible functions remain (measured before the loop copies of the split fallback); a split function is now structured when a loop it leaves with two entries is small: the fallback on a split prints a second entry to a loop as a copy of it (at most 16 statements per loop, 64 per function, follow a return block), unit-tested (`Ir.IrreducibleControlFlowIsStructuredByACopiedSecondEntryLoop`, `Ir.SplitsAnIrreducibleFunctionIntoAReducibleOne`, `Ir.ASecondEntryLoopCopiesUpToTheCopyBound`), and the fixed 1,986 list was not re-measured for it on a Windows host. Not done: switch terminators in the splitter, and the remaining region shapes; under the default goto-reduction rules, interior switch-case edges targeting the switch join also fold into `break;` (`GotoSwitchBreak.*`; the recorded 1,986-function counts are unchanged until re-measured and other goto shapes remain open); see docs/AUDIT.md) |
| G05 | Type system and user types | Type libraries, struct/enum editing, propagation | The type store with validation and ABI sizes (T1: DWARF types are attached to a project on import, deduplicated across compilation units and with unrepresentable types skipped and reported); a bounded C declaration parser (T2); applying a prototype to recovered code (T3: `apply_prototype` and its tests; no CLI or decompiler path calls it), with types flowing through copies, loads, nested pointer members and frame slots across blocks on x86-64 and AArch64; project type add, list and apply in the CLI, and a desktop Types panel that lists the store, shows a type's declaration and ABI size/alignment, and sets a type on a local with undo (T4, CLI and local-type UI; the store is not edited from the UI, and the decompiler does not read the applied types) | P0 | IN PROGRESS (T1 DONE; T2 DONE; T3 DONE (the AArch64 spilled parameter covered by a unit test; its corpus leg has not run); T4 PARTIAL: CLI, Types panel and local-type undo/redo done, type-store editing from the UI TODO) |
| G06 | PDB (Windows debug info) | Full | PDB 7.00 read: the MSF container, PDB info, modules, procedures, globals, the struct, class, union and enum types with their instance fields, base classes, vfptrs and vftable shapes, member functions, pointers, arrays, modifiers and procedures; mapped into the type store with provenance Pdb (`types_from_pdb`). Enumerators are read with their values (LF_ENUMERATE). A class with a virtual base class is reported and left out (its offset is not fixed); `LF_DERIVED` lists are read but no fixture contains one | P1 | IN PROGRESS (T1 to T3 DONE for C structs, enums and C++ classes with non-virtual bases, from the MSVC fixture; virtual-base layouts are left out and `LF_DERIVED` is untested) |
| G07 | Separate debug files (.dSYM, debuglink, build-id, compressed DWARF) | Full | Separate debug files by build-id and debuglink (CRC-32 checked); a `.dSYM` bundle found by LC_UUID; `debuginfo --debug-file` checks a named file; zlib and zstd compressed DWARF | P1 | DONE (T1 and T2; the .dSYM lookup is checked with Apple's dsymutil output on macOS CI, `cli.debuginfo_json`) |
| G08 | SIMD (SSE/AVX, NEON) | Decompiles to intrinsics | Packed single/double SSE arithmetic and moves lift lane-wise on x86-64 (G08-T1, Partial for the MXCSR reason, as scalar FP is); packed integer moves and wrap-around add/subtract lift lane-wise and are Complete (G08-T2, partial); saturating add/subtract, `pmullw`/`pmulld`/`pmuludq` multiplies, `pcmpeqb/w/d/q` compares-to-mask and `pand`/`por`/`pxor`/`pandn` memory forms lift as whole 16-byte values and are Complete (G08-T2 remainder slice, partial; NEON and vectorised loops stay Partial), and their three-operand VEX forms at widths 16/32 too (G08-T2 VEX remainder slice), as do the high multiplies (`pmulhw`/`pmulhuw`), the paired multiply-add `pmaddwd`, the 64-bit compare `pcmpeqq`, the and-not `pandn`/`vpandn` and the horizontal `phaddw`/`phaddd`/`phsubw`/`phsubd` (G08-T2 high-multiply slice; the saturating horizontal forms stay Partial); packed shifts (`psrlw`/`psllw`/`psraw`, `psrld`/`pslld`/`psrad`, `psrlq`/`psllq`, `psrldq`/`pslldq`) and `pshufb` lift whole at widths 16/32, legacy and VEX, and are Complete (G08-T2 shifts slice, partial); legacy SSE2 `pshufd` and `punpcklbw`/`wd`/`dq`/`qdq`, `punpckhbw`/`wd`/`dq`/`qdq` lift whole at width 16 and are Complete (G08-T2 shuffle slice, partial; VEX.128/VEX.256 `vpshufd` and `vpunpckl*`/`vpunpckh*` also lift at widths 16/32 per 128-bit lane with hand-encoded proof, while MMX forms, other shuffles/broadcasts, FP logicals and NEON remain unimplemented; all 26 static shuffle/unpack instructions in `donkey_corpus_O3` lift, removing the last `ir.eval_unsupported` outcomes at O3 on Windows GCC, though those functions remain Partial for inferred Win64 signatures/calling conventions); 16-byte values, the whole-cell register file, intrinsic printing and VEX 256-bit forms with `__m128`/`__m256` arguments (G08-T3 stages 1-4) | P1 | IN PROGRESS (T1 DONE for packed FP on x86-64, Windows GCC host; T2 PARTIAL: moves, wrap add/sub, saturating arithmetic, multiplies, compare-to-mask, integer logicals, packed shifts, `pshufb`, legacy SSE2 `pshufd` and `punpckl*`/`punpckh*`, high multiplies, `pmaddwd` and horizontal add/sub done; saturating horizontal forms, `pmaddubsw`, `pmulhrsw`, other shuffles, EVEX broadcasts, MMX and NEON open; T3 stages 1-4 done; T4 to T5 TODO) |
| G09 | Library function identification | FLIRT signatures, Lumina | Signature format, reader, matcher, naming rules (ambiguity, user names, provenance), and `donkey-cli sig match <binary> <sigfile> [--json] [--help]` with `docs/SIGNATURES.md` (T1, partial: no `--project` user names or desktop UI). The generator for x86-64 and AArch64 ELF objects and shared objects, x86-64 PE COFF objects, and static archives of them including PE import libraries, `donkey-cli sig make` (T2, partial: no Mach-O or 32-bit objects, no COFF for other machines; import stubs are reported, not signed). One shipped set, musl 1.2.4 (MIT), identifying 34 of 67 known functions of a static musl program, 0 named wrongly, 28 byte-identical aliases reported ambiguous (T3, partial; the 90 % named bar is an owner decision) | P1 | IN PROGRESS (T1 PARTIAL; T2 PARTIAL; T3 PARTIAL, owner decision open) |
| G10 | C++ (demangling, RTTI, vtables) | Full | Itanium demangler (T1, partial: 502 of 512 corpus names match c++filt); MSVC demangler (T2, partial); Itanium and MSVC RTTI and vtables for ELF and x86/x64 PE (T3, partial: AArch64 PLT stubs are named at any stride, BTI-prefixed ones included; virtual calls through a proven vtable slot are named in the decompiler on x86-64 and AArch64; Itanium virtual bases are open); demangled names in donkey-cli info, in the desktop app's function names, call targets, Xrefs, Xref Graph and debugger frames, and the Classes window (Itanium classes of ELF images, MSVC classes of x86/x64 PE; only the Itanium display has a UI test), with the raw symbol in a tooltip (T4, DONE; the decompiler's pseudocode body keeps the engine's identifiers by rule) | P1 | IN PROGRESS (T1 to T3 PARTIAL; T4 DONE) |
| G11 | Scripting and automation | IDAPython, IDC, plugin SDK | serve: JSON-RPC 2.0 with the read methods, decompile and annotations.list (with --project), and the write methods rename, comment and type.apply (with --project and --allow-write); batch mode; the optional Python client; a fuzz target for the request handling | P1 | DONE (G11-T1 to T3) |
| G12 | Interactive edits | Make code/data, define arrays and strings, rename and type locals | Make code, make data and undefine with undo and redo, with UI keys C, D and U and a scripted test (T1). Arrays (Shift+D, `<size>:<count>`) and strings (A, `string:<bytes>`) as data ranges, with a Data window and a scripted test; user strings print as literals in the command-line, RPC and desktop decompiler (T2, partial: no inline listing rows; UTF-16 strings done). Rename, comment, bookmark and function boundaries from before | P1 | IN PROGRESS (T1 DONE; T2 PARTIAL: no inline listing rows; UTF-16 strings done; T3 PARTIAL: local names for parameters, frame slots and whole registers (`reg:<register>`; the variable-number and defining-address keys were measured unsound on a MinGW GCC -O2 probe, so a per-live-range key and DWARF `.debug_loclists` register variables are the open work), headless, CLI and session API with undo, shown in the decompiler, and renamed there by F2 with a scripted test; local types for the same locals (schema v10 declaration templates, CLI, RPC and session with undo, shown in the decompiler and the Locals list, set from the palette or a row menu with a scripted test); register locals and the definition address in the key not done) |
| G13 | Processor coverage | Dozens of ISAs | 32-bit ARM (A32, little-endian) decodes, checked against llvm-objdump; Thumb (16- and 32-bit) decodes and is selected per address from ELF mapping symbols, the entry point's low bit and Thumb function symbols. RISC-V 64 (RV64GC, little-endian), MIPS32 and PowerPC32 (each in both byte orders) decode, checked against llvm-objdump. MIPS delay slots are in their branch's block in the CFG; branch-likely forms make the graph partial. No ISA is lifted; MIPS16 and microMIPS images are refused with `elf.mips_isa_extension`; 64-bit MIPS and PowerPC decode in their 64-bit modes, checked against llvm-objdump; VLE is not detected | P2 | IN PROGRESS (A32, Thumb, RV64GC, MIPS32 and PPC32 decode DONE; MIPS delay slots DONE for ordinary branches; lifting, CFG checks and branch-likely forms TODO) |
| G14 | Debugger coverage | All major OSes, remote debugging, hardware watchpoints, conditional breakpoints | Hardware watchpoints on Linux x86-64, with conditions, and conditional breakpoints on Linux (x86-64; AArch64 compiled, not run in this change), in the library and the CLI (T5, partial); a GDB remote protocol adapter in the library (T1, partial), now including RSP `Z2`-`Z4`/`z2`-`z4` hardware watchpoints (`Write`, `Read`, `ReadWrite`) and validated `watch:`/`rwatch:`/`awatch:` stop replies (mock loopback tests only; live `gdbserver`/`qemu -g`/`lldb-server` watchpoints not yet run); the native debugger on Linux and Windows x64 otherwise, plus partial macOS and Windows on Arm backends (T3, partial: Mach task ports plus BSD ptrace, macos-15 CI evidence; T4, partial: ARM64 CONTEXT, windows-11-arm CI evidence pending); deterministic little-endian ELF64/ELF32 `ET_REL` symbol export exists in the library (`export_elf64_symbols`, `export_elf32_symbols`, `SymbolExport.*`) and `donkey-cli project export-symbols` dispatches ELF32/ELF64 by image architecture (`cli.project_export_symbols`); big-endian ELF, PDB/WinDbg export and live debugger stack-trace verification remain TODO under #280 | P2 | IN PROGRESS (T1 PARTIAL; T3 PARTIAL; T4 PARTIAL; T5 PARTIAL; T2 TODO) |
| G15 | Loaders and multi-image | Objects, archives, dumps, firmware; cross-image references | Relocatable objects, GOT, COMMON and page relocations, and the TLS models for x86-64 and AArch64 (T1, partial); archives listed (T1); Intel HEX, S-records, ELF cores and Windows minidumps (T3, DONE for the formats it names; the minidump test file is generated, not Windows output). Import resolution and calls through PLT stubs and, on x86-64, GOT slots read directly, across images (`donkey-cli link`, `project link`), done for ELF; PE import resolution and calls through IAT slots and import thunks done; calls through a register loaded from a GOT slot, AArch64 GOT calls, and Mach-O references not done (T2) | P2 | IN PROGRESS (T1 PARTIAL; T2 PARTIAL; T3 DONE) |
| G16 | Scale on real large binaries | Decades of tuning | Scale benchmark over generated programs up to 80,000 functions and over one real large binary (LLVM's libLLVM.so.1, 123 MB), with time, peak memory and the status each run reports. The block bound is now exact. Memory is about 1 KB per decoded instruction (T1, partial: one real binary, no UI frame times). A bounded incremental re-analysis (T2, partial) re-walks only affected functions after an edit (0–2 of 20,084 on the generated benchmark, about 1.4× wall time; a data edit saves nothing there), and in-text jump tables are excluded and decoded again in rounds | P2 | IN PROGRESS (T1 PARTIAL; T2 PARTIAL. The CFG block bound is now one block per decoded instruction with a floor of 200,000 (it was a fixed 200,000, which cut a 3.6 MB AArch64 build; docs/AUDIT.md)) |
| G17 | UI breadth | Many views, search kinds, command palette | Core views and text search in lists; a command palette (Ctrl/Cmd+Shift+P) that runs the menu commands and shows each view (G17-T1, `ui.script_command_palette`); a Search window with byte, immediate and regular-expression searches run off the render thread (G17-T2, `search.*`, `ui.script_search`); a Symbols window (G17-T3, `ui.script_symbols`); a cross-reference graph window of the call neighbourhood (G17-T4, `ui.script_xref_graph`); synchronised disassembly, hex, decompiler and graph views on one shared selection, with Follow Selection (G17-T5, `ui.script_sync`); a Theme window editing the built-in theme's colour tokens and font scale, applied live and saved to `theme.ini` beside the dock layout, with reset-to-default (G17 theme editor, `ui.script_theme_save`/`_restore`) | P3 | DONE (T1 to T5 and the theme editor) |
| G18 | Signed releases | Signed installers | Ad-hoc signed .app, unsigned .exe | P1 | BLOCKED [owner decision]: needs the owner's Apple Developer ID and Windows code-signing certificate. Excluded from this goal |
| G19 | Accessibility | Platform accessibility APIs | None: Dear ImGui exposes no accessibility tree | P3 | BLOCKED on owner decisions (AccessKit waiver, first platform, minimum bar); design only, see docs/ACCESSIBILITY.md |
| G20 | Decompiler coverage on real programs | Decompiles nearly every function (Ghidra too) | Executed and compared on the differential corpus. One whole-program measurement: a fixed sample of 1,986 functions from seven system binaries (`docs/AUDIT.md`), counted, not executed. The R1 corpus of real programs that G20-T1 defines does not exist yet | P0 | IN PROGRESS (T0 DONE: task-level plan written 2026-11-21, with a spike over the proposed R1 at `3263c84`; T1 DONE: `tools/r1` fetches, checks and builds the 26 R1 binaries reproducibly; T2 DONE: `donkey-r1 measure` counts every R1 function (at `3530b46`: x86-64 1,269 of 8,406 Complete, AArch64 839 of 7,450; 0 Unsupported or InvalidIR; every Partial function of an unstripped build names a reason, one of the stripped static musl build does not) and the stripped starts (14,816 of 14,887); earlier, a fixed sample: whole-program measurement over a fixed sample of 1,986 system-binary functions in docs/AUDIT.md, with tools/audit/sample_list.py. T3: `tools/r1/baseline.json`, `donkey-r1 check` and `baseline`, and the `r1` CI job, which fails when a ratcheted count gets worse than the base commit's baseline and builds the base CLI to measure the same bytes when they changed (`R1Ratchet.*`); T3 DONE: the job is green on `main` (run 48967377683, 2026-12-12); T4: `tools/r1/pure.json` (the 7 `libz.so` exports `adler32`, `adler32_z`, `crc32`, `crc32_z`, `adler32_combine`, `crc32_combine` and `zlibCompileFlags`, at -O0 and -O2 for x86-64) and `R1Oracle.PureFunctionsAgree`, which calls each function natively and runs the lifted IR on the same 24 input vectors (with buffer arguments), and fails on a Complete function whose results differ; the `r1` job builds the unit tests and runs `ctest -R '^R1Oracle'` with `DONKEY_R1_DIR` and `DONKEY_R1_REQUIRED=1`. The harness case is verified on Windows (`R1Oracle.HarnessAgreesOnAFixture`, 4 functions Complete and verified); the R1 half ran on 2026-12-12 in WSL Ubuntu 26.04 x86-64 (GCC 15.2.0) against a local R1 build: 8 of the 14 entries are Complete and verified on 24 vectors each, 6 are Partial (an unresolved call, `ir.eval_call`) and none is Complete with a different result; the GitHub `r1` job has not run it yet) |
| G21 | Call sites and calling conventions | `r = f(a, b)` with typed arguments | On x86-64 System V (ELF, Mach-O), Win64 (PE) and AArch64, a direct call to a same-image callee that lifts Complete (its own calls resolved the same way, up to 8 levels; recursion stays unresolved), returns an integer, reads only stack arguments the call can pass (G21-T3 passes the provable integer ones) and passes the frame check (its own code restores the stack pointer, the callee-saved registers and, on AArch64, x30, and computes with no caller register but its arguments) prints as `r = f(a, b)`, and its caller can be Complete (the clobber check holds). Not done: a Win64 callee that reads `rdx` but not `rcx` stays unresolved, because its inferred parameter order is not the register prefix. A call of a C library import with an executable model (twenty-four functions, G21-T7; x86-64 and AArch64, plus three sign-only models on x86-64) carries the function's prototype, and the interpreter runs the model. A direct call through an import stub that a library prototype applies to prints that prototype's integer and pointer arguments and result, labelled with its library, and its caller is Partial (G22-T4). On x86-64 and AArch64, a call of an import bound to its runtime library as no-return (G24-T3) whose C prototype is fixed (13 names, G21-T5) carries that prototype's arguments, ends its path and keeps no caller Partial, while a no-return import without a fixed prototype, a propagated no-return function of the image, and a function with no returning path stay Partial. Every other call prints as `sub_x();` with no arguments or result, and its caller is Partial | P0 | IN PROGRESS (T0 DONE; T1 PARTIAL: x86-64 SysV and AAPCS64 clobber models, with the callee write set for a resolved call (and x30, which `bl` writes); the frame check of each callee; a zeroing `xor r, r` or `sub r, r` reads no value of `r` (neither a clobbered one nor a parameter); the oracle runs each resolved call's real callee (a register probe, `tests/corpus/call_probe.S`) and checks that every register the summary names changes on at least one corpus argument vector (an unconditional clobber; a clobber on a path no vector takes is not detected), that every register it does not name is preserved, and its result, on x86-64 System V and AAPCS64; the Windows x64 table was skipped in `CalleeClobbersMatchTheLiftedSummary` and is now compared there too (the skip is removed; the Windows CI job runs it, and the Windows result is recorded when that job is green). T2 PARTIAL: integer arguments and result from the callee's inferred signature for same-image direct calls to Complete callees, whose own calls resolve bottom-up through a per-image call-summary cache, up to 8 levels, on x86-64 System V, Win64 (PE: rcx, rdx, r8, r9, the 32-byte shadow space before the stack arguments, the result in rax; every `c_call_*` corpus function Complete and verified at four levels under MinGW-w64 GCC 16.2) and AArch64 (AArch64 on R1: 839 to 1,086 of 7,450 Complete; every `c_call_*` corpus function verified at -O0, -O2 and -O3 under GCC 13.3 on AArch64); AArch64 calls of other imports stay Partial; signature_inferred is always labelled. T3 PARTIAL: a callee's incoming integer stack arguments (the seventh and later on System V x86-64 at entry rsp + 8 and up, the ninth and later on AAPCS64 at entry sp and up) are passed at the call as the caller's own stack slots (`[rsp + 8k]` for a call, `[rsp + 8 + 8k]` for a tail jump, `[sp + 8k]` on AArch64) when every slot the callee reads is provable: one parameter per 8-byte slot, no gaps, each read inside one slot, through the stack pointer or a frame pointer the dataflow follows. A callee that takes a stack argument's address, passes it on, or reads it through a register the check cannot follow stays unresolved, and so does one that skips a slot. Floating-point arguments wait for G01, and structures by value are not passed. T4 PARTIAL: a printf- or scanf-family variadic call through an import stub with a library prototype gets the integer arguments its constant format string names after the fixed ones (x86-64 System V, up to the six integer registers; no floating-point or stack arguments, format from the same block only), and every other variadic call keeps its fixed arguments with a note saying why (`Ir.Variadic*`, `FormatString.*`); the caller of an import stays Partial, so no Complete count moves. T6 PLAN (2026-12-11): the task-level plan is below, before any code: one proven target-set record shared with G24-T7, a signature only when every target's summary agrees, the evaluator's runtime membership check, and the corpus oracle; no capability moved. T6-S1 PARTIAL (2026-12-11): the indirect census and the per-class upper bound are measured on an x86-64 rebuild of R1 (register 695 sites/+394, data_slot 506/+105, other 438/+38, import_slot 4/+0, bounded_table and vtable_slot 0; same_image 30,330/+2,846 and import 4,513/+373 are direct classes), not on the pinned R1 bytes; see below. T6-S2 PARTIAL (2026-12-11): the join-aware target record is `IndirectCallTargets` in cfg.h (states none, empty, single, agreed, joined) and `ControlFlowGraph::indirect_calls`; per indirect call a bounded path enumeration over the finished CFG joins each path's result from the G24-T7 straight-line value set (extended to `call r` when r holds an immediate or a rip-relative `lea`), and only a complete record adds Call edges. A path that proves no value, a dropped entry, a target that is not a function start, disagreeing paths, a loop or a limit make the record joined/incomplete with a lower-bound target list, and the function estimated. `Section::read_only_after_relocation` (PT_GNU_RELRO) records the segment, and `cfg --json` prints every record. Review corrections (2026-12-13, still PARTIAL): writable RELRO file bytes are pre-relocation values and are not read (the flag alone proves nothing; `Cfg.AWritableTableIsNotReadEvenWhenRelro`); a partial-width register definition and a write to a second operand (`xadd`) stop the register scan; shared edges stay in each producing walk and restricted builds join from the original seed's entry; a merged incomplete record estimates every owner; the joins poll cancellation and stop extending paths at the cap; incremental assembly re-walks owners of incomplete records when the seed set changes, falls back when a site becomes shared between fresh and retained slices, and sorts records by site. `cmov*` follow-up (T6-S2, 2026-12-21, still PARTIAL): `X86ValueResolver` in `src/analysis/cfg.cpp` follows x86 `call r` backward (memoized, 128-step cap, 16-target `cmov` cap) through `mov`/`movabs` (immediate, register copy, non-writable RIP-relative slot, bounded read-only table load with displacement 0), RIP-relative `lea`, and all 30 `cmovcc` mnemonics (unioning both arms without assuming the condition; 32-bit `cmov` zero-extends both arms; any unknown, partial-width, writable/RELRO, non-code, or capped arm keeps the record incomplete); `writes_register` also stops at additional implicit GPR writers (`cdq`/`cqo`/`cwd`/`cdqe`/`cwde`/`cbw`, `cmpxchg8b`/`cmpxchg16b`, `xlat`/`xlatb`, `lahf`, `rdtscp`/`rdpmc`/`rdmsr`, `xgetbv`). Verified on Windows x86-64 MinGW GCC 16.2: `c_call_choice` flipped from Partial to Complete and verified (48/48 vectors, both targets executed) at -O2, -O3 and -O3-x86-64-v2 (-O0 stays Partial from its stack slot; `c_call_unbounded`/`c_call_mixed` stay Partial). Not yet: stack cells, masks and `sete`, CFG-level multi-path constant-set agreement, and the AArch64 `csel` shape; R1 not yet re-measured. T6-S3 PARTIAL (2026-12-11): a complete target record gives an indirect call the agreement of its targets' summaries (parameters, stack parameters, return width), the union of their write sets and `signature_inferred`; the operand stays indirect and the printer names up to four targets. A target without a Positive summary, or a disagreement, resolves nothing. x86-64 tested; the AArch64 bl/br paths share the rule but no AArch64 record is produced yet; no Complete count moved. T5 DONE: a call of a no-return import with a fixed prototype (13 names) carries its arguments, ends its path and keeps no caller Partial (R1: 2,399 to 2,455 Complete). T7 DONE: calls of C library imports with executable models (strlen, strnlen, memchr, strchr, strrchr, strspn, strcspn, memcpy, memmove, memset; plus strpbrk, strstr, strcpy, strncpy, strcat, strncat, and mempcpy, memrchr, rawmemchr, stpcpy, stpncpy, strchrnul, strlcpy, strlcat, where overlapping copies/concats and non-ASCII char searches stop with `ir.eval_model` and no new corpus function or R1 re-measurement exists yet), checked against the host C library (or exact POSIX/GNU/BSD spec where absent on the host); all 44 `c_lib_*` corpus results verified; on AArch64 too (T7 for AAPCS64: R1 AArch64 1,086 to 1,130 of 7,450 Complete; all 33 `c_lib_*` results verified under `qemu-aarch64`). Seven call-heavy corpus functions verified at -O0, -O2 and -O3, one of them a call chain two levels deep. T7 sign-only models for strcmp, strncmp and memcmp DONE (x86-64; R1 2,505 to 2,531 Complete, x86-64 1,323 to 1,349, against an upper bound of +151; imports beyond these 27 models stay Partial). T8 DONE: the x86-64 ELF stack-protector canary `fs:0x28` is one opaque value, so canary functions can be Complete (R1: 2,455 to 2,505 Complete, x86-64 1,273 to 1,323); the corpus rebuilt with `-fstack-protector-all` has 76, 76 and 70 functions Complete and verified at -O0, -O2 and -O3; six -O3 SIMD loops are not evaluated) |
| G22 | Type libraries | Type libraries (Ghidra: data type archives) for the major platforms | One bundled library, musl 1.2.4 for x86-64 Linux (1,563 declarations), made by `donkey-cli typelib make` (G22-T2) in the library file format, with its bounded reader (G22-T1, `docs/TYPELIBS.md`). A library loads into a project, and `project type library apply` gives an import stub the library's prototype as a `library` application when the import is shown to bind to a file the library provides (musl's loader for the musl library) and the library fits the image's ABI, shown by the CLI and noted on the stub in `decompile --project` (G22-T3). A direct call through such a stub prints the prototype's integer and pointer arguments and result on x86-64 System V, labelled with the library, and its caller stays Partial, since the import is not executed (T4). The type store, the C declaration parser and the CLI's type applications are G05 | P1 | IN PROGRESS (T0 DONE: task-level plan written 2026-11-15; T1 DONE: format, reader, fuzz target and install rule; T2 DONE: generator and the musl 1.2.4 library; T3 DONE for ELF x86-64 and PE import stubs whose imports bind to a file the library provides: 727 of 2,428 stubs of six Alpine 3.18 (musl 1.2.4) programs get a prototype, none of the glibc audit binaries'; T4 PARTIAL: x86-64 System V calls through those stubs, integer and pointer arguments; 14,656 calls in 3,795 of 13,407 functions of six Alpine 3.18 (musl 1.2.4) programs print them) |
| G23 | Unwind tables and exception handling | Reads `.eh_frame`, `.pdata`, LSDA and MSVC exception data | `.eh_frame` FDE ranges (ELF), PE x64 `.pdata` RUNTIME_FUNCTION entries the Mach-O `LC_FUNCTION_STARTS` table and the Mach-O compact unwind entries (`__unwind_info`) are read and seed function starts; a table that cannot be read in full makes the analysis Partial. CFI programs, the LSDA's action and type tables, compact unwind encodings and ARM64 unwind data are not interpreted; x64 `.xdata` and its SEH and C++ handler data (both `__CxxFrameHandler3` and named `__CxxFrameHandler4`) are (T5) | P1 | IN PROGRESS (T0 DONE: task-level plan written 2026-11-17; T1 DONE for ELF .eh_frame, fuzzed (fuzz_eh_frame); T2 PARTIAL: PE x64 .pdata RUNTIME_FUNCTION entries, chained entries skipped (not tested with a fixture); ARM64 TODO; T3 DONE: `LC_FUNCTION_STARTS` and `__unwind_info` read and fuzzed (fuzz_function_starts, fuzz_unwind_info); T4 PARTIAL: each FDE's LSDA pointer and the call-site table of `.gcc_except_table` are read (`read_lsda`, fuzzed by fuzz_lsda), landing pads are seeded as functions (`from_exception_handler`) with CFG `landing_pad` edges from the calls they protect, and the decompiler marks the protected calls and range and stays Partial; not done: handler code inside its protecting function, catch types (action and type tables), the owner decision on Complete; T5 PARTIAL: x64 UNWIND_INFO (codes, chains, handler flags), SEH scope tables, `__CxxFrameHandler3` FuncInfo, and named `__CxxFrameHandler4` compressed FuncInfo4 (try blocks, handler maps, contiguous and separated IP-to-state maps, `bbtFlags`, `contIsRVA`/0..2 continuation modes; `10,806/10,806` named FH4 functions decoded cleanly across Windows System32 DLLs) read, handler funclets linked as CFG edges; an unnamed FuncInfo known only by the shared magic `0x19930522` stays undecoded, and ARM64 unwind data (T2) and handler modelling remain unimplemented) |
| G24 | Analysis of stripped binaries | Function discovery from several sources, no-return, thunks, stack analysis | Function seeds are the entry point, exported symbols, call targets and unwind-table entries (`.eh_frame`, PE x64 `.pdata`), the Mach-O `LC_FUNCTION_STARTS` table and compact unwind entries, and the ELF initialisation and termination functions (`DT_INIT`, `DT_FINI`, the init, fini and preinit arrays, `.init` and `.fini`); a walk stops at a jump or fall-through into another function's start and at an import stub. Import stubs (ELF `.plt`, `.plt.sec`, `.plt.got`; MinGW `jmp *slot` thunks) are named by their import, and one-jump thunks are found and named `j_<target>` (T4). A binary without unwind tables or a Mach-O `LC_FUNCTION_STARTS` table gets no seeds beyond the first three and, for ELF, its initialisation and termination functions; calls to no-return functions end their block, found by name, symbol version and propagation (T3); prologue discovery is not done | P0 | IN PROGRESS (T0 DONE: task-level plan written 2026-11-15; T1 measured in docs/AUDIT.md; T2 PARTIAL: unwind seeds (ELF and PE x64); code addresses stored in data seed functions too (a relocation of a data section that names one: ELF `.rela.dyn`/`.rel.dyn` RELATIVE, IRELATIVE, absolute and GLOB_DAT entries, PE `.reloc` DIR64 and HIGHLOW base relocations; or a pointer-aligned word of an allocated data section that lands on a decoded instruction boundary outside every known function and unwind range: `Function::from_data_pointer` with its evidence, capped at 4,096 starts with a diagnostic, Mach-O chained fixups not read, Thumb pointers with the low bit set not seeded); a pointer into a known function does not split it; tail-call targets seed too (a direct jump out of its function into code no known function starts at, laid out like a start: `Function::from_tail_call` with the jump site, capped at 1,024 starts with a diagnostic; x86, x86-64 and AArch64); prologue patterns remain; seeds stop at jumps and fall-through into another function start, and at import stubs; T3 DONE: no-return calls bound by symbol version, DT_NEEDED or PE DLL, with propagation; a shared library's calls bound in the scope of the program that loads it (`--program`), else unmarked; T4 DONE for ELF (x86-64, AArch64) and PE: stubs, GOT and IAT calls and thunks named; T5 PARTIAL: jump tables and literal pools in executable code are data (their bytes are not decoded and no function starts inside them; pools from x86-64 rip-relative and AArch64 literal/adr/adrp-relative reads of reached code, `Cfg.*Literal*`, `Cfg.X86RipRelativeConstantIsDataNotCode`); T6 DONE (2026-12-08, measured 2026-12-12): the per-statement stack pointer and frame pointer dataflow (`stack_delta.h`, a constant `lea` off either pointer included), used by the DWARF frame-slot naming and by `recover_stack_variables`; 260,357 of 263,675 statements of the 1,986-function sample are fully known (98.7%) and 1,640,491 of 1,642,429 on R1 (99.9%), and 1,792 sample stack slots are reached while the frame pointer is unknown (T6); T7 PARTIAL (2026-12-08; AArch64 call form 2026-12-11): an indirect call through a bounded table (x86/x86-64: `cmp`/`ja`, base from `lea`, immediate or GOT slot; AArch64: `cmp`/`b.cond`, `blr`, base from `adrp`/`add`, `adr` or `mov`, entry from `ldr`/`ldrsw`) gets a Call edge per proven target when its joined record is complete (G21-T6-S2); an entry that is unreadable or not code leaves the record a lower bound with no edge and the function marked estimated) |
| G25 | Language runtimes (Go, Rust, Objective-C, Swift) | Runtime metadata and demangling for each | Go function starts and names from the pclntab, build information (ELF and Mach-O, partial); Rust demangling, legacy and v0 (partial, G25-T2); Swift `$s`/`$S` demangling subset (partial, G25-T4); Objective-C class/method/selref metadata (partial, G25-T3) | P1 | IN PROGRESS (T0 DONE: task-level plan written 2026-12-09, see G25-T0 below; T1 PARTIAL: Go pclntab function starts and names for ELF `.gopclntab` and Mach-O `__gopclntab` in the 1.2/1.16/1.18/1.20 layouts, seeded marked `from_gopclntab` (symbol name wins over the table name); hand-built synthetic tables per layout plus stripped Go 1.23.0 fixtures (linux/amd64: 1272 functions, darwin/arm64: 1301) matching `go tool nm` on the unstripped builds start for start (`GoPcLnTab.*`, `Analysis.Go*`, `cli.functions_go_json`, `tests/fixtures/go`); unknown magic and truncated tables refuse the whole read with `analysis.gopclntab_incomplete` Partial, malformed entries skip and count; PE yields nothing (no named section, no magic scan); build information is parsed from the named sections only (`.go.buildinfo` on ELF, `__go_buildinfo` on Mach-O, at offset 0, never searched for) in both the 1.18+ inline and pre-1.18 pointer forms (pointers resolved only inside file-backed sections) — Go version, main-package path, main module path/version/sum and build settings, `dep`/`=>` lines not surfaced — and is shown by `donkey-cli info` as `go_buildinfo` (null when absent, a `gobuildinfo.*` diagnostic and Partial status when a named section refuses; a non-Go image yields empty with no diagnostic; `GoBuildInfo.*`, `cli.info_go_buildinfo*`); Mach-O segment corrected from the plan's `__TEXT` to a section-component match (`__DATA_CONST` on Go 1.23); one non-ASCII name per fixture loses its name (start kept) under the printable-ASCII rule; plain-signature deviation from the plan sketch: `section_address` dropped (all offsets are section-relative), `pointer_size` kept; `fuzz_gopclntab` and `fuzz_gobuildinfo` added. T2 PARTIAL 2026-12-09: Rust legacy and v0 demangling, 218 of 218 `rustfilt` pairs match (109 legacy, 109 v0), no recorded residual; T3 PARTIAL 2026-12-10: Objective-C class-list, method-list and selref reading on synthetic hand-built fixtures (no `llvm-objdump` on the generating host), chained-fixup and MH_OBJECT images refused whole, categories are read (an orphan category is skipped and counted) and the receiver-to-method association not done, while a direct call to a named `objc_msgSend` stub whose selector register provably holds a selref slot's contents in the same block gets a data xref to that slot (a follow-up; `objc_msgSendSuper` and indirect sends are not covered; a second follow-up reads the category list and names `-[Class(Category) selector]` methods); T4 PARTIAL 2026-12-10: Swift `$s`/`$S` demangling (implemented subset), 50 of 50 docs-derived pairs match (18 transcribed from swiftlang/swift manglings.txt, 32 constructed from the ABI Mangling document; no local swift demangle verification — no Swift toolchain on the generating host), no recorded residual) |
| G26 | Processor strategy | Dozens of processors (Ghidra: through SLEIGH) | Three lifted instruction sets, four more decoded only (G13) | P1 | BLOCKED [owner decision] after the T0 spike |
| G27 | Emulation | Appcall, emulator plug-ins (Ghidra: p-code emulator) | `donkey-cli emulate` interprets one function's lifted verified IR over a copy of the image's bytes, with `--arg`, `--register` presets and `--map` inputs, bounded steps/stack/memory, and the final registers and changed bytes read back; an unmodelled operation stops the run with its `ir.eval_*` diagnostic (T1). An opt-in writable image copy (stores never touch the file bytes), a bounded free-less stub heap with deterministic bump addresses, and host import hooks (T2, partial: library API plus the CLI's `--writable-image`/`--heap-size`/return-only `--import-return`) extend it; an unhooked import still stops with `ir.eval_call`. The desktop Emulate panel runs the selected function off the render thread and keeps the result as a comment or a data definition (T3, partial: `ui.script_emulate` proves the comment round-trip; no positional arguments, mapped inputs or import returns in the panel, and no script-proven data definition). Emulation from a debugger stop in the library and CLI (T4a, partial: `debug/emulate_start.h` captures canonicalized registers, flag bits and a bounded stack copy from a stopped target -- read only, never written or resumed -- and starts at the stop's PC at a statement boundary; a non-zero ASLR delta with an absolute in-image operand is refused with `emulation.address_space`, register/stack code under a delta runs at runtime bases; `debug launch --emulate-at-stop` nests the outcome in the debug document). The desktop "Emulate from stop" action (T4b, partial: the Debugger panel's button, plus Navigate-menu and palette entries, enabled only while the target is stopped, runs T4a's capture on the emulation scheduler -- snapshot registers, stack through `DebugController::read_memory` -- and shows the outcome, refused registers and runtime-space flag with the core's diagnostics verbatim; a from-stop result stores through the T3 comment/data paths with `from stop` provenance; `ui.script_emulate_stop` proves the not-stopped refusal everywhere and, behind the native-debugger gate, a real breakpoint stop's capture with the target still stopped afterwards, but the comment store is not script-proven because at that ASLR stop the core outcome is the `emulation.address_space` refusal, and under a non-zero delta absolute-operand functions are still refused rather than rebased) | P2 | IN PROGRESS (T0 DONE: task-level plan written 2026-12-09; T1 DONE (CLI subset) 2026-12-09: `Emulation.*`, `DecompilerCorpus.EmulationMatchesTheOracle`, `cli.emulate_*`; T2 PARTIAL 2026-12-10: writable image copy-on-write, stub heap and import hooks in the library and CLI (`Emulation.WritableImageWritesStayInTheCopy`, `Emulation.ImportHookSuppliesResultAndMemory`, `Emulation.DeclinedHookStopsAsIrEvalCall`, `Emulation.HeapAllocatesInsideItsRegionAndStopsPastIt`, `Emulation.HookStepsAreChargedToTheBudget`, `cli.emulate_writable_image_json`, `cli.emulate_readonly_image_stops`, `cli.emulate_import_return_json`); T3 PARTIAL 2026-12-10: desktop Emulate panel, off-thread verified runs, stored comment/data annotations (`ui.script_emulate`); T4a PARTIAL (library + CLI) 2026-12-10: emulation from a debugger stop, statement-boundary starts with preset flags, bounded captured stack, `emulation.address_space` refusal under a non-zero ASLR delta with absolute in-image operands (`Emulation.StartsAtAStatementBoundaryWithPresetFlags`, `Emulation.RefusesAmbiguousAndNonBoundaryStarts`, `Emulation.FlagBitsAgreeWithConditionHolds`, `Emulation.FromMockStop`, `Emulation.AddressSpaceRefusalAndRuntimeSpaceUnderDelta`, `cli.debug_launch_emulate_mock_json`, `cli.debug_native_emulate_at_stop_json`, `NativeDebug.EmulatesFromARealStopWithoutTouchingTheTarget`); T4b PARTIAL 2026-12-10: desktop "Emulate from stop" gesture (Debugger panel button, Navigate menu and palette entries, stopped-only; T4a capture on the scheduler over a snapshot-backed adapter -- published registers, `DebugController::read_memory` round-trips on the controller thread -- so the render thread never touches the target and no capture semantics are new; every refusal verbatim from the core, `emulation.target_not_stopped` included; stored results reuse T3's comment/data paths with `from stop` provenance) (`ui.script_emulate_stop`); T4 stays PARTIAL until absolute operands under a non-zero delta are rebased at lift time) |
| G28 | Diffing and version tracking | Lumina, BinDiff, Diaphora (Ghidra: Version Tracking, BSim) | `donkey-cli diff <old> <new> [--json]` matches two images' functions (masked byte hash, then instruction fingerprint, then call-graph/CFG structure; thunks follow paired targets), reporting identical/matched/changed/ambiguous/added/removed; import stubs are excluded and ambiguity is terminal at every stage. `donkey-cli project carry <db> <old-image-id> <new-image-id> [--apply] [--json]` carries renames, comments, bookmarks, local names and type applications from the old image to the new one in the same project (dry run by default, one transaction on apply, existing work on the new image never overwritten, function/code/data annotations never carried); no desktop view yet | P2 | IN PROGRESS (T0 DONE: task-level plan written 2026-12-09; T1 PARTIAL: measured on Windows x86-64 (MinGW GCC 16.2) over the designed corpus pair (`tests/corpus/diff_v1.c`/`diff_v2.c`, -O0): 62/62 functions in each image, 40 identical, 4 matched (thunks by target), 1 changed (the designed change, `call_graph_cfg`), 1 ambiguous group (the identical twins, never paired), 1 added, 1 removed, 28 excluded stubs counted across both images, and no pairing contradicting a symbol name (`Diff.CorpusPairMatchesTheKnownChanges`, `cli.diff_*`); Linux/macOS/AArch64 corpus runs are CI's and not measured here. T2 PARTIAL (2026-12-10): `carry_annotations` (`src/project/carry.cpp`) behind `project carry` — renames and start comments/bookmarks carry for identical/matched/changed pairs, interior comments/bookmarks, local names and DataSlot type applications only for identical pairs (by offset / verbatim key), FunctionPrototype applications at a paired start follow the pairing and are written with source User, function/code/data annotations never carry, ambiguous/removed/unpaired items are listed as skipped, an existing different user value (or non-library type application) at a target is a conflict and is kept, an identical value already present is skipped so a re-apply changes nothing, and a failed apply rolls back all writes (each behaviour a named `DiffCarry.*` test over the corpus pair, plus `cli.project_carry_*`); provenance is the JSON review report (carried/skipped/conflicts per kind, with match status and evidence, both images' ids/paths/SHA-256s and `applied`), with no schema change — a durable provenance column (schema v10) and cross-project carry remain future tasks. T3 TODO) |
| G29 | Assembling for patches | Assemble an instruction | Byte patches only | P2 | TODO (T2 needs an owner decision) |
| G30 | More containers and managed code | Many loaders; Dalvik, .NET | None of these | P2 | IN PROGRESS (T0 DONE: task-level plan written 2026-12-09; T1 verified existing in the G09-T2 sense, see the plan; T2 PARTIAL: dyld cache index, `dyld list` and one-image open via `--dyld-image` implemented, subcache siblings listed but not opened and slide info reported not applied; T3 PARTIAL: firmware raw loader with a user memory map (`--memory-map`/`--fwmap`), validated Cortex-M vector table and peripheral names from a user-supplied CMSIS-SVD subset (`--svd`), tested on a hand-written synthetic fixture only, Thumb lifting remains G13; T4 and T5 need an owner decision) |
| G31 | Scripting inside the app, full API coverage | IDAPython (Ghidra: Java and Python scripts) inside the tool | Out-of-process JSON-RPC and Python client; partial coverage of the UI's actions; an in-app Script Console over the live session (G31-T2); the verified IR as versioned JSON over RPC (G31-T3); directory batch with before/after scripts (G31-T4) | P1 | IN PROGRESS (T0 DONE: task-level plan written 2026-12-09; T1 PARTIAL: the RPC coverage methods and table (see the T1 status note under the G31-T0 plan); T2 PARTIAL: the shared-dispatch extraction and the in-app runner (see the T2 status note); T3 PARTIAL: the `ir` method and `donkey.ir.v1` schema (see the T3 status note); T4 PARTIAL: the directory batch (see the T4 status note)) |
| G32 | Collaboration | IDA Teams (Ghidra: Ghidra Server) | Single-user projects | P3 | BLOCKED [owner decision] |
| G37 | MCP server adapter (#259, proposed) | First-party MCP stdio server over `donkey-cli serve` | Optional stdlib-only Python 3 adapter (`bindings/python/donkey/mcp_server.py`) wrapping all 35 `donkey-cli serve` methods (21 read-only including `emulate` / `donkey_emulate`, 14 write-gated requiring `--project --allow-write`, read-only by default, 16 MiB line/result caps, 64-level depth cap, duplicate-key/NaN/batch/UTF-8 refusal, `Complete`/`Partial`/`notes` preserved verbatim, no `debug.*`/`ui.*`, no LLM pseudocode) | P1 | PARTIAL (2026-12-26: Python stdio adapter + `test_mcp_server.py` passing in `python.rpc_client`, including `donkey_emulate` collection validation; not done: mapped inputs/import hooks/debugger-stop start in `donkey_emulate`, MCP resources/prompts, native C++ entrypoint, Linux/macOS/AArch64 CI) |

G20 to G32 were added on 2026-11-13 from `docs/PARITY.md`. Their plans are in
section 5a. In their rows the "IDA Pro" column also names what Ghidra has.

### Status at the end of this session

Completed and merged or on the integration branch (see the table for each gap's status):

- G02 (T1 to T4), G03 (T1 to T4), G11 (T1 to T3), G12-T1, G13 A32, RV64GC, MIPS32 and PPC32
  decoding.
- G01-T3 with the AArch64 rounding rule, G01-T2 with the x86 rule, the G04-T3 loop structuring
  docs, and the G05-T1 review fixes.
- Since then, on the designated branch: G07-T2 (a `.dSYM` found by LC_UUID and `debuginfo
  --debug-file`, checked on Linux with LLVM's output), G06-T3 (PDB struct fields, pointers,
  arrays and procedures, mapped into the type store), G15-T3 (Windows minidumps), and G13 MIPS
  delay slots in the CFG for ordinary branches, calls and returns.

Still open, in ledger order:

- G04-T3: the for form in the corpus, and the verification of break and continue in the corpus.
  The O0 and O2 loops are not printed as `for` yet; see the status above.
- G05-T4: reading the applied types in the decompiler, and adding or editing types in the
  Types panel (the panel, Set type… and local-type undo/redo are done).
- G06: virtual-base class layouts (reported and left out), and an LF_DERIVED fixture. C++ class
  layouts with non-virtual bases, vfptables and methods are done.
- G10-T1 to T4: MSVC RTTI and call-site resolution, and the GUI
  demangled-name and class-hierarchy panel.
- G08 SIMD lifting: G08-T1 (packed FP lane-wise on x86-64) done; the rest of G08 open. G09 library identification: not started.
- G12-T2 inline listing rows. G12-T3 local names exist headless, in the CLI and through the
  session API (with undo), and the Decompiler renames them with F2 (scripted test
  `rename.donkeyui`); the local types ride the same surfaces (schema v10, scripted test
  `localtype.donkeyui`). Register locals and the definition address in the key are not done.
- G13: lifting for A32, Thumb, RV64, MIPS and PowerPC, CFG checks, the MIPS branch-likely forms,
  and VLE detection. Not done. Thumb decodes and is detected per address, MIPS16 and microMIPS
  images are refused, and 64-bit MIPS and PowerPC decode, all with evidence in the decoder tests.
- G14-T1 to T4: remote debugging, FreeBSD, macOS, Windows on Arm, GUI watchpoints and AArch64
  DBGWVR. The lldb-server oracle is available for T1.
- G15-T1 remaining TLS forms (`-mtls-dialect=trad`: the AArch64 GD and LD sequences, whose
  relaxation does not fit the original instructions), G15-T2 multi-image projects. G15-T3 is done
  for the formats it names; a minidump written by Windows has not been checked.
- G16-T2 incremental re-analysis and a real-world corpus.
- G17 UI breadth: not started.
- G19 accessibility: blocked on owner decisions (see its section).
- G18: excluded (signing certificates).
- G16-T2: incremental re-analysis and a real-world corpus.
- G17: UI breadth (more views, search kinds, command palette).
- G01: verification with Apple Clang and on CI runners.

Blocked, not in this goal's scope or not closeable here:

- G18 needs the owner's Apple Developer ID and a Windows code-signing certificate.
- G19 needs owner decisions: the AccessKit waiver, the first platform, and the minimum bar.
- The session branch and the chain of stacked PRs both implemented some of the same work.
  The integration branch reconciles them; `main` is updated only after CI is green.


---

## 5. Plans

Each task has the same parts:

- **Goal**
- **Files**
- **Steps**
- **Tests**, with exact names to add
- **Done when**
- **Pitfalls**

"[oracle]" marks a task the differential decompiler corpus verifies:
`tests/corpus/*.c` is compiled at -O0/-O2/-O3, and every Complete result is
interpreted and compared with the real compiled code. Read
`tests/unit/decompiler_corpus_test.cpp` before any lifter task.

### G01 Floating point

The IR has no floating-point values today, so this gap starts in the IR and
interpreter.

**G01-T1 IR floating-point operations** (depends: none)

- **Goal:** add IEEE-754 float (4-byte) and double (8-byte) operations to the
  IR, with exact semantics in the interpreter.
- **Files:**
  - `include/donkey/ir/ir.h`
  - `src/ir/ir.cpp` (names, verifier, printer)
  - `src/ir/eval.cpp`
  - `tests/unit/ir_test.cpp`
- **Steps:**
  1. Add these `IrOp` values: `FAdd`, `FSub`, `FMul`, `FDiv`, `FSqrt`, `FNeg`,
     `FAbs`, `FCompare`, `IntToFloat`, `UIntToFloat`, `FloatToInt` (truncate
     toward zero), `FloatExtend` (4→8), `FloatTruncate` (8→4).
  2. Add `bool is_float` to the IR operand or statement so the printer and
     verifier can tell bit patterns from numbers. Width 4 means float and
     width 8 means double.
  3. In `eval.cpp`, convert with `std::bit_cast<float>` /
     `std::bit_cast<double>` on the stored bits. Use round-to-nearest only.
     Any other rounding mode → `ir.eval_unsupported`.
  4. For `FloatToInt`, use x86 `cvttsd2si` semantics: NaN or out-of-range
     gives 0x8000...0, the "integer indefinite" value. AArch64 `fcvtzs`
     saturates instead. Make the behaviour a per-architecture option on the
     statement. Do not guess.
  5. `FCompare` sets flags as x86 `ucomisd` does (ZF, PF, CF; unordered sets
     all three) and as AArch64 `fcmp` does (NZCV: unordered = 0011). Store
     which one on the statement.
  6. Printer: types `float`/`double`. Print literals as exact hexadecimal
     floats (`0x1.8p+1`), never rounded decimals.
  7. Verifier: float ops take float operands of matching width; mixing
     integer and float operands without a conversion is an error.
- **Tests:**
  - `Ir.FloatArithmeticMatchesIeee`: 10 cases with exact bit results,
    including -0.0, denormals, inf and NaN payload passing.
  - `Ir.FloatToIntIndefiniteOnX86AndSaturatesOnAArch64`
  - `Ir.FCompareUnorderedSetsFlags`
  - `Ir.VerifierRejectsMixedIntFloatOperands`
- **Done when:** the tests pass and every existing test passes.
  `fuzz_ir` builds, and runs for 60 s without a crash if you have the fuzz
  preset.
- **Pitfalls:**
  - Never use `float` arithmetic on the host for double operations.
  - Never compare NaN with `==`.
  - Do not enable `-ffast-math` anywhere.
- **Status:** DONE for the IR (G01-T1), on x86-64 natively and AArch64 under
  qemu-aarch64. No lifter emits these operations yet, so FP functions stay
  Partial until G01-T2 and G01-T3. Added: `FAdd`, `FSub`, `FMul`, `FDiv`,
  `FSqrt`, `FNeg`, `FAbs`, `FCompare`, `IntToFloat`, `UIntToFloat`,
  `FloatToInt` (truncates), `FloatExtend` and `FloatTruncate`, with the width
  of the statement as the float width (4 or 8). `IrFloatModel` on the statement
  picks the architecture's rules: the default NaN of an invalid operation
  (x86 negative `0xfff8…`, AArch64 positive `0x7ff8…`), the integer a
  conversion gives for a NaN or an out-of-range value (x86 the minimum, AArch64
  0 and saturation), and the flags a comparison sets (x86 ZF/PF/CF with
  unordered setting all three; AArch64 NZCV with unordered 0011). NaN operands
  are returned quieted, the first one when both are NaN. The expected bits come
  from running the same operations natively (x86-64 SSE) and under qemu-aarch64,
  not from host arithmetic on the test side; the two models differ exactly where
  the two hosts do.
  Deviations from the plan, all deliberate: (1) the IR stays untyped. A
  float statement carries its width and the model, and the verifier checks
  widths, so an integer operand of another width is rejected, but an 8-byte
  integer fed to a double operation is not detected. Typed operands are a later
  change if the decompiler needs them. (2) The x86 `jp`/`jnp` conditions were
  added as `Parity`/`NoParity`, and the integer compare reports PF from the
  low byte of its result, as x86 does; AArch64 never asks for parity. (3) Only
  double-precision compares were checked against native execution; the single
  compare uses the same code but is not measured. (4) `fuzz_ir` was not built
  or run here.
  Evidence: `Ir.FloatArithmeticMatchesIeee` (26 double and single cases, both
  models), `Ir.FloatToIntIndefiniteOnX86AndSaturatesOnAArch64`,
  `Ir.FCompareUnorderedSetsFlags`, `Ir.VerifierRejectsMixedIntFloatOperands`,
  `Ir.FloatConstantsPrintAsExactHexadecimalFloats`. Flipping the default-NaN
  model fails `Ir.FloatArithmeticMatchesIeee`, so it is checked.

**G01-T2 x86 SSE scalar lifting** [oracle] (depends: G01-T1)

- **Files:**
  - `src/ir/lift.cpp`
  - `src/ir/abi.cpp`
  - `tests/corpus/corpus_fp.c` (new)
  - `tests/CMakeLists.txt`
  - `tests/unit/decompiler_corpus_test.cpp`
- **Steps:**
  1. Lift these instructions:
     - moves and conversions: `movss`, `movsd` (register and memory forms),
       `movaps`/`movapd` (register to register only), `cvtsi2ss`/`cvtsi2sd`,
       `cvttss2si`/`cvttsd2si`, `cvtss2sd`/`cvtsd2ss`
     - arithmetic: `addss`, `addsd`, `subss`, `subsd`, `mulss`, `mulsd`,
       `divss`, `divsd`, `sqrtss`, `sqrtsd`
     - comparisons: `ucomiss`, `ucomisd`, `comiss`, `comisd` (they set flags;
       wire them into the existing flags tracking)
     - zeroing idioms: `xorps x, x` and `pxor x, x` set the register to zero
  2. Model an XMM register as its low lane only. Any instruction that reads
     or writes the upper lanes is Unsupported (Partial), so a function with
     one is Partial too.
     *Superseded in G01 (clang):* the high 64-bit lane is now a second register
     (`xmm0_hi`) for `movaps`/`movapd`, the packed logical operations, the zeroing
     idioms and memory loads. Other instructions that touch the upper lanes are
     still Unsupported.
  3. In the ABI, float and double arguments go in xmm0-7 on System V and
     xmm0-3 on Win64, where they share positions with integer arguments. The
     return value is in xmm0. Add `IrCallingConvention` support in
     `eval.cpp`: an argument vector of type-tagged values.
  4. Add `tests/corpus/corpus_fp.c` with at least 20 functions: arithmetic,
     comparisons and branches on doubles, int↔double conversion, float↔double,
     loops summing a double array (scalar at -O0; may vectorise at -O3, which
     is fine: Partial), and `sqrt` via `__builtin_sqrt`. No libm calls.
  5. In the corpus test, add a second native signature for FP functions
     (`double (*)(double, double, double, double)`) and compare bit patterns.
     NaN results compare equal when both are NaN.
- **Tests:**
  - `DecompilerCorpus.FloatResultsAgreeWithTheCompiledCode`, in the same
    style as the integer test: any Complete result that disagrees fails.
- **Done when:** at least 18/20 are Complete and verified at -O0 on GCC x86-64
  and on Clang, and none is wrong. Put the counts in `docs/SUPPORT_MATRIX.md`.
- **Pitfalls:**
  - `movsd` with two XMM operands merges the upper lanes. Model it as
    "low lane = source low lane".
  - `cvtsi2sd` with a 32-bit source sign-extends.
  - Flags after `ucomisd`: ZF=PF=CF=1 when unordered, which is why compilers
    emit `jp` checks. Map `jp`/`jnp`.
- **Status:** DONE for x86-64 scalar SSE, with a conservative rule. Scalar arithmetic and
  integer-to-float conversions depend on the MXCSR rounding mode, which the caller may set, so
  each such function is Partial with that assumption in its notes. GCC at -O0 in this build: 6 of 26
  Complete, none wrong. Clang 18.1 at -O0: 6 of 26 Complete, none wrong (the figures and the rule are in
  `docs/SUPPORT_MATRIX.md`). The clang count needed the high 64-bit lane of an XMM register modelled
  (see step 2 below), `cmpltsd` lowered as a masked select, and float compares carried across blocks
  with a memory operand. Other packed and SSE forms stay Partial. Argument and return registers follow
  the XMM registers that the function reads and writes.

**G01-T3 AArch64 FP lifting** [oracle] (depends: G01-T1)

- **Files:**
  - `src/ir/lift_aarch64.cpp`
  - `src/ir/abi.cpp`
  - the same corpus files as G01-T2
- **Steps:**
  1. Lift these instructions:
     - moves: `fmov` (register/register, general↔FP, immediate)
     - arithmetic: `fadd`, `fsub`, `fmul`, `fdiv`, `fsqrt`, `fneg`, `fabs`,
       `fmadd`/`fmsub` (fused! It needs an `FFma` IR op with exact
       single-rounding semantics: `std::fma`)
     - conversions: `scvtf`, `ucvtf`, `fcvtzs`, `fcvtzu`, `fcvt`
       (single↔double)
     - comparisons: `fcmp`/`fcmpe` set NZCV and count as modelled flag
       writers in the block flag tracking (see `sets_flags` and
       `flags_exact` in `lift_aarch64.cpp`)
     - conditional select: `fcsel`
  2. `s0`-`s31` are the 4-byte views and `d0`-`d31` the 8-byte views of
     `v0`-`v31`. Writing `s`/`d` zeroes the rest of the register.
  3. AAPCS64: FP arguments in v0-v7, return value in v0.
- **Tests:**
  - FP corpus on aarch64: in CI on `ubuntu-24.04-arm` and `macos-15`, and
    locally under qemu (section 7).
- **Done when:** at least 18/20 are Complete and verified at -O0 on GCC
  aarch64 and Apple Clang, with none wrong.
- **Pitfalls:**
  - `fmadd` rounds once; `a*b+c` in two IR ops rounds twice and is WRONG.
  - Apple's ABI passes variadic FP arguments differently. The corpus has no
    variadic functions; keep it that way.
- **Status:** IN PROGRESS. The scalar forms are lifted and checked under qemu-aarch64
  with GCC 13.3 at -O0: 26 of 26 Complete, none wrong, on 48 vectors each. The IR op
  is `FMulAdd`, with `FMulSub` for `fmsub`; the NaN and invalid-product rules were
  checked against qemu. Not lifted: `fcvtzu` (no unsigned float-to-integer IR op),
  `fnmadd` and `fnmsub`, and vector forms. Not done, and required by "done when": the
  Apple Clang measurement, and the corpus on the `ubuntu-24.04-arm` and `macos-15`
  runners. Until those exist this stays IN PROGRESS. The counts are in
  `docs/SUPPORT_MATRIX.md`.

### G02 x86 integer gaps [oracle]

**G02-T1 adc/sbb and the carry flag** (depends: none)

- **Files:**
  - `src/ir/lift.cpp`
  - `src/ir/eval.cpp`
  - `include/donkey/ir/ir.h`
  - `tests/corpus/corpus.c`
- **Steps:**
  1. Add IR ops `AddCarry` and `SubBorrow`: `dest = a + b + CF`, with flags
     computed exactly.
  2. In the lifter, `adc`/`sbb` are exact only when the carry comes from a
     modelled flag writer in the same block. Use the existing `FlagsState`
     tracking. Otherwise they are Partial.
  3. Add corpus functions: `unsigned __int128` add/subtract returning the
     high half, and the `x + y < x` overflow-check idiom.
- **Tests:** the corpus covers these. Also add
  `Ir.AddCarryMatchesHardwareFlags`, with expected values computed by hand
  from the Intel SDM definitions.
- **Done when:** the `adc` Partial on Clang -O2 (`docs/SUPPORT_MATRIX.md`)
  becomes Complete and verified.
- **Status:** DONE. Evidence: `Ir.X86AddWithCarryMatchesHardwareFlags`,
  `Ir.X86SubWithBorrowMatchesHardwareFlags`,
  `Ir.X86AddOfARegisterToItselfCarriesFromTheOriginalValue`,
  `Ir.X86SubOfARegisterFromItselfKeepsTheOriginalForSignedBranches`,
  `Ir.X86AddFollowedByACarryBranchIsExact`, `Ir.AddCarryMatchesHardwareFlags`,
  `Ir.SubBorrowMatchesHardwareFlags`,
  `Ir.VerifierRejectsCarryWithoutAFlagWriterInItsBlock`, and the corpus
  functions `c_add128_hi`, `c_sub128_hi`, `c_add_wraps` in
  `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`. On Clang 18.1
  x86-64 those three are Complete and verified at O0, O2 and O3, so the
  `adc` Partial on Clang -O2 is gone. Also fixed in this task: `sub x, x`
  followed by a signed branch compared against the overwritten register; an
  `add`/`sub` whose memory source is addressed by its own destination
  (`add rdi, [rdi]; setb`), which now copies the source before the write
  (`Ir.X86AddFromAMemoryOperandAddressedByItsDestinationCarriesFromTheLoadedValue`);
  a register `xchg` between a flag writer and its consumer, which now passes the
  flags through (`Ir.X86CarryReachesAnAdcAcrossARegisterExchange`); an
  unsupported memory `xchg`, which now drops the flag state
  (`Ir.X86CarryIsNotReadAcrossAnUnsupportedExchange`); and the verifier
  rejects a second carry op that would read a carry out the IR does not
  represent (`Ir.VerifierRejectsACarryChainWhoseFirstCarryOutIsNotModelled`),
  a block operand (`Ir.VerifierRejectsACarryWithABlockOperand`), and a
  constant wider than the destination (`Ir.VerifierRejectsACarryConstantWiderThanItsDestination`).
- **Deviations from the steps above:** the carry is read from the flag state
  of the last `Compare`/`Test` in the block, as `CondAssign` already does,
  rather than from a separate operand. The carry out of `adc`/`sbb` is not
  modelled, so `adc; adc` chains are Partial. `xchg reg, reg` and a memory
  source for `adc`/`sbb` are lifted. AArch64 `adc`/`sbc`/`cmn` are not lifted;
  that is G03-T4.

**G02-T2 Double-width multiply and divide** (depends: none)

- **Steps:**
  1. Lift `mul`/`imul` with one operand (rdx:rax = rax * src), and `div`/`idiv`
     (rax = rdx:rax / src, rdx = remainder).
  2. Add IR ops `MulHighUnsigned`, `MulHighSigned`, `DivUnsigned`,
     `DivSigned`, `RemUnsigned`, `RemSigned`.
  3. Divide by zero, or a quotient overflow, is a hardware fault. The
     interpreter returns an `ir.eval_fault` error, and the corpus vectors must
     avoid it. Never return 0.
  4. Add corpus functions: `x / y`, `x % y` (signed and unsigned, 32 and 64
     bit) with y guarded non-zero, the `uint64 * uint64 → high` idiom, and
     division by a constant (compilers emit multiply-high).
- **Done when:** the new functions are Complete and verified on GCC and Clang
  at O0/O2/O3.
- **Status:** DONE (stacked on G02-T1; see the PR for its base). Evidence:
  `Ir.X86MulAndImulReturnTheHighHalfOfTheProduct`,
  `Ir.X86DivAndIdivReturnTheQuotientAndTheRemainder`,
  `Ir.X86DivideFaultsWhereTheHardwareDivideErrors`,
  `Ir.X86ThirtyTwoBitDivideUsesEdxAndEax`,
  `Ir.VerifierRejectsDivideWithoutItsDivisor`,
  `Ir.VerifierRejectsADivisorTemporaryThatIsNeverDefined`,
  `Ir.X86DivisorInAnArgumentRegisterIsAnInputOfTheSignature`, and the corpus functions
  `c_mulhi_u64`, `c_mulhi_s64`, `c_udiv32`, `c_urem32`, `c_sdiv32`,
  `c_srem32`, `c_udiv64`, `c_urem64`, `c_sdiv64`, `c_srem64`, `c_div10` in
  `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`.
- **Deviations from the steps above:** division needs three operands, so
  `IrStatement` gained a third operand `c` (the divisor). The dividend is the
  pair `a` (high) and `b` (low). The 8- and 16-bit forms are Unsupported. The
  flags after `mul`/`div` are not modelled. The signed corpus functions guard
  `INT_MIN / -1` and division by zero, because the native code traps there;
  the interpreter reports `ir.eval_fault` for both instead of returning 0.

**G02-T3 Bit operations**

- **Steps:**
  1. Lift `bt`/`bts`/`btr`/`btc` (register forms only; memory forms are
     Unsupported), `bsf`/`bsr` (destination undefined when the source is 0:
     the result is Partial unless a zero check dominates; simpler: mark the
     destination undefined and let the oracle catch use), `tzcnt`/`lzcnt`/
     `popcnt`, `bswap`, `movbe`.
  2. Add IR ops `CountTrailingZeros`, `CountLeadingZeros`, `PopCount`,
     `ByteSwap`.
- **Done when:** `c_popcount` is Complete and verified on -O3 builds with
  `-mpopcnt`. Add a corpus variant built with `-march=x86-64-v2`.
- **Status:** IN PROGRESS. Done: `popcnt`, `tzcnt`, `lzcnt`, `bswap` (32 and
  64 bit) and `bt` with a register or immediate index (the IR ops
  `CountTrailingZeros`, `CountLeadingZeros`, `PopCount` and `ByteSwap`).
  Evidence: `Ir.X86PopcntTzcntLzcntAndBswapMatchTheInstructions`,
  `Ir.X86BitTestCarriesTheSelectedBit`, and the corpus functions
  `c_popcount64`, `c_ctz64_guarded`, `c_clz64_guarded`, `c_bswap32`,
  `c_bswap64`, `c_bit_test`. Also fixed: a function containing a direct call
  was reported Complete. It is now Partial, which changed the expected status
  of `_start` in two CLI tests (`cli.decompile_elf_json`,
  `cli.decompile_elf_i386`) from Complete to Partial. Since then: `bts`, `btr`
  and `btc` with a register destination (`Ir.X86BitTestAndSetResetAndComplementWriteTheBit`,
  `Ir.X86BitTestAndSetCarriesTheBitBeforeTheWrite`); `movbe` with a register
  and a memory operand (`Ir.X86MovbeLoadsAndStoresTheBytesReversed`); and the
  `-march=x86-64-v2` corpus variant, where `c_popcount` is Complete and verified
  at O3 with `popcnt`. Still not done, so the task stays IN PROGRESS: `bsf`/`bsr`
  (needs a zero-flag state, or G02-T4 for the guarded form in `c_clz64_guarded`).
  Memory forms of `bt`, `bts`, `btr` and `btc` are Unsupported by design (the bit
  can lie outside the operand).

**G02-T4 Flags across blocks**

- **Goal:** a conditional branch whose flags come from the single predecessor
  block's last flag writer is exact.
- **Steps:**
  1. In the x86 lifter, after lifting all blocks, find blocks whose first
     flag reader appears before any flag writer.
  2. If the block has exactly one predecessor, that predecessor ends in a
     modelled flag writer with no writer after it, and the edge is a
     fall-through or unconditional jump, re-emit the predecessor's
     Compare/Test at the start of the block from the same operands, but only
     if those operands are not redefined in between.
  3. Otherwise keep the branch Partial.
- **Done when:** a hand-written test (`Ir.FlagsFromSinglePredecessorAreExact`)
  passes, and the corpus has no new WRONG.

### G03 AArch64 integer gaps [oracle]

**G03-T1 ccmp/ccmn**

- **Goal:** model conditional compare.
- **Steps:**
  1. Add IR op `CondCompare`: if the condition holds over the current flags,
     flags = compare(a, b); otherwise flags = the immediate nzcv. The
     interpreter must hold flags as an explicit NZCV value for this op. Store
     the `#nzcv` immediate (operand 3) on the statement.
  2. In `lift_aarch64.cpp`, `ccmp`/`ccmn` are modelled flag writers when
     `flags_exact` was already true. Read the `sets_flags` and
     `lift_conditional_select` code first.
- **Done when:** `c_both` and `c_collatz_steps` are Complete and verified at
  -O2 on GCC aarch64 and Apple Clang. Locally, use qemu (section 7).
- **Status:** DONE on GCC 13.3 under qemu-aarch64. Added the IR ops
  `CondCompare` (ccmp) and `CondCompareAdd` (ccmn). The interpreter holds an
  explicit NZCV value after them, and conditions read that value with AArch64
  meanings. A compare or test clears it. `ccmp`/`ccmn` are lifted only when the
  flags before are exact. Otherwise they are Unsupported, so the function is
  Partial. Evidence: `Ir.AArch64ConditionalCompareUsesTheCompareOnlyWhenItsConditionHolds`,
  `Ir.AArch64ConditionalCompareSetsTheImmediateNzcvWhenItsConditionFails`,
  `Ir.AArch64ConditionalCompareNegatedSetsTheFlagsOfTheSum`,
  `Ir.AArch64ConditionalCompareWithoutExactFlagsIsPartial`,
  `Ir.VerifierRejectsAConditionalCompareWithAnOutOfRangeNzcv`. Corpus under
  qemu-aarch64, 59 functions: `c_both` and `c_collatz_steps` are Complete and
  verified at O0, O2 and O3, and no result is WRONG. Not done: Apple Clang was
  not run locally (CI's macOS corpus job covers it).

**G03-T2 Division, high multiply, bit manipulation**

- **Steps:** lift `udiv`/`sdiv`, `umulh`/`smulh`, `umull`/`smull`,
  `clz`/`cls`, `rbit`, `rev`/`rev16`/`rev32`, `extr`, `bfi`/`bfxil`.
- **Pitfalls:**
  - AArch64 division by zero returns 0 and never faults; x86 faults.
  - `INT_MIN / -1` returns `INT_MIN` on AArch64.
  - The interpreter must branch on architecture for these.
- **Done when:** the corpus division functions from G02-T2 are Complete and
  verified on aarch64.
- **Note (added by G02-T2):** the IR ops `MulHighUnsigned`, `MulHighSigned`,
  `DivUnsigned`, `DivSigned`, `RemUnsigned` and `RemSigned` exist, with the
  divisor as the third operand `c`. They fault on a zero divisor or a quotient
  overflow, so AArch64 `udiv`/`sdiv` must guard the zero case in the IR (a
  compare and a conditional select to zero) to match AArch64's result. Do not
  lower them to the faulting op unguarded.
- **Status:** DONE on GCC 13.3 and Clang 18.1 under qemu-aarch64. Done: `udiv` and `sdiv` with the AArch64 results for
  zero divisors and `INT_MIN / -1`, `umulh` and `smulh`, `clz`, `cls`, `rbit`,
  `rev`, `rev16`, `rev32`, `extr`, `bfi` and `bfxil`. The guard is arithmetic,
  not a compare: a compare would write the NZCV state that later instructions in
  the block read. Evidence: `Ir.AArch64DivisionMatchesTheArchitectureAtTheEdges`,
  `Ir.AArch64HighMultiplyIsTheUpperHalf`,
  `Ir.AArch64CountAndReverseInstructionsMatchTheArchitecture`,
  `Ir.AArch64ExtractAndBitfieldInsertMatchTheArchitecture`. The corpus under
  qemu-aarch64 (GCC 13.3): `c_udiv32`, `c_urem32`, `c_udiv64`, `c_urem64`,
  `c_div10`, `c_mulhi_u64` and `c_mulhi_s64` are Complete and verified at O0,
  O2 and O3. Since G03-T4 added `cmn`, `c_sdiv32`, `c_srem32`, `c_sdiv64` and
  `c_srem64` are Complete and verified too, on both compilers. The widening
  multiplies are done as well: `umull`, `smull`, `umaddl`, `smaddl`, `umsubl`,
  `smsubl`, `umnegl` and `smnegl`, each 32-bit source extended to 64 bits before
  the multiply. Evidence: `Ir.AArch64WideningMultiplyUsesTheLow32BitsOfEachSource`.
  On Clang 18.1, `c_sum_to` (which uses `umull`) is Complete at O2 and O3 now.
  The corpus has no WRONG result on any tree.

**G03-T3 AArch64 jump tables**

- **Files:**
  - `src/analysis/cfg.cpp` (read `resolve_jump_table` and `TableSlice`)
  - `tests/unit/decompiler_corpus_test.cpp`
- **Steps:**
  1. Recognise the GCC and Clang pattern:
     - `cmp wN, #K` / `b.hi default` bounds check
     - `adrp`/`add` table base
     - `ldrb`/`ldrh`/`ldr wM, [xT, wN, uxtw #s]`
     - `adr xL, label` / `add xL, xL, wM, sxtb|sxth|sxtw #2`
     - `br xL`
  2. Evaluate the table entries from the file bytes, in the same style as the
     x86 recogniser.
  3. Any doubt → leave the branch unresolved (Partial).
- **Tests:** make `DecompilerCorpus.JumpTableIsRecoveredWithEvidence` run on
  AArch64 instead of skipping.
- **Done when:** that test passes on `ubuntu-24.04-arm` and `macos-15`, and
  `c_switch_dense` is Complete and verified.
- **Status:** DONE on GCC 13.3 and Clang 18.1 under qemu-aarch64. Not yet run
  on `ubuntu-24.04-arm` or `macos-15` (CI is the check for those two). GCC and
  Clang do not give `c_switch_dense` a code jump table on AArch64 (at -O0 it is
  a compare chain, at -O2 a lookup of constants), so the recovery test uses the
  fixture `tests/corpus/jump_table.c` (`jt_dispatch16`). `c_switch_dense` is
  Complete and verified at O0, O2 and O3. Recognised: GCC's form (`b.ls` into
  the table, byte offsets with `add ... sxtb #2`) and Clang's form (`b.hi`
  falling into the table, `uxtb ... lsl #2`); any other shape stays unresolved.
  The switch reads a copy of the compared register taken after the compare,
  since GCC's table code overwrites `x0`. The CFG keeps the last two path
  entries for a block entered through a conditional's taken edge, so the
  compare is in view. In the x86 slice, an unrelated computation with an
  unknown input now leaves its destination unknown instead of failing; only a
  jump that needs that value fails. Evidence: `Cfg.AArch64GccShapedJumpTableIsRecovered`,
  `Cfg.AArch64ClangShapedJumpTableIsRecovered`,
  `Cfg.AArch64TableOnTheOutOfRangeSideIsNotRecovered`,
  `Cfg.AArch64TableEntryOutsideTheCodeIsNotRecovered`,
  `DecompilerCorpus.JumpTableIsRecoveredWithEvidence`,
  `DecompilerCorpus.JumpTableFixtureAgreesWithTheCompiledCode`. The corpus
  counts did not change on any tree. Not done: a function whose cold block lies
  below its entry is rejected by the verifier (see `docs/SUPPORT_MATRIX.md`).

**G03-T4 AArch64 carry chain** (depends: G02-T1; added when G02-T1 landed)

- **Goal:** lift AArch64 `adc`, `adcs`, `sbc`, `sbcs`, `adds`, `subs`, `cmn`
  and `cmp` (`cmn` is `adds` into the zero register), with C and V from the
  existing NZCV model. The IR already has `AddCarry` and `SubBorrow`
  (G02-T1), and `condition_holds(Carry)` already gives AArch64 C.
- **Files:** `src/ir/lift_aarch64.cpp`, the corpus is unchanged.
- **Done when:** `c_add128_hi`, `c_sub128_hi` and `c_add_wraps` are Complete
  and verified on GCC aarch64 at O0, O2 and O3 under qemu. Record the
  counts in `docs/SUPPORT_MATRIX.md`.
- **Status:** DONE on GCC 13.3 and Clang 18.1 under qemu-aarch64 (see the
  follow-up below for `adcs`/`sbcs`). Lifted: `adds` (flags of
  a + b, with an unconditional `CondCompareAdd`), `cmn` (the same, into the zero
  register), and `adc`/`sbc` (`AddCarry`/`SubBorrow`, which read the carry from
  the flags before). The unconditional form is `IrCondition::None` in
  `CondCompare`/`CondCompareAdd`. Lifting `adc`/`sbc` needs exact flags, and a
  AArch64 `adc`/`sbc` without S do not write NZCV, so every carry reader in a block reads the
  same carry. On x86 the carry out of `adc`/`sbb` is not modelled, so a second carry reader in a
  block is Partial. `adcs`/`sbcs` set NZCV from the addition and are modelled. Also fixed in this task: an unsupported
  statement now clears the exact-flags state, so a later `adc` cannot read a
  carry through it. Evidence: `Ir.AArch64CarryChainAddsThenAdcUsesTheSumsCarry`,
  `Ir.AArch64SubtractWithBorrowUsesTheCompareBorrow`,
  `Ir.AArch64CmnAgainstMinusOneSetsTheZeroFlag`,
  `Ir.AArch64AddsSetsTheZeroFlagOfTheSum`,
  `Ir.AArch64CarryWithoutAFlagWriterIsPartial`,
  `Ir.AArch64SecondCarryReaderIsPartial`, `Ir.AArch64AddsWithCarryIsPartial`.
  Corpus under qemu-aarch64, 59 functions: `c_add128_hi`, `c_sub128_hi`,
  `c_add_wraps`, `c_sdiv32`, `c_srem32`, `c_sdiv64` and `c_srem64` are Complete
  and verified at O0, O2 and O3, and no result is WRONG. Not done: SIMD
  (`movi`, `dup`, `fmov`, `ldr d`) and `c_switch_sparse` remain Partial.
- **Follow-up (adcs, sbcs, cross-block flags):** `adcs` and `sbcs` are lifted
  with the IR op `AddCarryFlags`: dest = a + b + C, and NZCV is the flags of the
  addition (C the carry out, V the signed overflow). `sbcs` is the same op on
  NOT(b), as the architecture defines it. The flags after them are exact, so a
  second carry reader can follow. The expected values in
  `Ir.AArch64AdcsAndSbcsSetNzcvLikeTheAddition` are ground truth from running
  the instructions under qemu-aarch64; the earlier test that asserted adcs is
  Unsupported was replaced, because the limitation it recorded is what this
  removes. Also: a `cmp` or `tst` whose flags are still current at the end of a
  block that falls through into a block with one predecessor is repeated at the
  start of that block (`Ir.AArch64FlagsFromSinglePredecessorAreExact`; the
  negative cases are `Ir.AArch64FlagsRewrittenAfterTheCompareStayPartial` and
  `Ir.AArch64FlagsFromAddsDoNotCarryAcrossBlocks`). This is what makes
  `c_switch_sparse` Complete and verified on GCC at O0, O2 and O3. Corpus under
  qemu-aarch64, 59 functions: GCC O0 58/59, O2 58/59 (was 57), O3 52/59 (was
  51); Clang O0 56/59, O2 53/59, O3 53/59 (unchanged). No result is WRONG on any
  tree. All 30 `Ir.AArch64*` tests pass natively, and the AArch64 corpus, IR
  and CFG tests (125) pass under qemu on both cross trees.

### G04 Decompiler readability

The rule for every transformation in this gap: it must preserve meaning, and
the oracle must prove it. Add a mode to the corpus test that interprets the
IR before and after each pass on all 48 vectors. Any difference fails, even
for Partial functions.

**G04-T0 Transformation checker** (depends: none; do this first)

- **Files:** `tests/unit/decompiler_corpus_test.cpp`, `src/ir/ir.cpp`
- **Steps:**
  1. Add `donkey::run_ir_passes(IrFunction&, const PassOptions&)` with a hook
     that records the function after each pass.
  2. In the test, evaluate every recorded version and compare.
- **Tests:** `DecompilerCorpus.EveryPassPreservesSemantics`
- **Done when:** it runs with the current passes (signature inference, struct
  recovery) and passes.
- **Status:** DONE. Evidence: `DecompilerCorpus.EveryPassPreservesSemantics`
  (every pass, every corpus function, O0/O2/O3, 48 vectors) and
  `DecompilerCorpus.EveryPassCheckRejectsAChangedMeaning` (a pass that turns an
  addition into a subtraction is reported) and
  `DecompilerCorpus.EveryPassCheckRejectsAChangedPartialFlag` (setting or
  clearing `IrFunction::partial` alone is reported). Green `ci` run on the
  first G04-T0 commit, 7588286: https://github.com/palaashatri/donkey/actions/runs/41299348751
  (PR palaashatri/donkey#26). The current passes only annotate the function, so the
  checker confirms that they leave results unchanged; it does not yet cover
  passes that rewrite statements. The corpus outcome report is identical to
  before the change.

**G04-T1 Register alias canonicalisation**

- **Goal:** `eax`/`rax` and `w8`/`x8` become one variable with explicit
  widening and narrowing.
- **Files:** `src/ir/ir.cpp`, `src/ir/registers.h`
- **Steps:** rewrite each register operand to its family (`register_family`)
  with an explicit `ZeroExtend` where a 32-bit write zero-extends: x86-64
  `eax` writes and AArch64 `w` writes. 16- and 8-bit x86 writes merge: emit
  the merge explicitly.
- **Done when:** the note "register aliases are not canonicalised" is removed
  from both lifters, and G04-T0 passes.

- **Status:** DONE. Every register operand is its family, so `eax`, `ax`, `al`,
  `rax`, and `w8`/`x8` are one variable. A 4-byte write zero-extends (the rule the
  interpreter already applied, so it stays a width of 4 on the family). A 1- or
  2-byte write, and a write to `ah`, is an explicit merge with the other bytes of the
  family, and a read of `ah` is a shift. A conditional write keeps the old value
  when its condition fails, and a 32-bit `cmov` zero-extends either way, as the
  hardware does. The note "register aliases are not canonicalised" is gone from both
  lifters. Evidence: `Ir.X86NarrowWritesMergeIntoTheFamily`,
  `Ir.X86DoubleWordWritesZeroExtend`,
  `Ir.X86ConditionalMoveOfADoubleWordZeroExtendsEvenWhenItFails` (the last checked on
  hardware), and the corpus outcome report is identical to the one before the change.
  `DecompilerCorpus.EveryPassPreservesSemantics` passes. The pseudocode now shows
  narrow reads of a family with their width, as in `(u8)rax`.

**G04-T2 SSA, copy and constant propagation, dead code elimination**

- **Steps:**
  1. Build SSA. Dominators exist in the verifier; reuse them.
  2. Propagate copies and constants where the source has one definition and
     no intervening store can alias it. Treat every memory store as a barrier
     for loads from unknown addresses.
  3. Remove definitions with no uses and no side effects.
  4. Leave SSA by merging non-interfering variables.
- **Done when:** G04-T0 passes, and the median pseudocode line count across
  the corpus drops. Record before/after in the PR.
- **Status:** DONE with deviations. Implemented: copy propagation of register
  copies and constants within a block (`propagate_copies`), removal of temporaries
  nothing reads (`remove_dead_temporaries`), and removal of pure register writes whose
  value no later statement reads, with liveness over the blocks
  (`remove_dead_register_writes`). Calls, loads, stores, unsupported statements, and the
  registers that a return or the caller relies on (stack, frame, callee-saved, and
  return registers) are never removed. Not done, from the steps above: SSA (steps 1
  and 4) and memory forwarding across stores (step 2). The "done when" measure is the
  total of the pseudocode statement lines over the corpus, not the median: the median
  over 59 functions did not move at every level (AArch64 O2 and O3 stayed at 6), so the
  test asserts on the total. Totals, before to after: x86-64 O0
  1111 to 1026, O2 517 to 474, O3 707 to 664, O3-x86-64-v2 702 to 658; AArch64 (GCC)
  O0 1112 to 1058, O2 520 to 516, O3 737 to 733. Evidence:
  `DecompilerCorpus.EveryPassPreservesSemantics` (every pass checked on the corpus
  vectors), `DecompilerCorpus.StatementPassesShortenThePseudocode`, native ctest, and
  the AArch64 corpus under qemu-aarch64.

**G04-T3 Loop and condition recovery**

- **Steps:**
  1. Recognise `for (init; cond; step)` from a header with one back edge and
     an increment just before it.
  2. Make `break`/`continue` explicit.
  3. Simplify `!(a < b)` → `a >= b`, integer-only. Floating-point negation is
     not an inverse because of NaN; never do it for floats.
- **Done when:** G04-T0 passes and the corpus loop functions print a `for`.
- **Status:** PARTIAL. Done: a loop whose body is a single block that repeats
  itself (the header ends in the test that repeats it) is recognised, and a branch to
  the next block is a fall-through, so a function with an early return now prints
  `if (...) { return ...; } else { ... do { ... } while (...); ... }` instead of labelled
  blocks. The `c_sum_array` corpus function (x86-64 O2) is the example. Not done: the
  `for` form. A bottom-tested loop is printed as `do { } while`, which is exact. Turning
  it into `for (init; cond; step)` would move the step in front of the test, and that is
  only equal when the loop is entered with the test true, which needs a proof from the
  entry guard.
  A loop compiled with its test after its body and entered by a jump to the test
  (GCC and Clang at -O0) is now laid out with the test first and printed as a `while`: the
  pass `arrange_loop_tests` swaps the two blocks, negates the test and renumbers the
  references, which is exact, and `forward_compare_loads` reads a counter that a compare
  takes straight from memory when nothing else reads the register. `c_sum_array` at -O0
  prints `while (*(u32 *)(rbp - 0x8) < *(u32 *)(rbp - 0x1c)) { ... }` with no labels.
  Evidence: `Ir.StructuresRotatedLoopAsWhile` (its result is checked by the interpreter),
  `Ir.ACompareReadsTheMemoryOfALoadThatNothingElseReads`,
  `Ir.ALoadIsKeptWhenItsRegisterIsReadAfterTheCompare`, and
  `DecompilerCorpus.EveryPassPreservesSemantics` with the two passes in its list. Still not
  done. A counted loop whose counter is in memory, the -O0 form, now prints as `for`: the
  planner takes the init as a store or an assign, and the step as the three statements that
  an add to memory lifts to (a load into a temporary, the add, a store), printed as one
  update `M = M + c`. `c_sum_array` at -O0 prints `for (*(u32 *)(rsp - 0x8) = 0x0;
  *(u32 *)(rbp - 0x8) < ...; *(u32 *)(rbp - 0x8) = *(u32 *)(rbp - 0x8) + 0x1)`. Evidence:
  `Ir.StructuresCounterInMemoryAsFor`. Guarded `do-while` loops from `-O2`/`-O3` now also
  print as `for (init; cond; step)` when provably equivalent (`plan_guarded_for_loops` in
  `src/ir/structure.cpp`, checked in `src/ir/structure_check.cpp`): either the entry guard's
  false edge goes straight to `loop.exit` and its condition matches the latch condition (folding
  the `if` into the `for`, with at most a branch-only preheader between them), or the entry
  guard stays outside and a bounded `ValueFact` check over the guard and preheader proves the
  latch condition holds on entry. Both require a constant non-zero `add`/`sub` step whose register
  is not written elsewhere in the body, no statement after the step reading/writing it or flags
  before the latch compare, no `continue` skipping the step, and an integer `Compare`/`Test`
  (never `FCompare`). Measured on Windows MinGW GCC 16.2 (`donkey_corpus_O0`/`O2`/`O3`, exported
  `c_*` functions): `for` counts move 4→4 at `-O0`, 0→7 (of 10 `do-while` loops: `c_call_loop`,
  `c_count_eq`, `c_dot`, `c_fib`, `c_fill`, `c_index_of_max`, `c_sum_array`) at `-O2`, and 0→3
  (of 5 `do-while` loops: `c_call_loop`, `c_fib`, `c_index_of_max`) at `-O3`, with 0
  `oracle_rejections`. `c_sum_array` prints `for (; rcx != rdx; rcx = rcx + 0x4)` inside its
  `else` branch at `-O2`; `c_lib_memcpy_sum` stays `do-while` because its step is read inside the
  body, and `c_popcount`/`c_lib_count_words` stay `do-while` because they have no constant
  `add`/`sub` step. The task stays PARTIAL: `-O3` auto-vectorised `while (1)` loops with `goto`
  scalar tails (including `c_sum_array` at `-O3`), loops with `continue` skipping the step, and
  non-constant steps do not print as `for`, and the fixed 1,986-function Ubuntu sample was not
  re-measured on Windows. Evidence: `Ir.StructuresGuardedDoWhileCounterAsFor`,
  `Ir.StructuresGuardedDoWhileWithBranchOnlyPreheaderAsFor`,
  `Ir.StructuresGuardedDoWhileWithEarlyReturnAndInterleavedStepAsFor`,
  `Ir.StructuresMultiBlockGuardedDoWhileWithBreakAsFor`, the negative
  `Ir.GuardedDoWhile*` and `Ir.GuardedForCheckRefusesWrongGuardPolarityAndContinue` tests,
  `DecompilerCorpus.EveryPassPreservesSemantics`,
  `DecompilerCorpus.EveryPrintedFunctionPassesTheControlFlowCheck`, and
  `DecompilerCorpus.EveryKeptStatementIsPrinted`. The printed init/step text is checked by
  construction of the planner and by those tests, while `check_structured_control_flow` checks
  both the guard and latch edges and condition text.
  Step 2 is done for `break`. A branch from a loop body to the loop's exit prints
  `break;`, and the body's exit is the one the loop's own test leaves to, with the blocks
  the header dominates below it included (so a `break` block that no path back to the
  header passes through still belongs to the loop). Before this, such a branch printed
  nothing and the loop repeated, which is wrong. A `break` inside a switch is not printed:
  the function falls back to labels. `continue` was already emitted for branches to the
  header. Evidence: `Ir.BranchToTheLoopExitInsideTheBodyIsBreak` (fails without the change),
  `Ir.LeavingTheLoopFromInsideASwitchIsNotStructured` (the switch guard; disabling it makes
  the test fail), and the full native suite (409 of 409).
  Step 3 for integers was already done: the complement table prints `!(a < b)` as
  `a >= b`, and floating-point compares do not take that path. Evidence:
  `Ir.NegatedIntegerComparisonIsWrittenAsItsComplement`.

**G04-T4 Names and locals from DWARF**

- **Steps:** when DWARF has a function's parameters and locals (DW_OP_fbreg
  locations), name the matching stack slots and arguments. Read
  `src/binary/dwarf.cpp` and `include/donkey/binary/debug_info.h`. Names are
  display-only; user renames (G12) always win.
- **Done when:** a test on the `-g` debuggee shows the real parameter names.
- **Status:** PARTIAL. Done: a function's parameters that arrive in registers take the
  names of the debug information's parameters, in order. `apply_debug_parameter_names`
  (`include/donkey/ir/debug_names.h`, `src/ir/debug_names.cpp`) applies them only when the
  counts match, every debug parameter is a scalar of the size and class of the register the
  function reads, and the names are distinct C identifiers; a structure or array passed by
  value is refused, because it cannot be matched by position. It renames the parameters and
  the pointer structures that refer to them, and it changes no type or statement. Evidence:
  `DecompilerCorpus.ParameterNamesComeFromTheDebugInformation`, which shows `u32 value` for
  `donkey_module_answer` in the `-g -O0` module fixture, and a refusal case. Done (CLI): the
  frame slots are named too; see `apply_debug_stack_names`. Not done: optimised code, nested blocks. At `-O0` the argument is stored to a frame slot (`*(u32 *)(rsp - 0x4) = rdi`), and
  the slot keeps its address form. The reader records `DW_OP_fbreg` locations of the direct
  children of a subprogram whose frame base is `DW_OP_call_frame_cfa`, as
  `DebugFunction::stack_slots` (`DebugStackSlot`: name, type, CFA offset, parameter flag,
  line). Evidence: `DebugInfo.StackSlotsGiveCfaOffsetsOfParametersAndLocals` on
  `tests/fixtures/debuggee/locals.c` (`donkey_locals_sum`: -36, -40, -24, -20). Not done:
  the decompiler does not yet map a CFA offset to the `rbp - n` address the frame uses, so
  the frame-local names are not shown, and nested lexical blocks are not read. The
  decompiler also spells integer types by width (`u32`), not by their C names; the name is
  the debug information's and the type spelling is the decompiler's.

**G04-T5 Goto structuring: no whole-function labels** (depends: G04-T3 and the goal 8 work in
`docs/AUDIT.md`; W1 branch `agent/ir/G04-T5-goto-structuring`)

- **Goal:** a function with verified IR prints as structured C. A `goto` is printed only for an
  edge that no structured form can express, and the printer says how many there are. A second
  oracle checks the printed control flow against the IR, edge for edge.
- **Why a dominator-based emitter and not region collapsing:** the brief allows a better design
  with an explanation. Collapsing a graph by rules needs a second graph rewrite each time a goto
  is chosen, and its termination depends on the rewrite. An emitter that prints each block once,
  with gotos as the only escape, terminates by construction (recursion is bounded by the block
  count), and its output is checked by the oracle below, so a wrong choice is caught either way.
- **Files:** `src/ir/structure.cpp` (tagged lines; the gate on the candidates),
  `src/ir/structure_goto.cpp` (new; the goto structurer, the last stage), `src/ir/structure_check.cpp`
  (new; the control-flow check), `src/ir/ir_internal.h` (line tags; the rule bits), the source list
  in the top-level `CMakeLists.txt` (explicit), `src/ir/ir.cpp` (the note),
  `apps/donkey-cli/commands.cpp` (the class name), `tests/unit/ir_test.cpp`,
  `tests/unit/decompiler_corpus_test.cpp`, `tools/audit/sample_list.py`.
- **Steps:**
  1. Tag every printed line with its structural role: statement of block b, if/else open or
     close (with the block and whether the printed condition is the complement of the IR
     condition), while or for open, switch open, case, default, break, continue, return, goto,
     label. The text is unchanged; `DecompilerCorpus.*` and `Ir.*` must stay green.
  2. The oracle: rebuild the control flow from the tags (sequence, if/else, while, break,
     continue, return, goto, switch with C fall-through between case arms) and compare each
     block's successors with the IR's, edge for edge, including which arm a condition's true
     side enters. Run it on every corpus function and, in the measurement, on all 1,986.
  3. The goto structurer, tried after the existing structurers (so a function that structures
     today keeps its goto-free output): an emitter that prints each block once. A branch to the
     next block by fall-through, to the innermost loop's header as `continue`, or to its follow
     as `break` is structured; anything else is `goto` to a label on the target. A conditional
     branch becomes if/else at its immediate post-dominator. A loop is the natural loop of its
     back edges, printed as `while (test)` when its header is a pure test, else `while (1)`.
     The rules are switchable for the tests (one bit each).
  4. The note: a function printed with gotos says `N goto(s) where control flow has no
     structured form`; a function printed without gotos has no structure note. The labelled
     whole-function form is kept for invalid graphs, which verified IR does not produce, and
     for graphs that nest deeper than `kMaxStructureNesting` (128 levels); none of the 1,986
     sampled functions is labelled.
- **Tests (each rule has one that fails with the rule switched off; the failure is shown once in
  a commit message):** a fall-through rule, if/else, if without else, while, while with a
  pure-test header, break, continue, switch, goto forward into a join with several predecessors,
  goto out of a loop, goto into a loop body (irreducible). `Ir.FallsBackToLabelsForIrreducibleControlFlow`
  is replaced by a test of the new note and gotos (it asserted the labelled form, which goal 4
  removes). The oracle has a test that fails on a deliberately broken rule (shown once).
- **Measurement:** the same 1,986 functions (`tools/audit/results/list_final.json`), Release
  build, before and after: whole-function labelled count (target 0), goto-free functions (must
  not drop), functions with gotos, total gotos and the largest per function, oracle mismatches
  (target 0), and the runtime (structuring may not make decompilation more than 25% slower).
- **Done when:** the measurement in `docs/AUDIT.md` (W1 section) shows the numbers above, the
  three build trees and the desktop UI suite pass, and the PARITY, SUPPORT_MATRIX and DESIGN
  §17.2 rows agree with the evidence.
- **Status:** DONE, measured in `docs/AUDIT.md` (W1); goto reduction (W1b) decided 2026-11-17 and done (small-block copies, compound conditions). No function of the
  fixed 1,986-function list is printed as labelled blocks (985 before), and every printed structure
  passes the control-flow check, on the corpus and on the list (0 candidates refused). Structured
  without goto: 1,001 before, 1,000 after. Two functions left that set (`openssl` `0xa9b70`, `libc`
  `0x97ec0`): their old output printed a switch's case blocks a second time, which the switch rule now
  refuses; one function joined it (`libsqlite3` `0xa5c40`). Gotos: 986 functions, 16,232 in all,
  largest 409. Measured at `d5e9350` and again at `443a2da`, after the merges of phase A's
  review rounds (the same counts).
  The open decision, whether to copy small shared blocks and recover compound conditions to remove
  most of them, was decided on 2026-11-17: yes (W1b below), with the copy bounded by block size and
  by total growth, and every result still passing the control-flow check.
- **W1b (goto reduction):** DONE in part (2026-11-17, `docs/AUDIT.md` W1b): small blocks that return or
  only jump on are copied in place of a goto (`kGotoRuleCopy`, at most 4 statements, at most 64
  copies per function); this also threads a goto through a block that only jumps. Gotos
  16,232 -> 14,644, functions with gotos 986 -> 919, 0 candidates refused, openssl +3.8% time.
  `Ir.LeavingTheLoopFromInsideASwitchCopiesTheExit` (was `...PrintsGotos`),
  `Ir.RuleCopyPrintsASmallExitInPlaceOfItsGoto`, `Ir.RuleCopyLeavesALargeBlockAsAGoto`.
  Compound conditions: DONE (2026-11-17, `docs/AUDIT.md` W1b). A test whose block holds only its
  test, is reached only from another test, and shares one target with it prints with that test as
  one `if (a && b)` or `if (a || b)` (`kGotoRuleCompound`); the tag names the second test, and the
  control-flow check lowers it to the two branches and checks both, edge by edge. Gotos 14,644 ->
  14,319, functions with gotos 919 -> 916, 0 candidates refused, no measurable time cost.
  Re-measured after G24-T3 (#67) ended blocks at no-return calls: `main` 15,712 gotos in 984
  functions, W1b 13,713 in 913 (-12.7%), Complete 177 both.
  CI: [run 44264049339](https://github.com/palaashatri/donkey/actions/runs/44264049339) at `e49d58f`
  (headless on Linux x86-64 and arm64, macOS and Windows, and the desktop shell under Xvfb), which runs
  every `Ir.Rule*` and `Ir.Check*` test above.
  `Ir.RuleCompoundPrintsTwoTestsAsOneCondition`, `Ir.CheckRefusesACompoundConditionWithTheWrongForm`.
- **Loop copies after a split (2026-12-08, G04-T3/T5):** DONE in part. The split of an
  irreducible function can leave a loop header with two entries from outside, which no emitter
  modelled. The fallback, only when it runs on a split function (`run_fallback(true)` from the split
  stage), now prints a second entry to a loop as a copy of the loop (`fb_emit_loop_copy`) when the
  loop's body is at most 16 statements and the copies of the function at most 64, and its follow is
  a return block (printed again after the copy within the return-copy bound of 8 statements per
  block and 64 per function). Bounds and shapes: `Ir.ASecondEntryLoopCopiesUpToTheCopyBound` (13
  statements in the loop's first block prints Structured, 14 stays GotoStructured),
  `Ir.SplitsAnIrreducibleFunctionIntoAReducibleOne` (Structured with no goto; before, GotoStructured
  with one goto), `Ir.IrreducibleControlFlowIsStructuredByACopiedSecondEntryLoop` (was
  `Ir.IrreducibleControlFlowPrintsGotoNotLabelledBlocks`; no goto, the loop printed once per entry).
  Every printed candidate still passes the control-flow check, which is the gate; no verified
  structure is lost (the native suite passes except the two tests that already fail on this host).
  The fixed 1,986-function list was not re-measured: this change was built and tested on Windows,
  where the list's system binaries are not available. A stand-in was measured on the same host,
  `ucrtbase.dll` with `decompile --json --max-functions 1000` (the CLI before and after the change,
  39.0 s and 39.2 s): 500 structured and 500 with gotos, 4,727 gotos, 7 irreducible, before and
  after; no function changed. Allowing the copy in the whole fallback, not only on a split,
  structured one more function of the 1,000 (4,726 gotos); it was not kept because it changes the
  flat output of the check-chain shape. So the shape is landed and verified by unit tests, and the
  goto reduction on real code is not yet measurable.

### G05 Type system and user types

**G05-T1 Type store** (depends: none)

- **Files:**
  - `include/donkey/project/types.h` (new)
  - `src/project/types.cpp` (new)
  - `src/project/project.cpp`
  - `CMakeLists.txt` (explicit source list)
  - `tests/unit/project_test.cpp`
- **Steps:**
  1. Define the types: `TypeId`; kinds integer (width, signedness), float,
     pointer, array (count), struct and union (fields: name, offset, type,
     bitfield optional), enum (width, members), typedef, function
     (return type, parameters, calling convention).
  2. Each type records its provenance: `user`, `dwarf`, `pdb`, `inferred`,
     `library`.
  3. Bump the project schema to v5: add `types`, `type_fields` and
     `type_applications(address, kind, type_id)`, with a migration from
     v1-v4.
  4. Map DWARF types (already parsed) into the store when debug info is
     attached.
- **Tests:**
  - `Types.RoundTripThroughTheProject`
  - `Types.MigratesFromSchemaV4`
  - `Types.RejectsCyclesWithoutPointer` (a struct containing itself by
    value)
  - `Types.SizeAndAlignmentFollowTheAbi`
- **Done when:** the tests pass; old projects open; the size and alignment of
  every DWARF struct in the debuggee match DWARF's `DW_AT_byte_size`.
- **Status:** DONE. `TypeTable` (in `include/donkey/project/types.h`) holds kinds (void,
  integer, float, pointer, array, struct, union, enum, typedef, function) with provenance;
  `validate` checks every reference, rejects a type that contains itself by value
  (`type.contains_itself`), checks ABI sizes, aligned member offsets and the padded struct or
  union size, and `size_of`/`alignment_of` follow the same rules. The project stores the table
  in schema v5 (`types`, `type_fields`, `type_enumerators`, `type_applications`), with a
  migration from v4 and the older schemas (`replace_types`, `types`, `set_type_application`,
  `type_applications`). `types_from_debug_info` maps the DWARF types of a debuggee; it needs
  `DW_AT_encoding` for base types, which the reader now records. `attach_debug_types` merges
  them into an existing table: a type is matched only within its (name, size, kind) bucket and
  only when it is structurally equal to the candidate (fields with their offsets, enumerators,
  typedef target, alignment and the rest, with recursive types compared coinductively), so two
  local `struct S` with different members stay apart while the same struct from two compilation
  units keeps one entry; an unnamed type is never merged, since it has no identity. A type that
  refers to a DIE the reader did not record, or whose layout the ABI rules refuse, is dropped
  with everything that depends on it and reported as `type.dwarf_skipped`, never guessed, and a
  merge that would not validate attaches nothing and reports it. `Project::import` attaches
  them with the image in one transaction when the caller passes `ImportOptions::debug_info`;
  `donkey-cli project save` reads the DWARF first and prints the counts (the JSON has
  `types_added`, `types_reused` and `types_skipped`), and the desktop's Save passes the loaded
  document's debug information.
  Evidence: `Types.RoundTripThroughTheProject`, `Types.MigratesFromSchemaV4`,
  `Types.RejectsCyclesWithoutPointer`, `Types.SizeAndAlignmentFollowTheAbi`,
  `Types.DwarfStructsMatchTheirByteSize` (every struct and union of the debuggee against its
  `DW_AT_byte_size`), `Types.AttachSkipsTypesThatCannotBeRepresented`,
  `Types.AttachMergesOnlyStructurallyEqualTypes` (same name and size with different members,
  enumerators or typedef targets are kept apart; a recursive struct compares equal to its copy),
  and `Types.ImportAttachesDwarfTypesDeduplicatedAcrossUnits` (the fixture
  `tests/fixtures/dwarf/types_a.c` and `types_b.c`: two compilation units with a struct with
  members, a nested struct, a union, an enum, a typedef and duplicate types, plus a struct
  whose `_Atomic` member the reader does not record), all passing on Windows x64, Debug and
  Release; the Linux and macOS legs have not run this change. Bit-fields
  are not recovered from DWARF (the reader does not record their bit offsets), and enumerator
  values are not recorded either: those are DWARF reader gaps, not type-store gaps. The `C`
  declaration parser is G05-T2.

**G05-T2 C declaration parser**

- **Steps:**
  1. Write a bounded parser for a C subset: struct, union, enum, typedef,
     pointers, arrays, function prototypes, and fixed-width integer names.
  2. Exclude the preprocessor, expressions other than integer constants, and
     C++.
  3. Limits: maximum input 1 MiB and maximum nesting 64.
- **Tests:** `Types.ParsesCDeclarations`, `Types.ParserErrorsAreLocated`
  (line and column), and a fuzz target `fuzz_cdecl`.
- **Done when:** the tests pass and the fuzz target runs 60 s clean.
- **Status:** DONE on Linux x86-64. `parse_c_declarations`
  (`include/donkey/project/cdecl.h`, `src/project/cdecl.cpp`) parses the subset into
  `TypeDefinition`s with ABI layout (natural alignment, padded size, `long` and `char`
  signedness from `CDeclarationOptions`), refuses input over 1 MiB and nesting over 64
  with `cdecl.*` codes, and reports `line L, column C:` for every syntax error. The result
  goes through `TypeTable::validate` before it is returned, so an array too large for 64
  bits is refused with `cdecl.invalid_type`. Evidence: `Types.ParsesCDeclarations` and
  `Types.ParserErrorsAreLocated`, all seven `Types.*` tests, and the headless ctest suite
  pass on Linux x86-64 with `-Werror`. `fuzz_cdecl` (clang 18, libFuzzer, ASan and UBSan)
  ran 679,144 inputs in 61 s with no finding. Not supported: function
  pointers and other parenthesised declarators (bit-fields and integer constant expressions
  were added for G22-T2's review, 2026-11-19),
  variables, K&R definitions, octal literals, preprocessor lines and C++. Residual: the
  macOS and Windows CI legs have not run this yet.

**G05-T3 Apply types and propagate in the decompiler** [oracle-checked]

- **Steps:**
  1. A type applied to a function prototype changes the IR signature.
  2. A pointer-to-struct argument turns `*(a0 + 8)` into `a0->field`.
  3. Types flow forward through copies and loads.
  4. The printer uses the field names.
- **Done when:** G04-T0 still passes (types never change semantics), and a
  test applies `struct corpus_point *` to `c_point_sum` and prints `p->z`.
- **Status:** DONE for the steps, with the AArch64 corpus leg unrun (see the end). Done: steps 1,
  2 and 4, and the done-when test. `apply_prototype`
  (`include/donkey/ir/prototype.h`, `src/ir/prototype.cpp`) takes an `IrPrototype` (return
  width, parameters with width, class and an optional pointee structure with named members)
  and changes names and types only. It refuses a prototype whose arity, widths, classes or
  return width differ from the inferred signature, and a pointee whose members do not match
  every access the function makes through that parameter (offset and width). A refusal
  leaves the function unchanged. The printer shows `(struct corpus_point *p)` and `p->z`,
  and no inferred `a0_fields` block. Evidence: `DecompilerCorpus.AppliedPrototypeNamesStructFields`
  (the value of `c_point_sum` on a concrete `corpus_point` is the same before and after
  the prototype, 120) and `DecompilerCorpus.AppliedPrototypeThatContradictsTheFunctionIsRefused`.
- Step 3 (types flow forward) is done on x86-64. A structure member may itself be a pointer
  to a structure (`IrTypeField::pointee`). After the prototype is applied, a must dataflow
  over the blocks gives each register that provably holds a parameter, or a pointer member
  of one, on every path, and names its member accesses (`p->next->value`), through copies
  and loads alike; only an access that matches a member at the same offset and width is
  named. Evidence: `Ir.APointerMemberLoadedFromATypedParameterIsFollowedToItsPointee` (the
  value is 42 before and after), `Ir.AFollowedPointerTypeSurvivesACopy`,
  `Ir.AFollowedPointerAccessAtAnotherWidthIsNotNamed` and
  `Ir.AFollowedPointerAtAJoinNeedsBothPaths`.
  `forward_slot_copies` also crosses block boundaries now: the slot values at a block's
  entry are the intersection of its predecessors' exits, so an 8-byte reload of a spilled
  parameter in a successor block is a copy of the register that was stored, while neither
  the slot nor the register has changed. Copy propagation then carries the copy into the
  accesses, and the pointer structure is recovered before the printer runs. Evidence:
  `Ir.ASlotReloadedInAnotherBlockIsForwarded`,
  `Ir.ASlotStoredOnOnePathOnlyIsNotForwardedAtTheJoin`,
  `Ir.ASpilledParameterReloadedFromItsSlotIsAccessedThroughTheParameter`,
  `Ir.ASlotThatIsStoredAgainIsNotForwardedFromTheFirstStore` and
  `DecompilerCorpus.AppliedPrototypeReachesAnO0SpilledParameter` (a prototype applied to
  the -O0 `c_point_sum` prints `p->z` and keeps the value). The G04-T0 pass checker
  (`DecompilerCorpus.EveryPassPreservesSemantics`) and the differential corpus still pass:
  types never change what the function computes. The Debug and Release headless suites pass
  on Windows x64, where only `DecompilerCorpus.JumpTableIsRecoveredWithEvidence` and
  `DecompilerCorpus.ParameterNamesComeFromTheDebugInformation` fail, as they do on the base
  commit; the Linux, macOS and AArch64 legs have not run this change.
- The AArch64 spilled parameter is done. An unoptimised AArch64 build reloads the parameter
  into `x0`, the register it arrived in, and then overwrites `x0` with each member it reads, so
  the slot is the only home of the pointer. The type flow now tracks frame slots too: an 8-byte
  store of a typed register records the value the slot holds, a full-width reload restores it
  to the destination, and a write to the slot, to an overlapping slot or to the slot's base
  register ends it (a write to the register the value was stored from does not, because the
  slot holds a copy). Evidence:
  `Ir.AArch64SpilledStructParameterIsAccessedThroughTheParameter` (real AArch64 machine code
  in that shape: `p->x`, `p->z` and `p->tag` print and the value, 110, is the same before and
  after), `Ir.ASpilledParameterIsOnlyCarriedByAFullWidthReload` (a 4-byte reload does not carry
  the pointer where an 8-byte one does) and
  `Ir.ASpilledParameterAccessAtAnUnknownOffsetStaysUntyped`.
  `DecompilerCorpus.AppliedPrototypeReachesAnO0SpilledParameter` now asserts the member names
  on AArch64 as well; its AArch64 leg has not run, because this was written on a Windows x64
  host where the corpus is x86-64.
- Not done: the conversion from a `TypeTable` to an `IrPrototype` is written by the caller (the
  tests do it); the CLI and UI that would do it are G05-T4.

**G05-T4 UI and CLI**

- **Steps:**
  1. CLI: `donkey-cli project type add <db> <file.h>`,
     `project type list <db> [--json]`,
     `project type apply <db> <image-id> <address> <type-name>`.
  2. UI: a Types panel (list, edit the declaration text with parse errors
     shown) and "Set type…" on a function or stack slot. Use the shared
     components in `src/ui/components`.
  3. Undo and redo through the existing annotation history.
- **Tests:** CLI tests in `tests/CMakeLists.txt`, and a UI script
  `tests/ui/types.donkeyui` that applies a type with the keyboard and
  asserts the pseudocode.
- **Status:** PARTIAL. Done: step 1. `donkey-cli project type add|list|apply` exist and
  are tested in `tests/CMakeLists.txt` (`cli.project_type_*`, seven tests, repeatable).
  `add` parses a header with the G05-T2 parser, merges the declarations into the project's
  type table and reports a parse error with its line and column; `list` prints the types
  (text or `--json`); `apply` stores a type for an address, as a prototype when the type is
  a function and as a data slot otherwise.
- Done: step 2 for listing, inspecting and applying. The Types window
  (`show_types_`, `views::types` in `src/ui/panels_view.cpp`, opened from View → Types or the
  palette's Show Types) lists the open document's type store with a shared search field, a
  filter over names (an unnamed type by its declaration) and keyboard Up/Down selection. It
  shows the selected type's kind, provenance, C declaration, ABI size and alignment (from
  `TypeTable::size_of`/`alignment_of`, or why there is none), its fields with offsets and types,
  and its enumerators. "Set type…" and the palette's Set Type… apply the selected type to the
  local the Decompiler's rename gesture acts on (a parameter or a frame slot), through the same
  Type local editor the palette's Type Local command uses; the editor shows the session's parse
  or store error and stays open. A type chosen from the panel is applied by id
  (`Session::set_local_type_id`, `resolve_local_type_id` in `donkey/project/local_types.h`), so
  two types that share a name cannot be confused; an edited field resolves as typed, as before.
- Done: step 3 for local types. The edit is one `AnnotationEdit` in the session's existing undo
  history, so Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z (or the palette's Undo/Redo) take it back and
  reapply it. Evidence: `Session.LocalTypeByIdSetsUndoRedoAndRefusesBadIds` (set, undo, redo,
  refusals for a bad key, an unknown id and a function type, clear and undo) and
  `LocalTypeResolve.ATypeResolvesByIdEvenWhenItsNameRepeats`, plus `tests/ui/types.donkeyui`
  (`ui.script_types`), which opens a project the CLI built from the debuggee with
  `tests/fixtures/types/ui-types.h`, lists two types, selects `ui_point`, checks "size 8,
  alignment 4" and `struct ui_point`, sets it on main's first parameter, and asserts
  `struct ui_point a0` in the Locals list and the pseudocode before undo, redo and undo. The
  script passed on Windows x64 (dev-windows, software renderer); the Linux and macOS UI legs
  have not run it.
- Not done: the decompiler still does not read the stored applications, so `apply` changes no output
  (the conversion from a `TypeTable` to the `IrPrototype` of G05-T3 is still written by hand, in the
  test); and the AArch64 spilled-parameter case of T3 remains.
- Done: type-store editing in the desktop Types panel and `Session` (add, edit, remove user-defined
  types with undo/redo and save/reopen persistence via `Project::replace_types` off the render
  thread). `Add type...`, `Edit type...`, `Remove type` buttons and matching command-palette entries
  open a multiline C declaration editor modal (`Ctrl+Enter` or `Save`), keeping the modal open on
  parse/validation errors with the located `line L, column C:` message verbatim. Non-`User` types
  (`type.not_user`) refuse both edits and removals; types referenced by other types (`type.in_use`)
  and types referenced by project type applications (`type.applied`) refuse removals honestly
  without cascading silently. `Session::edit_type` permits compatible edits of referenced or
  applied types, and rejects a replacement when any `FunctionPrototype` application's type (direct
  or via typedef chain) stops naming a function. Self-referential
  edits remap pointer targets back to the preserved `TypeId`. Evidence:
  `Session.TypeStoreAddEditRemoveUndoRedoAndPersist`,
  `Session.TypeStoreRefusesNonUserAndAppliedTypesAndNoProject`, and `tests/ui/types_edit.donkeyui`
  (`ui.script_types_edit`, passed on Windows x64 `dev-windows`, software renderer; Linux and macOS
  UI legs pending).

### G06 PDB

Format references (public): the LLVM documentation "The PDB File Format"
and Microsoft's microsoft-pdb repository (MIT). Read them; implement in your
own code.

**G06-T1 MSF container**

- **Files:**
  - `include/donkey/binary/pdb.h` (new)
  - `src/binary/pdb.cpp` (new)
  - `fuzz/fuzz_pdb.cpp` (new)
  - `tests/unit/pdb_test.cpp` (new)
- **Steps:**
  1. Read the superblock, the block map and the stream directory.
  2. Reject any block index past the file, any stream that is too large,
     and any cyclic or overlapping block lists, with stable codes
     (`pdb.bad_block`, ...).
- **Fixtures:** build a tiny program with `clang-cl /Zi` or MSVC on the
  `windows-2022` runner at test time. Never commit a PDB from closed
  software. A tiny one you generated from `tests/fixtures/` sources can be
  committed, with provenance in `tests/fixtures/README` or the manifest.

**G06-T2 Symbols and matching**

- **Steps:**
  1. Read the PDB info stream (GUID, age) and match it to the PE's CodeView
     RSDS record in the debug directory (`src/binary/pe.cpp`). A mismatch is
     reported, never silently used.
  2. Read the DBI stream (modules, section contributions), the public and
     global symbol streams (`S_PUB32`, `S_GPROC32`, `S_LPROC32`) and their
     names. Give names to functions, with provenance "PDB <guid> <age>".
     They never override user renames.

**G06-T3 Types**

- **Steps:** read the TPI stream: `LF_STRUCTURE`, `LF_CLASS`, `LF_UNION`,
  `LF_ENUM`, `LF_POINTER`, `LF_ARRAY`, `LF_PROCEDURE`, `LF_FIELDLIST`,
  `LF_MEMBER`, `LF_MODIFIER`, and the base types. Map them into the G05 type
  store.
- **Depends:** G05-T1.
- **Done when:** a fixture struct's fields, offsets and sizes match the
  source.
- **Status:** DONE for C structs, enums and C++ classes without virtual bases.
  `tests/fixtures/pdb/cxx` is an MSVC 19.44 x64 PDB built from `cxx.cpp` (its PROVENANCE.md has
  the commands): a class hierarchy with vtables, a class after a non-polymorphic base, an
  abstract class and virtual bases. `PdbReader.ReadsCppClassesWithBasesVftablesAndMethods`
  checks the class records, the base offsets, the vfptr entries, the vftable shapes and the
  methods (including pure introducing virtual ones); `PdbTypes.MapsCppClassLayoutsWithTheirBases`
  checks that base subobjects and vfptrs become fields in address order, that each mapped class's
  size is the padded end of its layout, and that the class with virtual bases is reported and
  left out. Not done: a virtual base class has no fixed offset, so it is not mapped; `LF_DERIVED`
  is read, but MSVC emits none for this fixture, so it is untested; `LF_VFUNCOFF` and 32-bit
  layouts are untested (the fixture is 64-bit).

### G07 Separate and compressed debug info

`symserver.h` builds symbol-server (SymSrv) and debuginfod URLs and cache paths from a PDB or build identifier. It is library code only and performs no network I/O: nothing downloads a file.

**G07-T1 Compressed DWARF**

- **Steps:**
  1. Add zlib (zlib licence, allowed) through the pinned-dependency mechanism
     in `cmake/`. Update `THIRD_PARTY_NOTICES` and the SBOM.
  2. Decompress SHF_COMPRESSED sections (`Elf64_Chdr`, ELFCOMPRESS_ZLIB) with
     an output cap of 256 MiB per section.
  3. ZSTD sections are decoded by an own RFC 8878 decoder (done, see G07 status).
- **Tests:** build the debuggee with `-gz=zlib` in `tests/CMakeLists.txt`,
  then `DebugInfo.CompressedSectionsAreRead`.

**G07-T2 .dSYM, .gnu_debuglink, build-id**

- **Steps:**
  1. Given a binary, look for:
     - `<binary>.dSYM/Contents/Resources/DWARF/<name>`, matched by LC_UUID
     - `.gnu_debuglink` next to the binary, with its CRC32 checked
     - `/usr/lib/debug/.build-id/xx/rest.debug`
  2. Add a CLI flag `--debug-file PATH`.
  3. A mismatch is a diagnostic, never silently used.
- **Tests:** on macOS CI, build the debuggee and run `dsymutil`. On Linux,
  use `objcopy --only-keep-debug` and `--add-gnu-debuglink`.
  **Status:** the lookup, UUID check, `--debug-file` and the refusal of a
  mismatched bundle are DONE on Linux (`SeparateDebug.DsymFindsTheBundleWhoseUuidMatches`,
  `SeparateDebug.ADsymWithAnotherUuidIsRefused`, `SeparateDebug.AMachOExecutableWithoutItsBundleIsNotFound`,
  `cli.debuginfo_dsym`, `cli.debuginfo_debug_file`, `cli.debuginfo_debug_file_mismatch`). The
  fixture is `tests/fixtures/dsym`, made with `ld64.lld-18` and `llvm-dsymutil`. The same check
  runs with Apple's `dsymutil` on macOS CI: the test module's dSYM is written by `dsymutil` in the
  build, and `cli.debuginfo_json` reads it (macOS headless and macOS packages jobs of run
  42373314116 and 42373314115 at 6c7505a).

### G08 SIMD (after G01)

**Representation decision (the plan the rest of G08 follows).** Two ways to
represent a 128-bit vector were considered.

1. *True vector values.* A 16-byte IR value type: `IrOperand` widths of 16
   (`valid_width` in `src/ir/ir.cpp`, `mask()` and the register file in
   `src/ir/eval.cpp`, whose values and whose `IrEvalMemory::read`/`write`
   are `uint64_t`), 16-byte memory accesses in the interpreter, width checks
   in every pass that assumes at most 8 bytes (`src/ir/optimize.cpp`,
   signature inference in `src/ir/abi.cpp`), and a printer type for a vector.
   This is the representation G08-T3 below adopts for AVX and NEON, where
   lanes are shuffled and widened and a lane decomposition stops being
   readable. It is a change to the IR's value model, not to one lifter.
2. *Lane decomposition onto the existing scalar operations (adopted for
   G08-T1).* Already today an XMM register is two 8-byte IR registers, `xmmN`
   (lanes 0-1) and `xmmN_hi` (lanes 2-3), and the packed logical operations
   and `movaps`/`movapd` register forms lower onto them (G01-T2). For an
   operation with no cross-lane effect and no lane-ordering rule beyond each
   lane's own — packed FP add/sub/mul/div and packed moves — lowering each
   lane with the scalar operation is exact, *provided* the scalar operation
   is exact per lane, which G01-T1 checked against native execution:
   a NaN operand is returned quieted with its payload kept (the first NaN
   when both are NaN), an invalid operation (inf - inf, 0 * inf, 0 / 0)
   gives the architecture's default NaN (x86 negative), and rounding is
   round-to-nearest. The interpreter forces round-to-nearest for one
   evaluation (`NearestRounding` in `src/ir/eval.cpp`) and implements those
   NaN rules explicitly instead of trusting host arithmetic, so a packed
   lane and a scalar lane with the same bits get the same result bits. The
   packed forms were checked the same way: `Ir.PackedSingleArithmeticMatchesNativeLanes`
   and `Ir.PackedDoubleArithmeticMatchesNativeLanes` carry expected bits from
   running the packed instructions natively, including a signalling NaN in
   lane 1, an invalid operation in another lane and a denormal in a third
   lane of the same instruction, so a per-lane rule that differed for packed
   forms would fail there.

**Lanes and widths.** `ps` is four float lanes (4 bytes each, lanes 0-3),
`pd` is two double lanes (8 bytes each): a `pd` lane is one of the two
existing 8-byte halves directly; a `ps` lane is extracted from its half
(mask/shift into a temporary), operated on at width 4, and merged back
keeping the other lane. A 128-bit memory operand is two 8-byte accesses,
the second at the address plus 8 (little-endian, as both x86-64 ABIs are).
Lanes beyond these — 16/32/64-bit integer lanes, 256-bit AVX lanes, NEON
lanes — are G08-T2 to T4, and each needs its own per-lane rule checked
before it is lowered this way (a widening or saturating integer lane is
*not* the scalar operation of that width).

**What is not modelled, and stays Partial.** Everything the scalar forms
already leave Partial applies per lane: the MXCSR rounding mode (and with
it FTZ/DAZ and the MXCSR exception flags) is not modelled, so a function
using packed arithmetic is Partial with the scalar forms' note ("floating-point
results assume the MXCSR rounding mode is round to nearest..."), and the
differential corpus evaluates it under round-to-nearest without claiming it
Complete. A 128-bit access's alignment or page-crossing fault is not
modelled (no load's fault is; a split store can also leave the low half
stored where the real store faults first — the interpreter stops with an
error either way, so no agreeing result is claimed for a faulting access).
A `__m128` *argument* is not seeded above its low lane and a `__m128`
*result* is read back only in its low 64 bits, so a packed *store* of a high
lane that nothing in the function wrote is Partial (the note says so) —
storing it would claim bytes the evaluator filled with zero; a high lane
that only moves between registers or is operated on under the inferred
scalar signature keeps the existing `movaps` behaviour (G01-T2). Vector
arguments and results by value are G08-T3's, with the 16-byte value model. Vectorised *loops* stay Partial for the instructions
they still need (shuffles, unpacks, horizontal adds, broadcasts, compares
to mask, integer packed ops, remainders), not for the packed arithmetic
they already use.

**Printer.** There is no vector type to print yet, so a packed operation
prints as its lanes: one scalar FP line per double lane (`xmm0 = xmm0 +
xmm1; /* double */` and the `xmm0_hi` line), and extract-operate-merge lines
per single lane, each FP line marked `/* float */`. That is verbose and it
must not be tidied into pretending a scalar loop or a fabricated intrinsic
call: it shows exactly the lane operations the IR contains. When G08-T3
adds vector values, the printer gains the intrinsic form
(`v_add_ps(a, b)`) instead, and the lane lines go away with the
decomposition. Stage 3 does this for the packed arithmetic and moves;
the shuffle/unpack lane lines remain (see the stage 3 status below).

**G08-T1 packed FP arithmetic and moves, x86-64** (depends: G01-T1, G01-T2)

- **Files:** `src/ir/lift.cpp`; `tests/corpus/corpus_simd.c` (new);
  `tests/CMakeLists.txt`; `tests/unit/decompiler_corpus_test.cpp`;
  `tests/unit/ir_test.cpp`.
- **Steps:**
  1. Lift `addps`/`addpd`, `subps`/`subpd`, `mulps`/`mulpd`, `divps`/`divpd`
     with an XMM register or 128-bit memory source, lane by lane as above.
  2. Lift `movaps`/`movapd`/`movups`/`movupd` in the register and memory
     forms the encodings allow (register-register was already modelled for
     `movaps`/`movapd`).
  3. `tests/corpus/corpus_simd.c`: straight-line intrinsics over lane
     buffers (`void f(const float*, const float*, float*)` and the `double`
     forms; pointer arguments are general registers on System V and Win64,
     and every lane is observed in memory, which a `__m128` argument or
     result could not be — see the limits above), built at -O2 with SSE2 on
     x86-64 GCC/Clang.
- **Tests:** `Ir.PackedSingleArithmeticMatchesNativeLanes`,
  `Ir.PackedDoubleArithmeticMatchesNativeLanes`,
  `Ir.PackedFormsLiftLaneWiseAndUnknownPackedFormsStayUnsupported` (the
  MXCSR Partial reason, no `Unsupported` left, pseudocode verifies — showing
  the float lanes until G08-T3 stage 3 replaced them with `v_add_ps` — and
  `haddps` stays `Unsupported`), and
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` (every lane bit
  for bit against the compiled function, NaN payloads included; arithmetic
  functions evaluated although Partial, for the reason given there).
- **Done when:** those tests pass on the Windows x86-64 GCC host (the host
  this slice was built on) with no other corpus result changed, and the
  packed functions contain no `Unsupported` statement. Linux x86-64 and
  Clang runs are CI's to confirm; AArch64 is not touched.
- **Status:** DONE for this scope on that host (evidence: the four tests
  above). What it does not do is the rest of this section.

**G08-T2 x86 SSE2 integer packed subset** (depends: G08-T1) — PARTIAL:
moves, wrap-around add/subtract, saturating arithmetic,
the low/widening multiplies, compare-to-mask, the integer logicals, the
packed shifts and `pshufb` done, legacy and VEX forms; the rest below
stays open.

- **Goal:** `movdqa`/`movdqu`, `paddd`/`psubd` and the other integer packed
  arithmetic at 8/16/32/64-bit lanes, `pand`/`por`/`pxor` with a memory
  source (the register forms exist), `pcmpeqd` and friends (compare to
  all-ones mask per lane), `pshufd`. Per-lane integer rules are exact only
  where the lane operation is the scalar operation of that width (no
  saturation, no widening); `paddsw`-style saturating forms and
  `pmuludq`-style widening forms are modelled only with their own IR
  semantics or stay Partial.
- **Files:** `src/ir/lift.cpp`, `src/ir/eval.cpp` if a saturating form gets
  an IR op, `tests/corpus/corpus_simd.c`, `tests/unit/ir_test.cpp`.
- **Tests:** unit lanes of the same shape as G08-T1 (edge lanes: carry out
  of one lane must not enter the next), then corpus functions in
  `corpus_simd.c`.
- **Status:** PARTIAL. Done, stacked on G08-T1 (PR #156's branch): `movdqa`/
  `movdqu` register and memory forms, and `paddb`/`paddw`/`paddd`/`paddq` +
  `psubb`/`psubw`/`psubd`/`psubq` at 1/2/4/8-byte lanes, lowered lane-wise
  with the generalised `integer_lane`/`insert_integer_lane` helpers (the
  64-bit lanes are the two halves directly; narrower lanes extract, operate
  at the lane width, and merge back keeping the other lanes). Wrap-around
  is exact in the IR's integer ops, so these functions are Complete, not
  Partial: evidence `Ir.PackedIntegerArithmeticMatchesNativeLanes`
  (native bits at every width, including a byte-lane carry that must not
  cross into the next lane, and the self-source `paddd xmm0, xmm0`),
  `Ir.PackedIntegerMovesCopyAllBytes`, and the nine new `simd_*_i*`
  functions of `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`
  (all Complete). Also done (the MSVC CI fix, stacked on the same branch):
  the `movq`/`movd` lane moves between an XMM register and a 64/32-bit memory
  operand or GP register — a `movq` load zeroes the high lane, a `movd` load
  zeroes bits 127:32, stores write their lane only — plus `movlps`/`movhps`/
  `movlpd`/`movhpd` (load one lane keeping the other; store one lane) and
  `movlhps`/`movhlps`. Evidence: `Ir.PackedMovqLaneMovesMatchNativeBytes`,
  `Ir.PackedMovdLaneMovesMatchNativeBytes` and
  `Ir.PackedMovlpsMovhpsKeepTheOtherLane` (hand-encoded bytes, including the
  MSVC-shaped `movq` copy pair and the high-lane zeroing cases); the MinGW
  host cannot reproduce MSVC's /Od codegen for the corpus copies, so the
  MSVC `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` run in CI
  is the final proof for those functions. Also done (the G08-T2 remainder slice, stacked on G08-T3 stage 4):
  saturating `paddsb`/`paddsw`/`paddusb`/`paddusw` and
  `psubsb`/`psubsw`/`psubusb`/`psubusw`, the multiplies `pmullw`, `pmulld`
  (SSE4.1; hand-encoded proof only, the corpus builds at `-msse2`) and
  `pmuludq`, the compares-to-mask `pcmpeqb`/`pcmpeqw`/`pcmpeqd`, and
  `pand`/`por`/`pxor` with a 128-bit memory source (their register forms
  lift through the same per-half logic; only `pxor` register existed
  before). The saturating, widening-multiply and compare forms get their
  own wide IR operations (`SaturatingAdd/SubSigned/Unsigned`,
  `MultiplyUnsignedDwords`, `CompareEqualMask`), modelled only at widths
  16/32 with the lane widths their instructions define (saturating 1/2,
  widening input 4, compare 1/2/4); `pmullw`/`pmulld` reuse the scalar
  `Mul` at lane widths 2/4, whose masked per-lane product is exactly the
  low bits kept. Legacy forms lift at width 16 like stage 3, memory
  sources loaded whole; the logicals keep their two-halves form, the
  memory source read by `packed_halves` before either half is written.
  Evidence (Windows GCC host, MinGW GCC 16.2): expected bytes produced by
  a native intrinsics program (`_mm_adds_epi8` and friends,
  `_mm_mullo_epi16/32`, `_mm_mul_epu32`, `_mm_cmpeq_epi8/16/32`,
  `_mm_and/or/xor_si128`), re-derived independently in Python from the
  Intel per-lane rules (clamp ranges, low product bits, even-lane widening,
  all-ones masks) and agreed byte for byte, with encodings confirmed by
  the assembler — `Ir.PackedSaturatingArithmeticMatchesNativeLanes`,
  `Ir.PackedMultiplyFormsMatchNativeLanes`,
  `Ir.PackedCompareEqualMasksMatchNativeLanes` and
  `Ir.PackedLogicalMemoryFormsMatchNativeBytes` (hand-encoded bytes,
  memory and register forms, self-source cases included), and sixteen new
  `simd_*` corpus functions of
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` (42 packed
  corpus functions in all, the new ones Complete). Fail-before on the
  stage-4 base: those four tests and the corpus test failed (`paddsb`
  unsupported), and pass now; the wide boundary pins narrow honestly
  (`Ir.Wide16PackedArithmeticBoundariesStayRejected` and
  `Ir.Wide32BoundariesStayRejected`: a packed `Mul` at lane widths 2/4
  verifies now, lanes 1/8 and every other remainder lane width stay
  rejected, as does a scalar-width remainder operation). Not done, still
  Unsupported by test
  (`Ir.PackedRemainingIntegerFormsStayUnsupported` pins `pmulhw`,
  `pmulhuw`, `pmaddwd` and `pcmpeqq` — `pshufb` and the shifts have since
  been done, next paragraph): the high multiplies, `pmaddwd`, `pcmpeqq`,
  horizontal forms, and the VEX forms of this slice's instructions. Measured effect on the -O3 integer
  corpus (Windows GCC host): of its 42 packed moves, 35 (`movdqa` 29,
  `movdqu` 6) and of its 36 packed integer arithmetic instructions, 32
  (`paddd` 31, `psubd` 1) now lift; the vectorised loops stay Partial,
  their first unmodelled instruction now deeper in the loop (`psrldq` in
  `c_sum_array`, `psrlq` in `c_dot`, `punpckhbw` in `c_bytes_sum`, per the
  corpus report; the `movd` transfers that blocked `c_count_eq`/`c_fill`
  at that measurement now lift too), which is the
  shopping list G08-T5 starts from. The remaining static counts in that
  build are `pmuludq` 4, `pshufd` 12, `punpck*` 14, `pcmpeqd` 2.
Re-counted for the remainder slice on this host (objdump over
  `libdonkey_corpus_O3.dll`, 3,340 instructions before and after — the
  integer corpus source is unchanged): `pmuludq` 4 and `pcmpeqd` 2 are
  still present and now lift, so all 36 packed integer arithmetic
  instructions of that build (`paddd` 31, `psubd` 1, `pmuludq` 4) lift;
  no saturating, `pmullw`/`pmulld`, `pcmpeqb`/`pcmpeqw` or `pand`/`por`
  instruction occurs in it (`pxor` 6, already lifted). The five
  vectorised loops stay Partial (checked with the CLI on this build):
  `pmuludq` no longer appears in `c_dot`'s unsupported list and `pcmpeqd`
  no longer in `c_count_eq`'s; their first unmodelled forms are now
  `psrldq` (`c_sum_array`, `c_count_eq`, `c_bytes_sum`) and `psrlq`
  (`c_dot`, `c_bytes_sum`), and `c_fill` has no unsupported instruction
  but stays Partial for its undetermined return register. The corpus
  Complete counts do not change with this slice. Also done (the G08-T2
  shifts slice, stacked on the remainder slice): the packed shifts
  `psrlw`/`psllw`/`psraw`, `psrld`/`pslld`/`psrad`, `psrlq`/`psllq`, the
  byte shifts `psrldq`/`pslldq`, and `pshufb` (SSSE3), legacy forms at
  width 16 and VEX forms at widths 16/32 (three-operand; a variable count
  is the low 64 bits of a 128-bit XMM register or memory operand, loaded
  at 16 bytes for the 256-bit forms). They get their own wide IR
  operations (`PackedShiftLeft`, `PackedShiftRightLogical`,
  `PackedShiftRightArithmetic`, `PackedByteShiftLeft`,
  `PackedByteShiftRightLogical`, `PackedShuffleBytes`), modelled only at
  widths 16/32 with the lane widths their instructions define (per-lane
  2/4/8, arithmetic right at 2/4 since no `psraq` exists, byte shifts at
  lane width 16, `pshufb` at 1). The count is never masked to the lane
  width: at or past it a logical or left lane shifts to zero and an
  arithmetic lane to its sign fill, a byte count of 16 or more gives zero
  in its 128-bit lane (the two lanes of a 256-bit value shift within
  themselves, and `pshufb` indexes within its own lane, zeroing the byte
  when the index high bit is set). Evidence (Windows GCC host, MinGW GCC
  16.2, i7-14700F with SSSE3/AVX2): expected bytes from a native
  intrinsics program (`_mm_srli_epi16` and friends, the `_mm256_` forms
  for VEX, `_mm_shuffle_epi8`) over counts 0, 1, 15, 16, 31, 32, 63, 64,
  255, 2^63 and 2^64-1, re-derived independently in Python from the Intel
  per-lane rules (143 legacy cases and the VEX-256 cases agreed byte for
  byte), with encodings and Capstone operand shapes confirmed by the
  assembler (the `66 0f 71/72/73` immediate groups, the `66 0f
  d1/e1/f1`, `d2/e2/f2`, `d3/f3` variable forms, the byte-shift groups and
  `66 0f 38 00`; the assembler rejects a GP-register count for these
  forms, so none is modelled) —
  `Ir.PackedShiftImmediateFormsMatchNativeLanes`,
  `Ir.PackedShiftVariableCountFormsMatchNativeLanes`,
  `Ir.PackedShuffleBytesMatchNativeLanes` and
  `Ir.PackedShiftVexFormsMatchNativeLanes` (hand-encoded bytes;
  immediate, memory, register-count and self-source forms), and thirteen
  new `simd_*` shift corpus functions of
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` (55 packed
  corpus functions in all, the new ones Complete; `pshufb` has no corpus
  function because the packed corpus builds at `-msse2`, so the
  hand-encoded lanes test carries it, like `pmulld`). Fail-before on the
  remainder-slice base: those four tests and the corpus test failed
  (`psrlw` unsupported), and pass now; the wide boundary pins hold the
  new operations to their lane widths (`Ir.Wide16PackedArithmeticBoundariesStayRejected`
  and `Ir.Wide32BoundariesStayRejected`). Not done, still Unsupported by
  test (`Ir.PackedRemainingIntegerFormsStayUnsupported` now pins the MMX
  `psrlw mm0, mm1`, `pmulhw`, `pmulhuw`, `pmaddwd` and `pcmpeqq`): the
  high multiplies, `pmaddwd`, `pcmpeqq`, horizontal forms, and every MMX
  form (the VEX forms of the remainder slice are done, above). Measured
  effect on the -O3 integer corpus (Windows GCC host, objdump over
  `libdonkey_corpus_O3.dll`, 3,340 instructions before and after — the
  integer corpus source is unchanged): its 19 packed shift instructions
  (`psrldq` 13, `psrlq` 5, `psrld` 1) are still present and now all lift
  (no `pshufb`, left shift, arithmetic shift or variable-count shift
  occurs in it). The five vectorised loops stay Partial (checked with
  the CLI on this build), but no longer for any unmodelled instruction:
  `c_sum_array`, `c_dot`, `c_count_eq` and `c_bytes_sum` (and `c_fill`,
  which never had a shift) now have no Unsupported statement and stay
  Partial only for their undetermined return register (rax vs xmm0).
  The corpus Complete counts do not change with this slice. Also done (the
  G08-T2 VEX remainder slice, stacked on the shifts slice): the
  three-operand VEX forms of the remainder slice -- `vpaddsb`/`vpaddsw`/
  `vpaddusb`/`vpaddusw`, `vpsubsb`/`vpsubsw`/`vpsubusb`/`vpsubusw`,
  `vpmullw`/`vpmulld`/`vpmuludq`, `vpcmpeqb`/`vpcmpeqw`/`vpcmpeqd` and
  `vpand`/`vpor`/`vpxor` -- at width 16 (XMM) and 32 (YMM, two 128-bit
  lanes), reusing the legacy forms' wide IR operations and per-lane rules
  over the whole value (the interpreter's packed helpers take the total
  byte count; `vpmuludq` multiplies the even 32-bit lanes of each 128-bit
  lane). The integer logicals get a wide `And`/`Or`/`Xor` statement (the
  bitwise rule is its own per-bit rule at any width; the verifier admits it
  at widths 16/32 with no lane width), and a VEX.128 write zeroes bits
  255:128 of its destination as every width-16 write does. Evidence
  (Windows GCC host, MinGW GCC 16.2, i7-14700F with AVX2): expected bytes
  from a native intrinsics program (`_mm_`/`_mm256_` adds/subs, mullo,
  mul_epu32, cmpeq, and/or/xor) re-derived independently in Python from the
  Intel per-lane rules, all agreeing byte for byte, and the exact
  hand-encoded sequences executed natively (through a Win64-to-SysV
  argument shim) reproducing the same bytes --
  `Ir.PackedVexRemainderFormsMatchNativeLanes` (47 cases: every form at
  widths 16 and 32 with a register source, memory sources, self-source
  forms and the upper-lane zeroing after a 256-bit load). Fail-before on
  the shifts-slice base: that test failed (`vpaddsb` unsupported) and
  passes now; no corpus function is added (the packed corpus builds at
  `-msse2`, so it has no VEX codegen) and the packed corpus results do not
  change (`DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`,
  `DecompilerCorpus.EveryPassPreservesSemantics`). Not done, still
  Unsupported by test: the saturating horizontal forms
  (`phaddsw`/`phsubsw`), `pmaddubsw`, `pmulhrsw` and every MMX form (the IR
  has no mm register file). Measured effect on the -O3
  integer corpus: none -- the build has 3,340 instructions and no
  VEX-encoded instruction at all, so its packed integer counts are
  identical before and after this slice.

  Also done (the G08-T2 shuffle slice, based on `origin/main` `10ff667` as baseline): legacy
  SSE2 `pshufd` and `punpcklbw`/`punpcklwd`/`punpckldq`/`punpcklqdq`,
  `punpckhbw`/`punpckhwd`/`punpckhdq`/`punpckhqdq` lift as whole 16-byte
  statements (`IrOp::PackedShuffleDwords` at lane width 4 with a 1-byte
  immediate order, `IrOp::PackedUnpackLow` and `IrOp::PackedUnpackHigh` at
  lane widths 1, 2, 4 or 8; printing `v_shuffle_epi32`, `v_unpacklo_epi*`,
  `v_unpackhi_epi*`). Width 16 only: width 8, width 32, invalid lane widths
  and non-constant-byte `pshufd` orders are rejected by both `verify_ir` and
  `eval.cpp`. VEX forms (`vpshufd`, `vpunpck*`), MMX forms, the remaining
  shuffles, and NEON stay Unsupported/unimplemented. Evidence (Windows x64,
  MinGW-w64 GCC 16.2.0): `tests/unit/simd_shuffle_test.cpp` (`SimdShuffle.*`:
  12 immediates including `0x00`, `0xFF`, `0x1B`, `0xE4`, `0x4E`, all 8
  `punpck*` forms, register, `src == dst` and memory sources, distinct byte
  patterns, unmapped/short-mapped memory bounds checks, flag preservation,
  negative verifier/evaluator checks, and MMX/VEX Unsupported pins),
  compared bit-for-bit against both the Intel SDM formulas and real compiled
  SSE2 intrinsics (`<emmintrin.h>`), plus `IrJson.EveryOpHasAStableName`
  (loop extended through `IrOp::PackedUnpackHigh`). Measured on
  `libdonkey_corpus_O3.dll` (3,270 instructions by `objdump` on this host):
  all 26 static shuffle/unpack instructions (`pshufd` 12, `punpcklwd` 6,
  `punpcklbw` 3, `punpckhwd` 2, `punpckldq` 2, `punpckhbw` 1) now lift with
  zero `Unsupported` statements; in `decompiler-corpus-report.json`
  (90 functions per level, Windows GCC 16.2.0): O2 `Partial/not-evaluated`
  5->4 (`c_bytes_sum` now agrees), O3 10->4 (`c_sum_to`, `c_dot`,
  `c_count_eq`, `c_bytes_sum`, `c_fill`, `c_lib_memcpy_sum` now agree; zero
  `ir.eval_unsupported` left at O3), O3-x86-64-v2 8->4 (`c_sum_to`,
  `c_count_eq`, `c_fill`, `c_lib_memcpy_sum` now agree; `c_bytes_sum` stays
  blocked on `pmovzxbw`). Complete counts are unchanged (O0 80, O2 75, O3 70,
  O3-x86-64-v2 71) because those functions remain Partial for inferred Win64
  signatures (and `xmm6`/`xmm4` caller-save reads in `c_lib_memcpy_sum`).

  Also done (the G08-T2 high-multiply/horizontal slice, stacked on the VEX
  remainder slice): the high multiplies `pmulhw`/`pmulhuw` (signed and
  unsigned high halves of each 16-bit product), the paired multiply-add
  `pmaddwd` (adjacent signed 16-bit products summed into 32-bit lanes,
  wrapping at 0x80000000 as Intel documents), the 64-bit compare
  `pcmpeqq` (the existing compare-to-mask operation at lane width 8), the
  and-not logical `pandn`/`vpandn` (a wide and-not statement), and the
  horizontal add/subtract `phaddw`/`phaddd`/`phsubw`/`phsubd` (adjacent
  lanes paired within each operand's 128-bit lane), legacy SSE forms at
  width 16 and VEX forms at widths 16/32. New IR operations:
  `MultiplyHighSigned`, `MultiplyHighUnsigned`, `MultiplyAddAdjacent`,
  `PackedHorizontalAdd`, `PackedHorizontalSub` and `AndNot`, all wide-only
  at their instructions' lane widths (2 for the multiplies and `pmaddwd`,
  2/4 for the horizontal forms, no lane width for and-not). Evidence
  (Windows GCC host, MinGW GCC 16.2, i7-14700F with AVX2): expected bytes
  from native AVX2 intrinsics (`_mm_mulhi_epi16`/`epu16`, `_mm_madd_epi16`,
  `_mm_cmpeq_epi64`, `_mm_andnot_si128`, `_mm_hadd`/`hsub_epi16/32` and the
  `_mm256_` forms) re-derived independently in Python from the Intel
  per-lane rules, all agreeing byte for byte, and the exact hand-encoded
  sequences executed natively (through the Win64-to-SysV shim)
  reproducing the same bytes --
  `Ir.PackedRemainingIntegerFormsMatchNativeLanes` (42 cases: legacy and
  VEX forms, register and memory sources, self-source forms and the
  upper-lane zeroing). Fail-before on the VEX remainder head: that test
  failed (`pmulhw`/`pcmpeqq` unsupported) and passes now; four new
  `simd_*` corpus functions (`simd_mulhi_i16`, `simd_mulhi_u16`,
  `simd_madd_i16`, `simd_andn_i`; 52 packed corpus functions in all;
  `pcmpeqq` and the horizontal forms are SSE4.1/SSSE3 and are proved by
  the hand-encoded test, the corpus building at `-msse2`). Measured effect
  on the -O3 integer corpus: none -- the build has 3,340 instructions and
  no VEX-encoded instruction at all.

**G08-T3 true vector values, AVX, vector arguments** (depends: G08-T1)

- **Goal:** the 16-byte value model of decision (1) above, in stages that
  each keep the corpus green: verifier and interpreter widths and memory
  accesses first, then the register file, then printing `v_add_ps(a, b)`-
  style intrinsic forms, then VEX-encoded 256-bit forms (two 128-bit lanes,
  upper-lane zeroing on VEX.128 writes, `vzeroupper` as a no-op on values)
  and `__m128`/`__m256` arguments and results seeded and read back whole.
  A lane decomposition of a 256-bit operation onto four 64-bit registers is
  not attempted: it would need the same register-file change for less gain.
- **Files:** `include/donkey/ir/ir.h`, `src/ir/ir.cpp`, `src/ir/eval.cpp`,
  `src/ir/abi.cpp`, `src/ir/lift.cpp`, `src/ir/optimize.cpp`, the corpus.
- **Stage 1 status:** PARTIAL — the first stage only (verifier and
  interpreter widths and memory accesses), stacked on G08-T2. `valid_width`
  accepts 16, but only `assign`, `load` and `store` may use it: every other
  statement kind at width 16, a 16-byte constant (an `IrOperand` constant is
  64 bits), a 16-byte parameter and a 16-byte return width are rejected by
  `verify_ir`. The interpreter executes a width-16 move as one value
  (`IrWideValue`, two 64-bit halves) through `IrEvalMemory::read_wide` /
  `write_wide`, one region-checked 16-byte access, and fails every other
  width-16 statement with `ir.eval_unsupported` instead of truncating it to
  64 bits (the fail-before run showed the old interpreter silently returning
  a result for a 16-byte add). A wide register's halves are its canonical
  slot and the existing `<canonical>_hi` slot (`xmm0` / `xmm0_hi`), so the
  8-byte views keep seeing the matching half; the general register file is
  stage 2, as are the printer's intrinsic forms (stage 1 prints a wide
  access as `u128`), VEX/AVX and vector arguments. No lifter emits width 16
  yet — packed forms still lower to two 8-byte halves — so no corpus result
  changes: evidence is `Ir.Wide16LoadAssignStoreCopiesSixteenBytes` (a
  hand-built wide load/assign/store, and its survival of `run_ir_passes`,
  copying the same bytes as the native `movdqu` copy, plus the half-view
  coherence above), `Ir.Wide16OutsideLoadAssignStoreStaysRejected` and
  `Ir.WideMemoryAccess16RoundTripsAndChecksBounds`, with
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` (26 packed
  functions) and the rest of `DecompilerCorpus.*` unchanged on the Windows
  x86-64 GCC host. `src/ir/abi.cpp` and the frame check still assume at most
  8 bytes; width 16 reaches neither from the lifter, and stage 2/3 must
  revisit them before any lifter adoption.

**G08-T4 AArch64 NEON subset** (depends: G08-T3's value model, or a
lane decomposition of the `v` register's two 64-bit halves if that proves
exact for the chosen forms)

- **Stage 2 status:** PARTIAL — the register file only, stacked on stage 1.
  The interpreter's register file now holds each register whole as one
  128-bit cell (`IrWideValue` per canonical register in `src/ir/eval.cpp`):
  an 8-byte read of `xmm0` sees the cell's low half and of `xmm0_hi` its high
  half, an 8-byte write touches only the named half, and a width-16 move
  reads or writes the whole cell whatever view the operand spells (stage 1
  paired the canonical slot with a sibling `<canonical>_hi` slot, so the
  halves were two independent registers to every pass). The passes track the
  halves of a cell the same way (`src/ir/optimize.cpp`): a width-16 read
  keeps both halves live, a width-16 write kills both and forgets copy and
  slot facts for both, while width-8 accesses keep their previous per-view
  behaviour exactly. Signature inference (`src/ir/abi.cpp`) no longer
  infers a rejected 16-byte parameter for a register read at width 16 before
  any write: the parameter stays 8 bytes (the seeded low half) and the
  function is Partial, until vector arguments are seeded whole (a later
  stage). Fail-before evidence on stage 1 (`d86b767`, hand-built IR evaluated
  directly and after `run_ir_passes`): the high half of a width-16 store
  came back zeroed (dead-write elimination dropped the `xmm0_hi` write),
  a width-8 read of `xmm0_hi` after a width-16 write returned the stale
  copy source's bytes (`0xc1` throughout), slot forwarding replaced a
  width-8 slot load by the register's new high half (`0x28`..`0x2f` for the
  stored `0x18`..`0x1f`), and a width-16 argument read made `verify_ir`
  reject the function (`ir.bad_parameter`). After this stage all four pass
  (`Ir.Wide16RegisterFileKeepsTheHighHalfThroughThePasses`,
  `Ir.Wide16RegisterFileWideWriteForgetsHalfCopyFacts`,
  `Ir.Wide16RegisterFileSlotForwardingForgetsWideWrites`,
  `Ir.Wide16ArgumentReadStaysAnEightBytePartialParameter`), with the stage 1
  `Ir.Wide16*` tests, `Ir.Packed*` and `DecompilerCorpus.*` unchanged on the
  Windows x86-64 GCC host (26 packed corpus functions; the two corpus
  failures on this host fail identically on stage 1). Still rejected or
  unsupported: width-16 arithmetic and every other non-move width-16
  statement, 16-byte constants, parameters and returns, the printer's
  intrinsic forms (stage 3), VEX/AVX and vector arguments and results (later
  stages). No lifter emits width 16 yet — packed forms still lower to two
  8-byte views, now of one cell — so no corpus result changes. The frame
  check (`src/ir/frame_check.cpp`) still assumes 64-bit register values;
  width 16 reaches it only from hand-built IR, and it must be revisited
  before any lifter adoption, as stage 1 recorded.

- **Stage 3 status:** PARTIAL — intrinsic printing for whole 16-byte packed
  arithmetic, stacked on stage 2. The stage as defined prints
  `v_add_ps(a, b)`-style forms (decision (1)'s printer type for a vector;
  the Printer paragraph above), and since no lifter emitted width 16 the
  forms are reached from real code only by also lifting the packed
  arithmetic whole — the separable slice this stage takes. VEX/256 (stage
  4's, with vector arguments) is not entangled: nothing here needs a third
  operand, an upper lane or a seeded `__m128` argument. A width-16 packed
  statement carries its lane width (`IrStatement::lane_width`: 4 = four
  float lanes, 8 = two double lanes for FP; 1/2/4/8 for integer
  add/subtract). `verify_ir` admits width 16 for the moves and for those
  packed forms only (register operands for packed FP, as scalar FP;
  register or memory for packed integer, never a 64-bit constant); the
  interpreter applies the existing per-lane scalar rules inside the one
  statement (`packed_fp_wide`/`packed_int_wide` in `src/ir/eval.cpp` over
  `fp_binary`), reading both operands whole before the write. The x86-64
  lifter emits one width-16 statement each for `addps`..`divpd`,
  `paddb`..`psubq` and the packed moves (a memory source is one 16-byte
  load into a temporary); signature inference and return resolution keep
  the 8-byte low-half return they inferred from the width-8 halves (vector
  results are stage 4's), and a width-16 read of a vector argument stays
  the stage-2 8-byte Partial parameter. The printer's vector type is
  `__m128`; packed FP prints `v_add_ps`/`v_add_pd` (sub/mul/div likewise)
  and packed integer prints `v_add_epi8`..`v_add_epi64`, with no per-lane
  float/double lines for those forms. Still lane-wise, unchanged:
  `pshufd`/`punpck` shuffles and unpacks, packed logicals, the
  `movq`/`movd`/`movlps`/`movhps`/`movlhps` lane moves and the scalar
  forms — their printed lane lines remain, and no shuffle intrinsic is
  claimed. No corpus result changes status: packed FP stays Partial
  (MXCSR), integer packed stays Complete (26 packed corpus functions,
  statuses identical to stage 2 on the Windows GCC host), and
  `DecompilerCorpus.EveryPassPreservesSemantics` passes (the stage-2
  passes already tracked both halves at width 16). Fail-before evidence
  on stage 2 (`0dfd14d`): `Ir.Wide16PackedArithmeticPrintsIntrinsicForms`
  and the intrinsic assertions added to
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode` failed (lane
  lines, no intrinsics) and pass now, with execution still checked
  lane-for-lane against native bits. Boundary evidence:
  `Ir.Wide16PackedArithmeticBoundariesStayRejected` (`sqrtps` at width 16,
  lane widths 2 and 3, packed multiply, a lane width at width 8, a
  packed-FP memory operand and a packed-integer constant all stay
  rejected, by the verifier and the interpreter). Frame check revisited
  before this lifter adoption, as stage 2 recorded: its 64-bit
  foreign-byte following is conservative at width 16 with no change
  needed — a width-16 pointer copy callee passes and an entry-XMM
  width-16 result stored to memory is rejected
  (`Ir.Wide16FrameCheckFollowsTheLowHalfConservatively`). One unit
  expectation narrows honestly: a bare `movaps xmm0, xmm1; ret` from an
  unwritten XMM argument is now Partial (the stage-2 wide-argument rule
  fires on its width-16 read; the high lane is not seeded whole, and a
  following store would previously have claimed the seeded zero bytes),
  where the two width-8 assigns left it Complete
  (`Ir.X86MovapsCopiesBothLanesFromAVectorArgument`). No corpus function
  reads a vector argument that way (they load from pointers first), so
  corpus statuses are unchanged.

- **Stage 4 status:** PARTIAL — VEX-encoded 256-bit forms and whole
  vector arguments/results, stacked on stage 3. The stage as defined is
  “VEX-encoded 256-bit forms (two 128-bit lanes, upper-lane zeroing on
  VEX.128 writes, `vzeroupper` as a no-op on values) and `__m128`/`__m256`
  arguments and results seeded and read back whole”. The separable
  slice taken is stage 3's lifted set over two lanes: `vaddps`..`vdivpd`,
  `vpaddb`..`vpsubq` (three-operand VEX forms, at YMM width 32 or XMM
  width 16) and `vmovaps`/`vmovapd`/`vmovups`/`vmovupd`/`vmovdqa`/`vmovdqu`
  (register and memory forms at either width), plus `vzeroupper`. Every
  other VEX form (shuffles, logicals, broadcasts, GP-register moves)
  stays Unsupported. Width 32 is modelled exactly as width 16 was:
  `verify_ir` admits it for the moves, the packed arithmetic with a lane
  width and a vector return operand only, and the interpreter executes a
  32-byte memory access as one region-checked access
  (`IrEvalMemory::read_wide32`/`write_wide32`; `IrWideValue` gains the
  upper quarters, bytes 16-31), applying the stage 3 per-lane rules in
  each 128-bit lane. A width-16 write zeroes bits 255:128 of the cell --
  the VEX.128 rule, and for a legacy SSE write (where those bits are
  unspecified) the modelled zero claims nothing observable. `vzeroupper`
  lifts to a no-op statement, as defined: compiled code emits it after
  the last 256-bit use, where the upper bits it zeroes are dead; a
  256-bit read after a `vzeroupper` without a rewrite is not modelled.
  Vector arguments/results by value (decision (1)'s remaining piece):
  signature inference keeps a register read at its whole vector width a
  whole parameter — 16 bytes on an XMM (or AArch64 `v`) register, 32 on
  a YMM register (the verifier rejects a wide parameter on any other
  register) — over the ABI model's vector families (System V
  `xmm0`-`xmm7`/`ymm0`-`ymm7`, the Win64 position registers), and a
  whole-width write to the return register a vector return width; the
  evaluator seeds such a parameter whole from `arguments` (one 64-bit
  chunk per 8 bytes: 2 for `__m128`, 4 for `__m256`, in parameter order)
  and hands a vector result back whole in
  `IrEvalResult::wide_return_value` (the scalar channel carries its low
  64 bits). The printer's vector type gains `__m256`; the intrinsic
  names are stage 3's (`v_add_ps`, `v_add_epi32`), over `ymm` operands at
  width 32. The passes track a width-32 access through its cell's two
  8-byte views, as at width 16 (stage 2); the frame check's conservative
  64-bit following is unchanged at width 32
  (`Ir.Wide32FrameCheckFollowsTheLowHalfConservatively`). Execution
  proof is hand-encoded native execution in the
  `Ir.Packed*`/`run_packed` pattern at 32 bytes
  (`Ir.Wide32VexPackedFormsMatchNativeLanes`: `vaddps`/`vpaddd` YMM with
  `vmovups` YMM load/store and a trailing `vzeroupper`, bit for bit
  including a signalling NaN lane; `Ir.Wide32Vex128WritesZeroTheUpperLane`;
  `Ir.Wide32VectorArgumentsAndResultsSeedAndReadBackWhole`, a
  `__m256, __m256 -> __m256` function in `ymm0`/`ymm1` and its `__m128`
  form; `Ir.WideMemoryAccess32RoundTripsAndChecksBounds`), on this
  Windows x86-64 GCC host (which accepts `-mavx2` and has AVX2);
  `corpus_simd.c` is not extended — its harness observes 16-byte
  buffers through pointer arguments, and the hand-encoded proof carries
  the 256-bit forms without a second corpus build. No corpus result
  changes status: the 26 packed corpus functions are identical to stage
  3 on this host (FP still Partial for MXCSR, integer still Complete),
  and the full unit suite shows only the two pre-existing corpus
  failures of earlier stages. Fail-before evidence on stage 3
  (`b5472de`): the `Ir.Wide32*` tests failed with every `v*` instruction
  Unsupported (`vmovups ymm0, ymmword ptr [rdi]`, `vaddps`, `vzeroupper`),
  no parameters inferred for the `__m256` signature test, and width 32
  rejected by the verifier; they pass now. Honest narrowings of
  stage 1-3 expectations, all because vector arguments are now seeded
  whole: `Ir.Wide16OutsideLoadAssignStoreStaysRejected` (a 16-byte
  parameter and return operand now verify),
  `Ir.Wide16ArgumentReadStaysAnEightBytePartialParameter` (now
  `Ir.Wide16ArgumentReadIsSeededWholeAsVectorParameter`: width 16, not
  Partial, the stored high lane is the caller's chunk),
  `Ir.X86MovapsCopiesBothLanesFromAVectorArgument` (now Complete, a
  16-byte parameter and result), and the stored-high-lane section of
  `Ir.PackedFormsLiftLaneWiseAndUnknownPackedFormsStayUnsupported` (no
  high-lane note; still pinned Unsupported there for `haddps`). Still
  open after stage 4: every other VEX form, resolved calls passing
  vector arguments or results (call arguments stay at most 8 bytes in
  the verifier, and the frame check follows only the low 64 bits), and
  vector arguments past the ABI model's eight System V vector
  registers.
- **Goal:** `movi`/`dup`/`add`/`sub`/`mul`/`cmeq`/`addv`/`ld1`/`st1`/
  `ushll`/`uaddw` and the FP vector forms, checked under qemu-aarch64 as
  G01-T3 was. AArch64 `v` registers are today modelled only through their
  scalar `s`/`d` views.
- **Files:** `src/ir/lift_aarch64.cpp`, `src/ir/eval.cpp`, the corpus.

**G08-T5 vectorised-loop corpus** (depends: G08-T1 to T4 as needed)

- **Goal:** the -O3 vectorised corpus functions (`c_sum_array`, `c_dot`,
  `c_count_eq`, `c_bytes_sum`, `c_fill`) Complete and verified on at least
  one compiler per ISA. This needs whatever those loops actually contain —
  measured, not guessed: count the packed instructions in the -O3 corpus
  build first (the measurement G08-T1's PR records for the integer corpus
  on its host), lift what the count says dominates (shuffles, unpacks,
  horizontal adds and reductions, broadcasts, loop remainders), and only
  then claim a loop. Pseudocode may show lane or intrinsic operations; it
  must not pretend they are scalar loops.
- **Done when (whole gap):** T5's statement, with each task's tests green
  on the platforms it claims.

**Measurement.** Static packed-instruction counts over the built corpus
libraries on the Windows x86-64 GCC host (objdump over
`donkey_corpus_O3`, 3,282 instructions in all): packed FP arithmetic
(`addps`/`addpd`/`subps`/`subpd`/`mulps`/`mulpd`/`divps`/`divpd`) 0, packed
moves 42 (`movaps` 6, `movups` 1, `movdqa` 29, `movdqu` 6), packed integer
arithmetic 36 (`paddd` 31, `psubd` 1, `pmuludq` 4), packed logicals 6
(`pxor`), and shuffles/unpacks/compare-to-mask 28 (`pshufd` 12,
`punpckl*`/`punpckh*` 14, `pcmpeqd` 2). The integer corpus has no packed FP
arithmetic for G08-T1 to lift there; its vectorised loops are dominated by
the integer packed forms and shuffles, which is why they stay Partial
(G08-T2/T5), and the same counts in `docs/SUPPORT_MATRIX.md` are the
baseline T2/T5 move. In the new packed corpus build the same count is
8 packed FP arithmetic instructions (one of each form) and 28 packed moves
(`movups` 19, `movupd` 9), all of which now lift with no `Unsupported`
statement left (the arithmetic functions Partial for the MXCSR reason).
G08-T2 then lifted 35 of those 42 integer-corpus packed moves
(`movdqa`/`movdqu`) and 32 of its 36 packed integer arithmetic instructions
(`paddd`/`psubd`), leaving `pmuludq` 4, `pshufd` 12, `punpck*` 14 and
`pcmpeqd` 2 as the static counts T5 starts from; loop-evaluation detail in
the corpus report names `psrldq`/`psrlq`/`movd`/`punpckhbw` as the first
unmodelled instructions of the five vectorised loops at -O3.
The G08-T2 remainder slice then lifted the
`pmuludq` 4 and `pcmpeqd` 2 (re-counted on this host with GCC 16.2:
3,340 instructions in the -O3 build; all 36 packed integer arithmetic
instructions and both compares now lift, and no saturating, low-multiply
or `pcmpeqb`/`pcmpeqw` instruction occurs in that build), leaving the
shift/reduction forms (`psrldq`, `psrlq`) as the five loops' first
unmodelled instructions; the loops still stay Partial. The G08-T2 shifts
slice then lifted all 19 of that build's packed shift instructions
(re-counted on this host: `psrldq` 13, `psrlq` 5, `psrld` 1 of the same
3,340, the corpus source unchanged), and the five vectorised loops now
have no Unsupported instruction left; they stay Partial only for their
undetermined return register. The G08-T2 shuffle slice then lifted legacy
SSE2 `pshufd` and all 8 `punpckl*`/`punpckh*` forms (re-counted on Windows
GCC 16.2.0: 3,270 instructions in `libdonkey_corpus_O3.dll`; all 26 static
shuffle/unpack instructions — `pshufd` 12, `punpcklwd` 6, `punpcklbw` 3,
`punpckhwd` 2, `punpckldq` 2, `punpckhbw` 1 — now lift; O2/O3/O3-x86-64-v2
`Partial/not-evaluated` drop 5->4 / 10->4 / 8->4 with zero
`ir.eval_unsupported` left at O3, Complete counts unchanged). VEX forms
(`vpshufd`, `vpunpck*`) and NEON remain unimplemented.

### G09 Library function identification

- **G09-T1 Signature format and matcher.**
  - **Status:** PARTIAL. Done: the format and its strict reader and writer, the matcher, the
    naming rules (`include/donkey/analysis/signatures.h`, `src/analysis/signatures.cpp`), and
    `donkey-cli sig match <binary> <sigfile> [--json] [--help]` (start mode over analyzed function
    starts plus 16-byte boundaries in executable file-backed sections, capped at 16 MiB JSON and
    1,000,000 candidate starts, refusing architecture mismatch before analysis). Evidence:
    `Signatures.*` (thirteen unit tests, with three mutations checked), `fuzz_sig`,
    `cli.sig_match_musl_json`, `cli.sig_match_refuses_wrong_arch`, and
    `cli.sig_match_refuses_bad_inputs`. The library-level match test is
    `Signatures.IdentifyMuslFunctionsInAStaticBinary` (G09-T3). Not done: passing project user
    names (`--project`) to `donkey-cli sig match` and desktop UI integration.
  1. Design an original format, documented in `docs/SIGNATURES.md`: for each
     function, the first N bytes with a mask for relocated bytes, the length,
     a CRC32 of the remaining bytes up to the function end, the name, and the
     library name, version and licence.
  2. A match requires every masked byte and the CRC.
  3. A pattern that matches more than one name → no name ("ambiguous").
  4. Matches give names with provenance "signature <lib> <version>" and never
     override user renames.
- **G09-T2 Generator.** `donkey-cli sig make <archive.a|lib.so|.lib> --lib
  NAME --version V --out FILE`. Reads relocations to build the masks. Needs
  ELF relocatable support (G15-T1) for `.a`.
  - **Status:** PARTIAL. Done: `generate_signatures` (`include/donkey/analysis/signature_gen.h`,
    `src/analysis/signature_gen.cpp`) reads ELF relocatable objects (`ET_REL`) and shared objects
    (`ET_DYN` with entry point 0) for x86-64 and AArch64, x86-64 PE COFF objects, and the object members
    of static archives (PE import libraries included), without laying anything out. Global, weak and
    local functions with an extent are named. ELF sizes are `st_size`; COFF has none, so it takes the
    aux record's `TotalSize`, else the next function symbol in the section, else the section's used
    length (its aux record, else the header). Each relocation inside a function makes a wildcard of its
    width (a shared object's dynamic relocations are mapped by virtual address), and a function that
    cannot be described exactly (an unknown relocation type, a relocation past its end, a compressed or
    out-of-file section) is skipped with a note. `donkey-cli sig make` writes the set, with `--license`
    required because the format requires it. An import library's stubs are reported and not signed:
    their bytes are the same for every import of every DLL. Local (static) functions are named as well
    as global and weak ones: a static body identical to a global one is then ambiguous, not named after
    the global (see `docs/SIGNATURES.md`, "Which functions"). Evidence: `SignatureGen.*` (twenty-six
    tests, on `tests/fixtures/sig/gen/`, `sig/gen_coff/` and `sig/import/`, and the committed ELF shared
    objects and AArch64 objects), whose ELF and COFF match tests link the library into a program and
    check that the library functions are named and nothing else is;
    `cli.sig_make_writes_a_set_from_an_archive`, `cli.sig_make_writes_a_set_from_a_coff_archive` and
    `cli.sig_make_refuses_an_executable`; `fuzz_sig_object`. Mutations checked: ignoring relocations
    fails three tests; dropping the local functions fails
    `Signatures.IdentifyMuslFunctionsInAStaticBinary` with two wrong names, and restoring them passes.
    Not done: Mach-O objects, 32-bit objects, COFF for machines other than x86-64 (no toolchain here),
    the `--lib` name taken from the file itself, and signatures for import stubs. Known gap: the
    wildcards do not cover a linker's relaxation of an opcode (GOTPCRELX `mov` to `lea`), which leaves
    some functions unmatched.
- **G09-T3 Signature sets.** Status: PARTIAL, one set shipped and an owner decision open.
  - Shipped: `signatures/musl-1.2.4.json` (musl 1.2.4, MIT, 2,096 signatures), with its provenance in
    `signatures/PROVENANCE.md`. Identification on a static musl program (`tests/fixtures/sig/musl/`):
    of 67 known functions, 34 named and correct, 28 ambiguous byte-identical aliases (named nothing, by
    the rule of G09-T1 point 3), 5 unmatched, and 0 named wrongly. Matching uses the new start-address
    mode, `identify_at_starts`, because the analysis's extents of this stripped program are wrong for
    many functions (checked on the 47 known global functions of the first measurement: 10 had the wrong extent,
    and 16 were not found as functions by the analysis).
  - **[owner decision]** The plan asks for at least 90 % of the known functions named. Under the
    ambiguity rule, a byte-identical alias is never named, and 28 of 67 have one, so that bar cannot be
    met soundly. The options are: accept 90 % identified (named or flagged ambiguous, 62 of 67 here,
    which the test asserts) with at least half named, or allow an alias to be named after one of its
    names, which can name a function wrongly. The test holds the first.
  - The plan also asks for a CI build of a musl binary. The fixture is committed instead, with its
    ground truth (`tests/fixtures/sig/musl/symbols.txt`), so CI does not need `musl-gcc`.
  - Not yet: the other libraries of the plan (compiler-rt, libc++, MinGW CRT, FreeBSD libc).
- **G09-T3 Signature sets.** (The plan below is the original; the status above records what was done.)
  - Generate sets only from libraries whose licence allows redistribution of
    derived data: musl (MIT), compiler-rt and libc++ (Apache-2.0 with LLVM
    exception), the MinGW-w64 CRT (check its notices), and FreeBSD libc
    (BSD).
  - **[owner decision]** before adding glibc (LGPL) or the MSVC runtime.
  - Store the sets under `signatures/` with provenance.
- **Tests:**
  - `Signatures.IdentifyMuslFunctionsInAStaticBinary`: build a static
    binary against musl in CI; at least 90 % of known functions named and
    0 wrong names. (Measured: 0 wrong; 92 % identified; 51 % named. See the
    owner decision above.)
  - `Signatures.AmbiguousPatternsNameNothing`
  - fuzz target `fuzz_sig`

### G10 C++

- **G10-T1 Itanium demangler.**
  - Write your own implementation of the Itanium C++ ABI mangling grammar
    (public spec).
  - Limits: maximum input 4 KiB, maximum recursion 256, maximum output
    16 KiB.
  - Do not copy libiberty (LGPL). LLVM's demangler is Apache-2.0 with the
    LLVM exception and is allowed if vendored with its notice. Writing your
    own is preferred for size.
  - Tests: `Demangle.ItaniumCorpus` with at least 300 mangled/expected
    pairs, generated by compiling `tests/fixtures/cpp/*.cpp` and recording
    `c++filt` output once, with provenance. Add a fuzz target.
- **G10-T2 MSVC demangler.** Same approach, using the public MSVC name
  decoration documentation.
  - **Status:** PARTIAL. Done: `demangle_msvc` (`src/binary/demangle_msvc.cpp`) for the
    64-bit forms the corpus covers: `__cdecl` free functions and members with access,
    `static` and `virtual`, cv-qualified `this`, constructors and destructors, the operator
    codes, builtin, class and enum types, pointers, references and rvalue references, back
    references, and `...`. Evidence: `DemangleMsvc.CorpusMatchesLlvmUndname` (87 names
    equal to `llvm-undname`'s text, and 8 listed names rejected as `demangle.unsupported`),
    and the malformed-name, unsupported-form and limit tests in
    `tests/unit/demangle_msvc_test.cpp`. The fuzz target (`fuzz_demangle`) runs both
    schemes; 2.3 million runs in 90 seconds with no finding. Not done: templates, arrays,
    string literals, vftables, dynamic initialisers, function and member pointers, 32-bit
    forms and the other calling conventions. Corpus provenance:
    `tests/fixtures/msvc/PROVENANCE.md`.
- **G10-T3 RTTI and vtables.**
  - **Status:** PARTIAL. Done: `read_itanium_rtti` (`include/donkey/binary/rtti.h`,
    `src/binary/rtti.cpp`) reads `_ZTI` typeinfo objects (class, single and multiple
    inheritance, with their base lists) and `_ZTV` vtables split into groups by the
    offset-to-top and typeinfo pairs of secondary subobjects. Pointers come from the file or,
    for PIE, from `.rela.dyn`; symbol relocations and PLT stubs are named where the reader can.
    Evidence: `Rtti.ReadsThePieHierarchyFromRelocations`,
    `Rtti.ReadsTheNonPieHierarchyFromTheFile`, and
    `Rtti.PiePointersComeFromTheRelocationTableNotTheFile` (zeroes every relocated pointer in a
    copy, so only `.rela.dyn` can supply them; ignoring relocations fails it, checked by
    mutation). The expected values were read from gdb. Also fixed: `c++filt`-style thunk names
    (`non-virtual thunk to Foo::bar()`) came out without their target; pinned by
    `Demangle.ThunksNameTheirTarget`. Fuzzed (`fuzz_rtti`).
    Done since: MSVC RTTI for x86 and x64 PE images (`read_msvc_rtti`: complete object locators, type
    descriptors, class hierarchy descriptors and the vtables they name; checked on fixtures against
    the source, `RttiMsvc.*`, and fuzzed by `fuzz_rtti`, which now dispatches by format). The x86
    locator (signature 0, no pSelf, absolute pointer fields) and virtual bases (a base descriptor
    with a virtual base table displacement is marked in `RttiClass::virtual_bases`, not listed as a
    plain base) are read too, on the locally built `hierarchy_x86.exe` and `hierarchy_virtual.exe`
    (`tests/fixtures/rtti/msvc/PROVENANCE.md`).
    AArch64 PLT stubs are named at any stride, BTI-prefixed ones included (`PltStubsAArch64.*`,
    fixtures in `tests/fixtures/link/aarch64/`). The PLT stub reader is shared with the cross-image
    call resolution of G15-T2 (`src/binary/plt.cpp`).
    Call-site resolution: `find_rtti_slot` and `rtti_slot_name` (`donkey/binary/rtti.h`) find a class and
    slot by the address a vptr plus a slot index names (a symbol-less MSVC slot is `Class::vtable[N]`),
    and `name_vtable_calls` (`donkey/ir/lift.h`, `src/ir/vtable_calls.cpp`) names an indirect call
    through a vtable slot the IR proves. It runs on x86-64 and AArch64 when `LiftOptions::rtti` is set
    (`donkey-cli decompile`, `serve`'s `decompile`, the desktop decompiler view); x86-32 RTTI is read
    but no call is named, because its arguments and caller-saved set are not modelled here. The call
    stays indirect; the name is a comment (`/* vtable slot: Square::area() const */`), and a joined
    value names slots only when every alternative is a named slot. The tracking follows registers and
    stack cells through moves, constant arithmetic, `lea`, loads and stores and joins block states; at
    a call it forgets the caller-saved registers and the cells at or after each argument's address in
    the same frame root (the reach of an object of unknown extent; a store to one of several possible
    addresses keeps none of them, and a tracked cell beats a static slot name). Evidence:
    `VtableCall.NamesAnMsvcVirtualCallWhoseVptrIsWrittenInTheFunction` (the MSVC fixture
    `tests/fixtures/rtti/msvc/virtual_call.exe` names `Derived::vtable[1]`; the constructor is inlined
    and a volatile pointer keeps the call virtual), `RttiSlot.FindsASlotByItsAddress`,
    `RttiSlot.FindsAnMsvcSlotThatHasNoSymbol`, the model tests
    `VtableCall.DoesNotNameAJoinOfASlotAndAnotherValue`,
    `VtableCall.DoesNotNameAMemoryCallWhoseAddressIsOneOfSeveralValues`,
    `VtableCall.AStoreThroughAJoinedPointerWritesNoCell`,
    `VtableCall.ACallForgetsLaterCellsOfTheSameFrame`,
    `VtableCall.ACallKeepsCellsBeforeItsArgument`, `VtableCall.ACellFactBeatsTheStaticSlotName`,
    `VtableCall.DoesNotNameCallsOnX86`, and the CLI tests `cli.decompile_names_vtable_call` and
    `cli.decompile_no_vtable_names_on_x86`. On the AArch64 hierarchy fixture the intervening
    `Lone::ping()` call may write the vptr cells, so it names nothing
    (`VtableCall.AnInterveningCallStopsTheNamingOnTheAArch64HierarchyFixture`; exact-cell forgetting
    would be unsound). Not done: the Itanium virtual-base flag, the virtual base table's offsets (a
    virtual base is marked, its runtime offset is not computed), a vptr written by a constructor
    that is not inlined, and the method names of MSVC slots without PDB symbols (they print as
    `Class::vtable[N]`). The GUI class hierarchy panel is G10-T4.
  - Parse Itanium `typeinfo` objects and vtables (offset-to-top, typeinfo
    pointer, function pointers), and MSVC RTTI Complete Object Locators.
  - Build a class hierarchy.
  - In the decompiler, resolve `call [reg + k]` where reg was loaded from an
    object whose vtable is known: show the method name, but keep the call
    indirect in the IR.
- **G10-T4 UI.** Show demangled names everywhere, with the raw name in the
  tooltip, and a class hierarchy panel.
  - **Status:** DONE, with one stated exception. Done in the desktop app:
    - The Classes window (`views::classes`) lists each class of the image's C++ RTTI with its kind,
      direct bases in order, vtable address and primary slot count. Selecting a class navigates to
      its vtable, or its typeinfo when it has none. The RTTI is read on the worker when a document
      opens (`attach_rtti`); an image without it shows why. Each class's raw symbol is its tooltip.
      Evidence: `ui.script_classes` (`assert_rtti_class` and `assert_rtti_bases` on
      `donkey_test_hierarchy`; a mutated expected base fails it).
    - A function's readable name (`readable_name`, `src/ui/names.cpp`, from the core demangler; the
      raw symbol is kept) is shown in the Functions list, the call graph header and its caller and
      callee lists, the disassembly call-target column, the Xrefs window (the function containing each
      end of a reference), the Xref Graph header, the decompiler header and progress line, and the
      debugger's stack frames. Each shows the raw symbol as its tooltip when the two differ. A user
      rename is shown as typed, and the Rename prompt starts from the raw name. Evidence:
      `ui.script_readable_names` (`_ZN5ShapeD2Ev` shows `Shape::~Shape()`), `ui.script_xref_graph`
      (containing-function checks; a mutated lookup fails it).
    - The full desktop suite passes (663 of 663); the headless Debug and Release suites pass.
  - **The exception, by rule:** the decompiler's pseudocode body keeps the symbols as C identifiers.
    The pseudocode is the engine's output from verified IR, and AGENTS.md forbids generating
    pseudocode by string formatting, so the readable name is not written into it. A demangled name
    inside a call would not be valid C in any case. The readable name is in the decompiler header.
    MSVC RTTI and call-site resolution are G10-T3 items, not part of this entry.

### G11 Scripting and automation

The rules forbid mandatory Python and say the plugin boundary is a C ABI or
out-of-process RPC. So scripting is RPC.

- **G11-T1 `donkey-cli serve`.**
  - JSON-RPC 2.0 over stdin/stdout. Versioned (`donkey.rpc.v1`), with the
    schema in `docs/RPC.md`.
  - Methods: `open`, `info`, `functions`, `disasm`, `decompile`, `xrefs`,
    `callgraph`, `strings`, `annotations.list`.
  - Write methods (`rename`, `comment`, `type.apply`) need `--allow-write`
    and a project path.
  - Message size cap 16 MiB. Every request has an id; errors use stable
    codes.
- **G11-T2 Python client (optional package).** `bindings/python/donkey/`
  starts `donkey-cli serve`, has typed wrappers, and runs pytest against the
  built CLI. It is not part of the core build and never a dependency of it.
- **G11-T3 Batch mode.** `donkey-cli batch script.json` runs a list of RPC
  requests and writes the results.
- **Tests:** CTest cases that pipe requests into `serve` and match the
  responses; a fuzz target for the request parser.
- **Status:** DONE (G11-T1 to T3). `serve` has the read methods, `decompile`, `annotations.list`,
  and `rename`, `comment` and `type.apply` behind `--project` and `--allow-write`. Batch mode and the
  Python client are in place. Tests: `cli.serve_session`, `cli.serve_project`, `cli.batch_script`,
  `python.rpc_client`. Fuzz: `fuzz_rpc`. Protocol: `docs/RPC.md`.

### G12 Interactive edits

- **G12-T1 Make code / make data / undefine.**
  - New annotation kinds (schema bump): `CodeStart`, `DataRange(type, count)`
    and `Undefined`.
  - Analysis honours them: user data ranges are never decoded as code; user
    code starts are seeded like function starts.
  - Undo and redo work, and they persist.
  - UI keys, using the shared components: `C` (code), `D` (data), `U`
    (undefine), `A` (string).
  - **Status:** DONE (claude/funny-meitner-cpc7oc). `C` makes code, `D` makes one byte of
    data, and `U` clears user code or data at the address, or declares an
    instruction's bytes undefined. Each is one undo step, and the scripted test
    `tests/ui/edits.donkeyui` passes under Xvfb with the full desktop suite
    (580 of 580). Also `Session.UndefineDeclaresInstructionBytesUndefinedAndClearsThem`,
    `Session.DataRangeRemovesCodeAndUndoRestoresIt`, `UserRanges.*` for the analysis,
    and the v5 to v6 migration tested on `tests/fixtures/projects/schema-v5.db`
    (`Project.MigratesSchemaV5AnnotationsToV6AndKeepsThem`). Text that does not fit
    its kind is refused (`Project.StoresCodeStartsAndDataRangesAndRefusesOtherText`).
    Deviations: `Undefined` is not a separate kind (undefining is a `data` range of
    element size 0, `0:<count>`), and the undo history is in memory, as before; only
    the resulting annotations are saved. The shell also keeps the selection when a
    re-analysis publishes a new document of the same file. Before this it jumped to
    the entry point after any boundary edit or undo.
    `A` (strings) belongs to G12-T2.
- **G12-T2 Arrays and strings at an address.**
  - **Status:** PARTIAL on Linux (claude/funny-meitner-cpc7oc). `A` defines the NUL-terminated
    string at the selected address as a data range of its bytes, terminator included
    (`string:<bytes>`; it is read as an array of one-byte elements). `Shift+D` opens the data
    editor for an array (`<size>:<count>`), or for any range text. The Data window lists every
    range with its shape, the string and a preview, and Edit and Remove. Evidence: the scripted
    test `tests/ui/data.donkeyui` (defines the 28-byte `.interp` string, types an array, and
    undoes both), `Session.DefineStringDefinesTheTerminatedBytesAndRefusesOthers`,
    `Project.ParsesAndStoresStringRangesAndRefusesBadStringText`. The string form needs no schema
    change: the annotation kind is still `data`. UTF-16 (`W`, `string16:<bytes>`): a NUL-terminated
    UTF-16LE string with its two-byte terminator, read as 2-byte elements. The Data window previews
    it with `\uXXXX` escapes for non-ASCII units. Evidence: `Session.DefineString16DefinesTheTerminatedBytesAndRefusesOthers`,
    the parse cases in `Project.ParsesAndStoresStringRangesAndRefusesBadStringText`, and the scripted
    test `tests/ui/utf16.donkeyui` on `tests/fixtures/utf16`.
    Printed literals (command line and RPC): a user-defined one-byte string prints as its C literal
    in the pseudocode, where its address is loaded by a `lea` or by a 4- or 8-byte constant
    assignment (a `mov` of an absolute address, as non-PIE builds emit). `donkey-cli project string
    <db> <image-id> <address>` defines the string from the saved binary, after its SHA-256 check, and
    `decompile --project` and the RPC `decompile` method print it. Evidence: `Ir.ALeaOfAUserString*`,
    `Ir.AStringLiteralIsPrintedInStructuredCodeToo`, `Ir.AMovOfAStringAddressPrintsTheLiteral`,
    `StringLiterals.*`, and the CTest cases `cli.project_string_*` on the fixture
    `tests/fixtures/strings/hello-x86_64` (`rdi = (u64)("hello, donkey");`, and the address without
    the project). Mutation checked: disabling the constant lookup fails the unit test and the CLI test.
    The desktop decompiler view prints them too: the literals come from the annotation snapshot, travel
    with each lift request, and are part of its cache key; `tests/ui/strings.donkeyui` (Linux x86-64,
    run under Xvfb) defines the string, checks the literal, undoes it and checks the address again.
    The Disassembly listing renders user-defined data, array, UTF-8/UTF-16 string and undefined
    ranges inline in address order (merged with instructions only when ranges exist, with a bounded
    16-byte hex preview, shared `components::badge`/`status_color`, synchronized click selection,
    Edit/Remove/bookmark/comment context menu, and filter matching; unmapped addresses display
    `(unmapped)` safely), verified by `tests/ui/data_inline.donkeyui` (`ui.script_data_inline`) and
    `tests/ui/utf16.donkeyui` (`ui.script_utf16`) on Windows x64 (`dev-windows`, software renderer;
    Linux/macOS UI legs pending).
    Not done: a UTF-16 preview for surrogate pairs (they show as two `\uXXXX` escapes); a literal is
    printed for any NUL-terminated bytes the user defines, which is the user's choice, not a check
    that they are text.
- **G12-T3 Rename and type locals in the decompiler.**
  - Stored per function and IR variable, keyed by stack offset or register
    and definition address. They survive re-analysis when the key still
    exists.
  - **Status:** PARTIAL. Local names are stored per image and function in
    schema v7 (`local_names`, `LocalName`), keyed `arg:<index>` for a parameter
    and `frame:<base>:<offset>` for a frame slot. `apply_user_local_names`
    applies them after the debug names, and a name wins over a debug name on
    the same slot. A slot the function accesses gets a local even when the
    decompiler recovered none, and a key that names nothing leaves a note.
    `donkey-cli project local-name` and `local-names` set and list them, and
    `decompile --project` shows them. A name that the decompiler refuses
    (a C keyword, a collision) fails the command.
    The desktop session has `Session::set_local_name`, which refuses a keyword,
    a non-identifier or a malformed key and otherwise marks the project dirty
    and makes one undo step. Save writes the names with `replace_local_names`,
    and open and restore read them back. The decompiler view applies the
    function's names when it lifts, and its cache key includes them, so a change
    shows at once. A refused set is not applied, and the view shows the refusal
    code. The Decompiler lists the lifted function's parameters and frame slots
    (a slot that only an access names included); F2, a row's context menu or a
    double click opens a rename modal that forwards the typed name to
    `Session::set_local_name`, so undo and redo are the session's own. The modal
    refuses a non-identifier or a C keyword before the call.
    Local types (the rest of T3, partial) are stored per image and function in
    schema v10 (`local_types`, `LocalType`), keyed as the names. A stored type is
    a declaration template: the whole C declaration of the local with
    `__donkey_local_type__` where its name belongs, so a type set before a name
    declares the final name. Setting one resolves the text first
    (`resolve_local_type`, `donkey/project/local_types.h`): a type-store name (by
    name, first match, as `project type apply` chooses), or a snippet (a type
    specifier with optional pointer stars: `char *`, `struct point *`) checked
    by wrapping it in a typedef for the bounded parser against the store; types a
    snippet defines go into the store with it from the CLI and RPC. Array and
    function-pointer locals arrive through a typedef name. An unknown type, a
    function type, `void`, and an incomplete struct or union by value are
    refused. `apply_user_local_types` (after the names, on every surface) puts
    the substituted declaration on the parameter or slot (`user_declaration`,
    print-only: the verifier, the evaluator and the G04-T0 checker never read
    it); a slot only an access names becomes a local with a fallback name, as
    for a user name. Untyped locals print exactly as before.
    `donkey-cli project local-type` and `local-types` set, clear and list them,
    and `decompile --project` shows them. The `serve` methods `local_type`
    (set/clear, needs `--allow-write`) and `local_types.list` do the same, and
    RPC `decompile` now applies the project's local names and types too. In the
    desktop, `Session::set_local_type` resolves against the open project's type
    store snapshot (empty for a plain binary; snippet-declared types are not
    added to the store from there), is one undo step, and saves with
    `replace_local_types`; the Decompiler shows a Type column in its Locals list
    and sets a type from the palette (Type Local) or a row menu, with a refusal
    keeping the modal open. Not done: register locals (`var_N`); the definition
    address in the key, so two lifetimes of one slot share a name and a type;
    a `serve` method for local names (RPC `decompile` applies stored names);
    snippet syntax for array and function-pointer declarators.
  - **Tests:** `Project.MigratesVersionSixDatabaseToVersionSevenAndKeepsItsAnnotations`,
    `Project.StoresLocalNamesAndRefusesBadKeysAndNames`,
    `Project.ReplacesEveryLocalNameAtOnceAndKeepsThePreviousSetWhenRefused`,
    `LocalNames.*` (`tests/unit/local_names_test.cpp`), `cli.local_names`
    (`cmake/checks/check_local_names.cmake`, fixture `tests/fixtures/names`),
    `Session.LocalNamesSetUndoRedoAndRefuseBadEdits` and
    `Session.LocalNamesSaveAndReopenWithTheProject`. The scripted test
    `ui.script_rename` (`tests/ui/rename.donkeyui`) renames `main`'s `arg:0` and a
    frame slot from the Decompiler with F2, checks the name in the pseudocode,
    undoes and redoes it, and checks the keyword refusal.
    Local types: `Project.MigratesVersionNineDatabaseToVersionTenAndKeepsItsRows`,
    `Project.StoresLocalTypesAndRefusesBadKeysAndTypes`,
    `Project.ReplacesEveryLocalTypeAtOnceAndKeepsThePreviousSetWhenRefused`,
    `LocalTypes.*` (`tests/unit/local_names_test.cpp`),
    `LocalTypeResolve.*` (`tests/unit/local_types_test.cpp`), `cli.local_types`
    (`cmake/checks/check_local_types.cmake`, same fixture), `cli.serve_project`
    (the `local_type` and `local_types.list` methods), and
    `Session.LocalTypesSetUndoRedoAndRefuseBadEdits` and
    `Session.LocalTypesSaveAndReopenWithTheProject`. The scripted test
    `ui.script_localtype` (`tests/ui/localtype.donkeyui`) types `main`'s `arg:0`
    and a frame slot from the palette, checks the declaration in the Locals
    list and the pseudocode, undoes and redoes it, and checks the unknown-type
    refusal.

### G13 Processor coverage

Each ISA, in order: decoder → CFG → lifter → corpus under qemu-user (section
7 shows the method).

- **G13-T1 32-bit ARM and Thumb.**
  - Add `CS_ARCH_ARM` to `src/decode/decode.cpp`. Thumb mode comes from
    symbol bit 0 and the `$t`/`$a` mapping symbols (they are currently
    skipped in `src/binary/elf.cpp`; keep them as mode hints instead).
  - Lift the integer subset, conditional execution, and IT blocks in Thumb.
  - Corpus: `arm-linux-gnueabihf-gcc` plus qemu-arm.
  - **Status:** IN PROGRESS (agent/decode/G13-Thumb-decoding). A32 and Thumb
    are decoded, little-endian only
    (`DecodeIsa.ArmA32MatchesTheListingOfEveryInstruction`,
    `DecodeIsa.ArmA32ConditionalBranchesAreConditionalWithTheirTargets`,
    `DecodeIsa.BigEndianArmAndRiscVAreRefusedByName`,
    `DecodeIsa.ThumbSixteenAndThirtyTwoBitFormsDecode`,
    `DecodeIsa.ThumbBranchesHaveTheirClassesAndTargets`). The ARM state is
    chosen per address: `BinaryImage::thumb_ranges` is filled from the ELF
    `$t`/`$a` mapping symbols (`$x`/`$d` end a Thumb range), the entry point's
    low bit and Thumb function symbols (bit 0 of `st_value`, also cleared from
    the stored address), and both the analysis and `donkey-cli disasm` decode
    each range with its own decoder
    (`DecodeIsa.ElfMappingSymbolsSelectTheArmStatePerRange`,
    `DecodeIsa.ElfEntryPointLowBitSelectsThumb`,
    `DecodeIsa.ElfThumbFunctionSymbolKeepsItsRealAddress`,
    `cli.disasm_reads_thumb_ranges`). A Thumb state that has no size of its own
    (the entry bit, a size-0 function symbol) stops at the next known function
    start rather than the section end
    (`DecodeIsa.ElfThumbHintsStopAtTheNextFunctionStart`). `.ARM.attributes`
    is not parsed, so `Tag_THUMB_ISA_use` is not used; a Mach-O, PE or raw
    32-bit ARM image still decodes as A32. Not done: lifting, the CFG check
    and the qemu-arm corpus.
- **G13-T2 RISC-V 64.** Requires Capstone 6 or a pinned newer Capstone:
  **[owner decision]** on upgrading Capstone. RV64GC integer subset, with
  the compressed instructions.
  - **Status:** IN PROGRESS (claude/funny-meitner-cpc7oc). RV64GC is decoded
    and matches llvm-objdump on the test image, compressed included
    (`DecodeIsa.RiscV64MatchesTheListingOfEveryInstruction`,
    `DecodeIsa.RiscV64BranchTargetsAreAbsoluteAndJalrHasNone`). The pinned
    Capstone is 5.0.9, which has the RISC-V backend, so decoding did not wait
    for the Capstone 6 decision. Not done: lifting, the CFG check and the
    qemu-user corpus.
- **G13-T3 MIPS32 and PPC32 (64-bit deferred).** Decoder and CFG first (delay
  slots for MIPS); lifting later.
  - **Status:** IN PROGRESS (claude/funny-meitner-cpc7oc). MIPS32 (both byte
    orders) and PPC32 (both byte orders) decode and match llvm-objdump on their
    test images (`DecodeIsa.MipsLittleEndianMatchesTheListingOfEveryInstruction`,
    `DecodeIsa.MipsBigEndianMatchesTheListingOfEveryInstruction`,
    `DecodeIsa.PowerPc32BigEndianMatchesTheListingOfEveryInstruction`,
    `DecodeIsa.PowerPc32LittleEndianMatchesTheListingOfEveryInstruction`).
    Capstone's group flags miss some transfers (`jal`, `jr $ra`, `bl`, `blr`),
    so those are classified from the mnemonic and the PowerPC link bit
    (`DecodeIsa.MipsBranchesHaveTheirClassesAndTargets`,
    `DecodeIsa.PowerPc32BranchesHaveTheirClassesAndTargets`). 64-bit MIPS and
    PPC are refused as Unknown
    (`DecodeIsa.SixtyFourBitMipsAndPowerPcAreNotDecodedAsThirtyTwoBit`). Not
    done: microMIPS/MIPS16 and VLE detection, lifting, the CFG check against
    a second disassembler, and the qemu corpus. The delay slots are DONE for
    ordinary branches, calls and returns: the slot stays in its branch's block
    and the fall-through starts after it (`DecodeIsa.MipsDelaySlotsStayWithTheirBranchesInTheGraph`).
    Branch-likely forms run their slot only when taken, which is not modelled, so
    that graph is Partial (`analysis.mips_branch_likely`).

### G14 Debugger coverage

Implement `DebugAdapter` (`include/donkey/debug/debug.h`). Copy the structure
of `src/debug/native_linux.cpp` and its tests in
`tests/unit/native_debug_test.cpp`. The same tests must pass on the new
platform; do not write new, weaker ones.

- **G14-T1 GDB remote serial protocol client.**
  - Connect to `gdbserver`, `qemu -g` or `lldb-server gdbserver`, which gives
    remote debugging and every ISA qemu supports.
  - Handle packet framing and checksums, and parse the target description
    XML for registers.
  - Packets: `qSupported`, `?`, `g`/`G`, `p`/`P`, `m`/`M`, `Z0`/`z0`, `c`,
    `s`, `vCont`, and `qXfer:libraries` / `qXfer:features`.
  - Network access needs `DONKEY_CAP_NETWORK`-style explicit user consent in
    the UI.
  - Tests: run `donkey_test_debuggee` under `gdbserver` on Linux CI and pass
    the NativeDebug test list through the new adapter.
  - **Status:** PARTIAL. Done: `GdbRemoteAdapter` (`include/donkey/debug/gdb_remote.h`,
    `src/debug/gdb_remote.cpp`) implements `DebugAdapter` over a TCP connection to a GDB
    server: `connect(host, port, timeout)`, and `attach(port)` connecting to
    `127.0.0.1:port` because a remote target has no process id. The packet layer
    (`src/debug/gdb_remote_protocol.{h,cpp}`) frames `$...#xx` packets, verifies checksums,
    sends and honours `+`/`-` acknowledgements with bounded retransmission, switches to
    no-ack mode after `QStartNoAckMode`, decodes `}` escapes and run-length encoding, and
    bounds every packet (the negotiated `PacketSize`, at most 64 KiB) and every acknowledgement
    wait, reply read and stop wait by a total timeout that arriving bytes cannot reset (packets
    sent ahead of an acknowledgement are also capped). Requests: `qSupported` (PacketSize,
    QStartNoAckMode, vContSupported, qXfer:features/libraries), `?`, `g`/`G`, `p`/`P`, `m`, `M`,
    `Z0`/`z0`, `c`, `s`, `vCont;c`, `vCont;s`, `qC`, `qfThreadInfo`/`qsThreadInfo`,
    `qThreadExtraInfo`, `qHostInfo`/
    `qProcessInfo`, `qXfer:features:read` (target.xml and its includes),
    `qXfer:libraries:read`, `D` and `k`. Replies: `S`/`T`/`W`/`X` stop replies are parsed,
    `O`/`N` packets are skipped, and `E` replies become diagnostics. The adapter reads
    registers by splitting `g` with the target description, reads one register with `p`, writes
    one register with `P` and a set with `G` (preserving every unmentioned register, wider ones
    included, from a preceding `g` reply and sending nothing when the description and that reply
    do not agree, a value does not fit its register, or an assignment names a register wider
    than 64 bits), chunks memory reads and writes to the packet size, inserts and removes
    breakpoints, continues without blocking (the controller polls), steps, steps over a call with
    a temporary breakpoint, interrupts with a raw 0x03, and lists threads and libraries.
    Evidence: `GdbRemote.*` (29 framing, parser, client-deadline and integration tests and 37
    adapter tests against an in-process mock GDB server on loopback TCP, covering a malformed
    reply, a truncated packet, a bad checksum, a timeout, an oversized packet, short and
    malformed `p` replies, refused `G` requests, and acknowledgement and output floods stopped
    by the total deadline) and `fuzz_rsp`.
    `GdbRemote.RealGdbserverSession` runs `donkey_test_debuggee spin` under the host's
    gdbserver (Mingw on Windows here) and reads its registers and memory; it skips when
    gdbserver is not installed. Added (G14-T1/T5 watchpoints slice, on `origin/main` `10ff667`):
    RSP `Z2`/`z2` (write), `Z3`/`z3` (read, `WatchKind::Read`), and `Z4`/`z4` (access /
    read-write) hardware watchpoints in `GdbRemoteAdapter::set_watchpoint` / `remove_watchpoint`
    (validating state, kind, length in `{1,2,4,8}`, address overflow, duplicate `(kind, address,
    length)`, missing id, and a cap of 64 tracked watches; empty replies return
    `Status::Unsupported` `debug.watchpoints_unsupported`; `E..` returns `Status::InternalError`
    `debug.rsp_remote_error`; armed watches are disarmed best-effort before `D`/`k` when stopped;
    `capabilities().can_hardware_watchpoints` stays `false` until a watchpoint packet is accepted
    with `OK` and resets on empty reply or close). `parse_stop_reply` now rejects empty, non-hex,
    overflowing, or duplicate/conflicting `watch:`/`rwatch:`/`awatch:` fields and preserves
    `watch:0` instead of replacing it with PC register 16; `apply_stop` distinguishes write, read,
    and access watchpoint descriptions. Evidence: `GdbRemote.Watchpoint*` loopback mock-server
    tests (live watchpoint trapping on `gdbserver`, `qemu -g`, and `lldb-server` not yet run).
    Not done: `Z1` hardware breakpoints; conditional remote watchpoints/breakpoints; thread
    selection (`Hc`/`Hg`): the session is all-stop; multiprocess; qemu -g and lldb-server were not
    tried; registers beyond the target description (pseudo-registers); stack unwinding (the
    call stack is the current frame only); a UI gesture with the network consent, since the
    adapter is not selectable from the CLI or the desktop app yet; and the full NativeDebug
    test list through the adapter.
- **G14-T2 FreeBSD.** `ptrace(PT_*)` with `kinfo_proc` for modules. Run the
  same tests in the FreeBSD VM job.
- **G14-T3 macOS.**
  - Mach task port and exception ports. `task_for_pid` needs the
    `com.apple.security.cs.debugger` entitlement or root; on CI, run the tests
    with `sudo`.
  - Document the entitlement in `docs/USER_GUIDE.md`.
  - **Status:** PARTIAL. Done: `native_macos` (`src/debug/native_macos.cpp`, built
    only under `APPLE`) implements `DebugAdapter` for x86-64 and AArch64: launch
    to the real Mach-O entry point and attach, software breakpoints
    (int3/BRK #0) inserted and removed, continue/step-into/step-over/step-out,
    pause and terminate, registers get/set (`x86_THREAD_STATE64` /
    `ARM_THREAD_STATE64`), memory read/write (`mach_vm_read_overwrite` /
    `mach_vm_write`, with the covering pages made writable and their protection
    restored for breakpoints in text), thread list (`task_threads`; the main
    thread is reported with the pid, a trap in a created thread is reported on
    that thread by scanning thread PCs, because waitpid reports the process),
    and modules (VM regions with `proc_regionfilename`, so ASLR translation and
    libraries loaded with `dlopen` after launch resolve through the shared
    `resolve_address`). A refused `task_for_pid` is `debug.permission_denied`
    naming the `com.apple.security.cs.debugger` entitlement or root/sudo, and
    `docs/USER_GUIDE.md` documents that requirement. The entitlement is
    documented there; CI (`.github/workflows/ci.yml`, macos-15) runs the
    non-privileged tests unprivileged and `NativeDebug.*`, `DebugController.*`
    and `cli.debug_native*` under `sudo`. The same `NativeDebug` suite runs on
    macOS with no platform-weaker copy (the refused-attach remedy text is
    platform-specific, as it already was for Windows).
  - Deviation from the sketch, deliberate: execution control and stop
    notification use BSD ptrace (`PT_TRACE_ME`/`PT_CONTINUE`/`PT_STEP`, stops
    through waitpid, as documented in ptrace(2) for a traced child) instead of
    a Mach exception server, and attach uses the deprecated `PT_ATTACH` for
    the same reason. Mach supplies the task port, memory, threads, registers
    and regions; a Mach exception server would also need MIG-generated stubs
    (not shipped in the SDK headers) and `PT_THUPDATE` forwarding for every
    signal, behind the identical `DebugAdapter` interface. The ledger's
    prescribed task-port/entitlement half is kept whole.
  - Not done: any local macOS verification (this change was authored on a
    Windows host, where the file is excluded by the `APPLE` CMake guard; the
    macos-15 CI job is the compile-and-test proof and its evidence is pending
    this PR's run); conditional breakpoints and hardware watchpoints on macOS
    (the base adapter refuses them, as on Windows); the main thread after
    attach is the first port `task_threads` returns (exact after launch by
    exec, where only the main thread exists); dyld-shared-cache libraries are
    not reported as modules (they have no standalone file image to resolve
    against).
- **G14-T4 Windows on Arm.** ARM64 `CONTEXT` in `native_windows.cpp`.
- **G14-T5 Hardware watchpoints and conditional breakpoints.** Use the debug
  registers (x86 DR0-DR7, AArch64 DBGWVR through ptrace) where the OS allows.
  - **Status:** PARTIAL. Done on Linux x86-64: hardware watchpoints in DR0-DR3 and DR7
    (`set_watchpoint`, `donkey-cli debug launch --watch`). Done on Linux (x86-64 and
    AArch64): conditional software breakpoints. `set_conditional_breakpoint` takes a condition
    `<operand> <op> <value>` (`include/donkey/debug/condition.h`, `src/debug/condition.cpp`): the
    operand is a host register (`rsp`, `x0`) or the 8-byte word at an address (`*0x4010`), the
    operator is one of `== != < <= > >=`, and the value is decimal or hex. A condition is parsed
    when it is set, and a register the host does not have is refused. A trap whose conditions are
    all false is passed over: the thread steps off the breakpoint with every other thread stopped,
    the breakpoint goes back in, and the target runs on. No hit is counted and nothing is
    reported. A condition that cannot be read stops the target and says why. A breakpoint that
    already exists at the address is refused, because attaching a condition would change it.
    `donkey-cli debug launch --break-if SYMBOL|ADDR CONDITION` takes the same syntax; a `*SYMBOL`
    operand names a data symbol, and the address is a file address that is translated to runtime.
    Evidence: `BreakCondition.*` (parser and comparison truth tables), `NativeDebug.Conditional*`
    and `NativeDebug.ConditionOnARegisterIsReadAtTheHit` against `donkey_test_debuggee` (the stop
    comes at the third call, the hit count is 1, a false condition never stops and the program
    exits 42), `cli.debug_native_condition_json`, `cli.debug_mock_condition_is_unsupported` and
    `cli.debug_break_if_rejects_a_malformed_condition`. Mutations checked: never passing a trap
    fails two native tests; not reinserting the breakpoint after the silent step fails the
    counting test. The AArch64 path is compiled but not run: the test host is x86-64.
    Done on Linux x86-64: conditions on hardware watchpoints (`set_conditional_watchpoint`, and
    `donkey-cli debug launch --watch-if SYMBOL|ADDR[:LEN][:rw] CONDITION`). The condition is parsed
    and its register checked when the watch is set, so a refused one takes no debug register. It is
    evaluated after the access, so the stop reports the value written. A watch trap whose
    conditions are all false is passed over: no hit is counted, nothing is reported, and the target
    runs on. Evidence: `NativeDebug.ConditionalWatchpointStopsOnlyWhereItsConditionHolds` (the
    counter is written 1, 2 and 3, and the target stops only at 2),
    `NativeDebug.ConditionalWatchpointRefusesABadConditionBeforeAnySlotIsUsed`, and
    `cli.debug_native_watch_if_json` (one watch stop, then exit 42). Mutation checked: disabling
    the pass-over branch fails the stop test.
    Not done: conditions with more than one comparison; a condition on a register of a thread
    other than the one that hit; conditional watchpoints or breakpoints on remote targets (`Z2`-`Z4`
    unconditional watchpoints are implemented in `GdbRemoteAdapter`, verified on loopback mock
    server only — see G14-T1);
    FreeBSD, macOS and Windows on Arm (T2 to T4).

### G15 Loaders and multiple images

- **G15-T1 ELF relocatable objects and static archives.** Apply relocations
  for x86-64 and AArch64 (the common types; the rest → Partial), and list the
  `.a` members.
  - **Status:** PARTIAL. Done: static archives are listed. `read_archive`
    (`include/donkey/binary/archive.h`, `src/binary/archive.cpp`) reads the System V and GNU
    names (the `//` table and `/<offset>`), the BSD `#1/<length>` names and the symbol
    tables, with bounded member counts, names and offsets, and returns a partial index
    at the first malformed header. `donkey-cli archive list <file> [--json]` prints the
    members. Evidence: a GNU `ar` archive (`tests/fixtures/archives/libcheck.a`) lists the
    same object members as `ar t` (`cli.archive_list_gnu`); eleven `Archive.*` unit tests
    cover the BSD form, padding, truncation, the member limit and sanitizing; `fuzz_archive`
    ran 4.2 million inputs in 60 s under ASan and UBSan with no finding. The archive
    members are not yet opened as binaries.
  - **Status (relocations):** PARTIAL. Done: an ELF relocatable object (`ET_REL`) is laid
    out from `kObjectBase` (0x1000), its allocated sections are copied and patched, and its
    symbols take their layout addresses (`link_relocatable_object`,
    `include/donkey/binary/relocate.h`, called from `load_binary`). Applied: x86-64 `64`,
    `PC32`, `PLT32`, `32` and `32S`; AArch64 `ABS64`, `CALL26`, `JUMP26` and `PREL32`.
    A relocation that cannot be applied is a diagnostic and sets `partial`. A call or
    data reference to a symbol the object does not define is `elf.relocation_unresolved`:
    the second object is needed for it, which is G15-T2. Evidence: `Relocate.*` (x86-64,
    built with GCC) and `RelocateAArch64.*` (built with clang for AArch64): the data
    pointer holds its target's address, a call reaches its callee, and the unresolved
    call is reported. `fuzz_binary` runs both objects as seeds (60 s and 45 s, no
    finding).
  - **Later additions:** the TLS relocations named in the G15-T1 task are done, x86-64
    local-exec included. Also applied: GOT-based relocations
    (`GOTPCREL`, `GOTPCRELX`, `REX_GOTPCRELX`), the AArch64 page and `LO12` forms
    (`ADR_PREL_PG_HI21`, `ADD_ABS_LO12_NC`), `COMMON` symbols placed in zero-filled `.bss`,
    and TLS: x86-64 local-exec, initial-exec, global-dynamic and local-dynamic (relaxed as `ld`
    does), and AArch64 local-exec, initial-exec and TLSDESC. Evidence: `RelocateTls.*`,
    `RelocateGot.*`, `RelocateCommon.*` and `RelocateAArch64.*`. Not done, and recorded as
    follow-ups: the classic AArch64 global- and local-dynamic sequences (`-mtls-dialect=trad`,
    which need `__tls_get_addr`), and the relocations of non-allocated sections (debug
    information), which the code leaves unapplied on purpose.
- **G15-T2 Several images in one project.** Load several binaries, resolve
  imports to exports by name and library, and add cross-image xrefs. This is
  acceptance project A14's gap.
  - **Status:** PARTIAL. Done for ELF:
    - `resolve_imports` (`include/donkey/binary/link.h`, `src/binary/link.cpp`) binds each import
      of an image to the first other image, in link order, that exports the name and is one of
      the libraries the importer names: DT_NEEDED (matched against the provider's DT_SONAME or
      file name), or the DLL named by a PE import (matched by file name). Unbound imports are
      counted.
    - `plt_stub_imports` (`include/donkey/binary/plt.h`, `src/binary/plt.cpp`) names each PLT stub
      by the import its JUMP_SLOT relocation calls. x86-64 stubs and AArch64 stubs are read; the
      AArch64 scan tries every 4-byte position, because lld 18's BTI stubs are 24 bytes apart
      (16-byte scanning named one of the two imports in the fixture and missed the other).
    - `resolve_import_calls` (`include/donkey/analysis/link_calls.h`, `src/analysis/link_calls.cpp`)
      binds each call or jump the analysis finds through a stub to the export `resolve_imports`
      chose, so a call to `provided_fn@plt` names the provider's address. A call to an import no
      input exports is listed as unbound.
    - `donkey-cli link <executable> <library>... [--json]` prints the bindings, the calls and the
      unbound counts, and reports when an analysis was partial.
    - `donkey-cli project link <database> [--json]` links the images of a project in the order they
      were saved (the first is the executable). Each file must still match the SHA-256 the project
      recorded; a changed file is refused with `project.image_changed`.
    - Evidence: `Link.*` (5), `LinkCalls.*` (3), `PltStubs.*` (3), `PltStubsAArch64.*` and
      `LinkCallsAArch64.*` on the BTI fixtures in `tests/fixtures/link/aarch64/`; CTest
      `cli.link_*`, `cli.project_link_*`, and `cli.project_link_refusals` (a changed file and a
      one-image project are refused). Mutations checked: removing the library rule fails two
      `Link.*` tests; looking up stubs by the call site fails two `LinkCalls.*` tests; removing
      the SHA-256 check fails `cli.project_link_refusals`.
    - Done (x86-64 ELF): calls that read a GOT slot directly (`call *slot(%rip)`, which `-fno-plt`
      code makes) are bound like PLT calls. `got_import_slots` (`include/donkey/binary/plt.h`)
      names each GLOB_DAT slot of an import, and a Data xref from an indirect call or jump to such
      a slot is an `ImportCall`; a plain load of the slot is not listed. A symbol the image defines
      is not an import, so neither its PLT stub nor its GOT slot is named (this was a bug in the
      PLT reader, found by the fixture: the stub of an interposable own function was listed as an
      unbound import). Evidence: `GotSlots.*` (2), `LinkCalls.ACallThroughAGotSlot*` (2),
      `LinkCalls.ALoadOfAGotSlot*`, `LinkCalls.ACallThroughARegisterLoaded*`,
      `LinkCalls.ACallToAFunctionTheImageDefinesIsNotListed`, `PltStubs.AStubForAFunction*`, and
      `cli.link_reports_calls_through_got_slots`, on `libconsumer_got.so` (built with `-fno-plt`,
      see `tests/fixtures/link/PROVENANCE.md`). Mutations checked: removing the indirect-transfer
      check fails the two negative `LinkCalls` tests; removing the imported-name filter from the
      GOT reader fails `GotSlots.ASymbolTheImageDefinesIsNotAnImportSlot`; removing it from the PLT
      reader fails the two own-function tests.
    - Done (PE, x86-64): a PE import is an IAT slot, so a call that reads it (`call *slot(%rip)`)
      is bound like a GOT call. `resolve_import_calls` takes the slots from
      `AnalysisResult::import_slots`, which the analysis fills with the IAT slots of a PE image, and a
      MinGW `jmp *slot(%rip)` import thunk is a stub (the analysis names it by its import), so a call
      to the thunk binds too. The provider is the DLL the import descriptor names, matched against
      the provider's file name, and a name imported from two DLLs is matched to the binding of its
      own DLL through the slot (never to the first binding); a name that appears twice with no DLL
      to tell them apart is left unbound. Evidence: `Link.APeImport*` (2), `LinkCalls.APe*` (4),
      `LinkCalls.ADuplicate*` (2), CTest
      `cli.link_binds_pe_imports_by_dll`, `cli.link_reports_calls_through_iat_slots`,
      `cli.link_reports_calls_through_import_thunks` and `cli.project_link_pe_*`, on
      `tests/fixtures/link/pe/` (MinGW-w64 GCC; see its PROVENANCE.md). Mutations checked: removing
      the IAT slots fails `LinkCalls.APeCallThroughTheIat*`; removing the thunk stubs fails
      `LinkCalls.APeCallThroughAnImportThunk*`; removing the DLL-name rule fails both
      `Link.APeImport*` tests.
    - Not done: a call through a register that code loaded from a GOT slot first (the call does
      not read the slot itself, so it is not bound; `libconsumer_got.so`'s `_init` is the
      fixture for this); imports used as data pointers (their xrefs are data, not calls); Mach-O
      cross-image calls (no `__stubs` reader, so there is nothing to bind yet); AArch64 GOT calls
      (`adrp`/`ldr`/`blr`); ordinal imports, forwarded exports and PE delay-load imports. The
      project does not store the cross-image results: `project link` recomputes them.
- **G15-T3 Dumps and firmware.** ELF core files (show threads and memory),
  Windows minidumps (MIT-licensed format docs), Intel HEX and S-records as raw
  images.
  - **Status:** PARTIAL. Done: Intel HEX and Motorola S-records (`decode_records`,
    `include/donkey/binary/records.h`, `src/binary/records.cpp`). A file whose first line is
    a record is decoded into one flat image at its lowest address, with 0xFF in the gaps,
    and analysed as a raw image; the start address becomes the entry point. A malformed
    record is an error that names its line, never a raw load. Evidence: eight `Records.*`
    unit tests (both formats, checksums, unknown types, records after the end, the size
    limit, detection, and a file loaded through `load_binary`), and `fuzz_records` ran 3.7
    million inputs in 46 s under ASan and UBSan with no finding. The ELF core reader
    (`read_elf_core`) gives the threads and file mappings, and the memory is the PT_LOAD
    segments. **Done:** Windows minidumps (`read_minidump`, `read_minidump_memory`, `minidump.h`):
    the architecture, exception, threads with x86-64 (including `eflags`), ARM64 (`x0`-`x28`,
    `fp`, `lr`, `sp`, `pc`, `cpsr`) and x86 (`edi`, `esi`, `ebx`, `edx`, `ecx`, `eax`, `ebp`,
    `eip`, `eflags`, `esp`) registers, modules with UTF-16 names, and the memory ranges, read
    by address. Evidence: nine `MinidumpReader.*` unit tests (the generated sample dump from
    `tests/fixtures/minidump/make_sample_minidump.py`, plus synthetic ARM64 and x86 context and
    `0xcc`/`0xcb` minimum-size boundary tests — synthetic fixtures only, following Microsoft's
    documented layout, not Windows output), `cli.core_minidump`, and the
    `fuzz/fuzz_minidump.cpp` harness: 319,333 runs in 61 s under clang with ASan and UBSan,
    no finding. Not done: a dump written by Windows has not been checked; architectures beyond
    x86-64, ARM64 and x86 keep their threads without registers and report partial; the
    architecture for a raw record image is still supplied by the caller.

### G16 Scale

- **G16-T1 Real-world benchmark.**
  - **Status:** PARTIAL. Done: `tools/bench/scale_benchmark.py --binary PATH` measures
    `donkey-cli analyze` on an existing binary, with its SHA-256, wall time and peak RSS. The manual
    workflow's `real-binary` job runs it on libLLVM.so.1 from the pinned package
    `libllvm18=1:18.1.3-1ubuntu1` at 1M and 10M instructions. It ran on the hosted runner (run
    42467464472: both jobs succeeded and uploaded their artifacts). The
    local series, with the machine and the diagnostics, is in `docs/BENCHMARKS.md`. Every run is
    Partial, because each budget or the block bound stops it first. Two defects found by this
    benchmark were fixed: the block bound was exceeded (`Cfg.TheBlockBoundHoldsAcrossFunctions`),
    and the instruction-budget diagnostic was repeated per function
    (`Cfg.TheInstructionLimitIsReportedOnceForAllFunctions`). Not done: UI frame times with the UI
    scripts; a second real binary (Firefox `libxul` is not redistributable, so it is not committed).
  - Design (kept for reference): A CI job (`workflow_dispatch` only) downloads pinned, checksummed,
    redistributable large binaries and records analysis time, peak RSS and
    UI frame times with the UI scripts. Results go into
    `docs/BENCHMARKS.md`, labelled with the machine.
  - Candidates: a release build of LLVM `clang` (Apache-2.0), or Firefox's
    `libxul` (MPL-2.0; do not commit it, download it).
- **G16-T2 Incremental re-analysis.** After an edit, re-analyse only the
  affected functions. Measure on the benchmark.
  - **Status:** PARTIAL (third bounded slice, stacked on the first two, plus surviving
    gap-slice carrying). `analyze_incremental`
    reuses the previous result, decodes again only the pieces an edit moved, re-walks the
    affected functions (owners of changed instructions or seeds, no-return ancestors,
    gap-start dependents) and merges the rest, returning the full result field for field
    (`Incremental.*`, 30 tests on synthetic and tiny-ELF fixtures: define/remove starts,
    interior starts, data ranges and their undo, previous gap starts — no edit, invalidated
    by a data range, covered by a new start, turned into a user start, target made a start,
    surviving an unrelated edit carried, an instruction change inside it re-walked, turned
    into a collected start re-walked, dropped by the removed-starts list, and a carried slice
    surviving an undo — and previous jump tables — unrelated edit, target made data, recovered
    by undoing data, case made a start, indirect-call table recovered by undo, a gap dispatch
    carrying a table, and the in-text tests below). Previous gap starts are supported: old
    gap seeds are changed seeds for the pre-gap re-walk, the gaps are recomputed on the merged
    pre-gap graph exactly as a full pass computes them, a previous gap the edit turns into a
    collected seed is re-walked so its CFG record takes the new provenance, and a surviving
    gap whose previous slice no changed instruction, changed seed boundary, stored jump-table
    or indirect-call target, or newly propagated no-return callee touches is carried as a
    final slice instead of being re-walked (0 functions re-walked for a no edit and for an
    unrelated seed or padding edit on the fixtures); every other surviving gap is re-walked
    as a final seed. Previous jump tables whose
    proven bytes lie outside decoded code (in `.rdata`, or already excluded by user data) are
    supported: each table rides with its owning function's slice, carried when the slice is
    carried and recaptured when it is re-walked (recovery is deterministic from the walk, the
    new instructions and the same file bytes), and the merged graph lists them in seed order.
    One affected-set rule was added with them: when any instruction changed, owners of a
    previously unresolved indirect jump or table call are re-walked, because recovery
    validates table entries against the instruction stream and an added instruction at an
    entry address (named by no previous block or edge) can resolve it. In-text jump tables are
    supported on x86/x86-64: a hole in the previous stream (bytes an earlier pass proved to be
    data) is decoded again with the decoder resynchronising on the next previous instruction,
    the table's owning function is re-walked so the walk recaptures it, and when the walk
    proves bytes that are still decoded code they are excluded and the stream decoded again,
    for up to three rounds as a full pass. Holes are accepted only when a previous jump table
    proved them, and a table recovered in a gap or data-pointer function still falls back
    (those walks settle it later). The five in-text tests are
    `PreviousJumpTableInTextMatchesFull`, `InTextJumpTableUnrelatedEditMatchesFull`,
    `InTextJumpTableBytesMadeDataMatchesFull`, `InTextJumpTableRecoveredByUndoMatchesFull`
    and `InTextJumpTableUndoneMatchesFull`, each comparing with the full analysis field for
    field. The desktop `Session` re-analysis path calls it with fallback to the full analysis
    on any doubt: a previous result Partial other than the exception-data diagnostics
    (recomputed on the merged graph), a hole in the previous stream that no previous jump
    table proved (an in-text literal pool), a jump table whose proven bytes are in decoded
    code and whose owner is a gap or data-pointer function, propagated no-return marks the
    edit touches or a capped previous propagation, non-tiling instructions, other option
    changes, undecodable changed pieces, changed import bindings, or a resource limit the
    new run would reach. Measured on the generated 20,000-function program (Release, median
    of 5, machine in `docs/BENCHMARKS.md`): removing a function start re-walks 0 of 20,084
    functions in 262.1 ms against 378.5 ms full; defining a start inside a function re-walks 2
    in 256.4 ms against 373.5 ms; a data-range edit re-decodes the touched section
    (221,309 instructions) and saves nothing (380.5 ms against 372.7 ms). Measured on a second
    generated program whose previous result carries 1,498 gap starts and 1,500 jump tables
    (546,840 instructions, same machine and method): no edit re-walks the 1,498 gap functions
    in 1,407.2 ms against 4,259.5 ms full; a data edit over a jump-table target re-decodes the
    section and re-walks 1,505 functions in 1,711.8 ms against 4,225.1 ms. The RPC server is
    wired too: `IncrementalAnalysisCache` (`donkey/analysis/analysis_cache.h`) keeps the
    current result with the options that produced it, and a boundary write (code start, data
    range, function start) retains that pair as the incremental baseline instead of dropping
    it, so `serve` re-analyses incrementally on the next read and in full on any doubt;
    display-only writes keep the cache. `AnalysisCache.*` pins the wiring (full first run,
    incremental after invalidation, baseline kept across repeated edits, reset forcing a
    full run, a doubtful baseline falling back) beside `Incremental.*`'s field-for-field
    contract. The second program above was not re-measured for gap-slice carrying: its
    generating source and harness were temporary and are not committed (`docs/BENCHMARKS.md`),
    so the identical binary cannot be rebuilt on this host (WSL here is docker-desktop, with
    no GCC), and the carrying evidence is the fixture-level stats above. In-text jump tables are
    supported on x86 (a hole an earlier table proved is decoded again; a walk that recovers a
    table over decoded bytes makes them data, in at most three rounds as a full pass does;
    AArch64, ARM and in-text literal pools still fall back). Not done: data edits that avoid re-decoding the touched section's pieces, and trimming
    the fixed linear work (seed collection, xref/call-graph rebuilds) that bounds the saving. Regression from this
    slice, fixed separately: `collect_seeds` gathered the `.eh_frame`/`.pdata` ranges into
    a local that never reached `SeedCollection::unwind_ranges`, so both passes handed
    `gap_function_starts` an empty range set and it invented starts inside unwind ranges;
    `GapStarts.CandidateInsideAnUnwindRangeIsNotAStart` fails without the fix and passes
    with it (the benchmark numbers above were not re-measured for the fix).

### G17 UI breadth (P3)

- Byte, immediate and regex search (T2, DONE); a cross-reference graph (T4,
  DONE); a command palette (T1, DONE); synchronised views (G17-T5, DONE);
  theme editor (DONE).
- Synchronised views (G17-T5): the disassembly, hex dump, decompiler and CFG
  graph keep one shared selection. A click in any of them selects the address;
  the others scroll to it, and Follow Selection (View menu) turns that
  scrolling off while keeping the selection shared. `ui.script_sync` drives
  it.
- Theme editor: the Theme window edits the seven colour tokens the built-in
  dark theme derived its palette from plus the font scale, through the shared
  colour and slider components; changes apply live and are saved to
  `theme.ini` in the configuration directory beside `layout.ini` when an edit
  ends or on Reset, and are loaded at startup;
  `ui.script_theme_save`/`_restore` drive it.
- Each feature needs a UI script.

### G18 Signed releases (owner)

The owner provides an Apple Developer ID certificate and notarisation
credentials, and a Windows code-signing certificate, as repository secrets.
Then `.github/workflows/package.yml` signs and notarises (`codesign
--options runtime`, `notarytool submit --wait`, `stapler staple`; `signtool`
for the `.exe`). Agents must not create, guess or request these secrets.

### G19 Accessibility (research)

Dear ImGui has no accessibility tree. The options are:

- an accessibility bridge per platform that mirrors the shared components
  (`src/ui/components`): AT-SPI, NSAccessibility, UI Automation
- AccessKit (MIT/Apache-2.0, Rust; the rules forbid Rust for Donkey code, so
  this needs **[owner decision]**)

The first step is a written design in `docs/` only.

---

## 5a. Parity gaps G20 to G32

These gaps were added on 2026-11-13 from the scorecard in `docs/PARITY.md`.
G01 to G19 came from comparing features with IDA Pro. G20 to G32 come from
asking what a user still has to leave Donkey for, in IDA Pro or in Ghidra.

They are written at gap level, not yet at the file-by-file level of G01 to
G07. **The first task of each gap is T0: write the task-level plan** (files,
steps, test names, done-when, pitfalls) in this file, in its own PR, after
reading the code the gap touches. Do not start T1 of a gap whose T0 is not
merged. "Donkey today" in each entry was checked against `main` at `eb9fa61`.

Shared terms:

- **R1** is the reference corpus of real programs that G20-T1 defines.
- **[ground truth]** marks a task measured against the unstripped build of
  the same program, with no reference tool (see `docs/PARITY.md` section 2).
- A threshold marked "proposed" is fixed by the owner after the first
  measured baseline. Never lower one to pass.

### G20 Decompiler coverage on real programs (P0)

**Why.** The differential corpus proves the decompiler correct on a small set
of functions. IDA Pro and Ghidra decompile nearly every function of a real
program. Nothing measures Donkey on whole programs, so the order of the
decompiler work is a guess.

**Donkey today.** The corpus in `tests/corpus/*.c` (see
`docs/SUPPORT_MATRIX.md`). No whole-program measurement in the ledger's own plan. Baseline
(`main` at `1a92abf`, [`AUDIT.md`](AUDIT.md)): on 1,893 sampled functions, Complete 11.0%,
Partial 58.1%, InvalidIR 25.8%, Unsupported 4.7%, crash 0.3%.

**Tasks.**

- **T0.** Task-level plan.
- **T1 [ground truth].** Define R1: permissively licensed programs (proposed:
  zlib, Lua, SQLite, and a static musl libc program) fetched in CI from
  pinned URLs with SHA-256, built at `-O0` and `-O2` for x86-64, each as an
  unstripped and a stripped binary. AArch64 follows through the cross
  compiler. Record the provenance as `docs/DESIGN.md` §11.5 requires.
- **T2.** A batch run over R1 that records for every function: Complete,
  Partial with its first note, Unsupported, or error. Publish the counts and
  the 20 most frequent Partial reasons as a CI artifact and as a table in
  `docs/SUPPORT_MATRIX.md`.
- **T3.** A ratchet: the Complete count per program and level is stored in
  the repository, and CI fails when it drops.
- **T4 [oracle].** Extend the execution comparison to the R1 functions that
  can be called in isolation (a manifest of pure functions), so Complete on
  R1 is verified as it is on the corpus.

**Done when.** The ratchet runs in CI, and the reason table is used to order
G21, G01, G08 and G04. Proposed parity threshold for scorecard row 6: at
least 90% of R1 functions are Complete or Partial with a full body, and no
verified function disagrees with the compiled code.

**Pitfalls.** Do not commit built binaries. Keep the job inside the CI time
budget (sample large programs, and say that you sampled). A function that is
Complete but not executed is not verified: report the two counts separately.

#### G20-T0 task-level plan (written 2026-11-21, before any G20-T1 code)

**Spike, measured on `main` at `3263c84`.** The proposed sources were fetched and built on Ubuntu 24.04 x86-64
with GCC 13.3.0 and the distribution defaults (PIE, `-fstack-protector-strong`, `-fcf-protection`), with the cross
GCC 13.2.0 for AArch64, and with `musl-gcc` from musl 1.2.4 (Ubuntu `musl-tools` 1.2.4-2). A Release
`donkey-cli decompile <binary> --json --max-functions 1000000` then ran on each, one process per binary. The spike
is not the T2 result; T2 measures again, in CI, from the manifest.

| Binary (x86-64, unstripped) | Functions | Complete | Partial | Other | Time |
|---|---|---|---|---|---|
| zlib 1.3.1 `libz.so`, -O0 | 207 | 58 | 149 | 0 | 0.8 s |
| zlib 1.3.1 `libz.so`, -O2 | 185 | 40 | 145 | 0 | 0.6 s |
| Lua 5.4.7 `lua`, -O0 | 1,178 | 174 | 1,004 | 0 | 1.6 s |
| Lua 5.4.7 `lua`, -O2 | 794 | 77 | 717 | 0 | 1.5 s |
| Lua 5.4.7 `lua`, -O2, static with musl | 987 | 124 | 863 | 0 | 2.3 s |
| SQLite 3.46.1 `sqlite3` shell, -O0 | 3,067 | 584 | 2,483 | 0 | 9.9 s |
| SQLite 3.46.1 `sqlite3` shell, -O2 | 1,987 | 211 | 1,776 | 0 | 18.2 s |

The x86-64 total is 1,268 Complete functions out of 8,405 (15.1%). No function was Unsupported or InvalidIR, and
none crashed. The AArch64 builds of Lua and SQLite at -O0 and -O2 decompile in 1 to 11 s each: Lua -O2 has 49
Complete functions out of 790, and SQLite -O2 has 169 out of 1,989.

The stripped copies (`strip`) of the x86-64 -O2 builds give these function counts, against the `t`/`T` symbols
of the unstripped symbol table:

| Build | Functions found | Symbols |
|---|---|---|
| Lua | 789 | 704 |
| SQLite | 1,982 | 1,897 |
| zlib | 180 | 136 |
| static musl Lua | 920 | 994 |

The static musl build is the one with fewer functions than symbols: musl's assembly functions have no
`.eh_frame` entry. The whole of R1 runs well inside the CI budget, so T2 decompiles every function and samples
nothing.

The first specific note of each Partial function, across the seven x86-64 builds (7,137 Partial functions), leaving
out the two notes every x86-64 function carries ("integer subset; locals are not recovered" and "signature inferred
from System V ABI register use"):

| Partial functions | First specific note | Gap |
|---|---|---|
| 4,235 | outgoing call arguments and return values follow no modelled ABI | G21 |
| 1,646 | fs- or gs-relative memory (thread-local storage) is not modelled | new: the stack protector's `%fs:0x28` canary |
| 979 | jump leaves the function; treated as a tail call | G21, G24 |
| 144 | the returned register is not determined by the definitions that reach the return | G21 |
| 62 | floating-point results assume the MXCSR rounding mode | G01 |
| 54 | others: flags not modelled (21), `rax` and `xmm0` both written (12), tail jumps (11), and 10 more | G02, G21 |
| 17 | no note other than the two generic ones | none: a Partial result must name its reason, so T2 lists these and each is fixed or explained |

The stack-protector row is a finding of the spike. A function built with `-fstack-protector-strong` reads the
canary through `%fs`. T2 keeps the distribution defaults, because real programs are built with them. Whether the
canary load and check become a modelled idiom is a G21 question, not decided here.

**R1.** The manifest `tools/r1/r1.json` lists each source and each build. A source entry has the name, the
version, the URL, its SHA-256, the licence, the source files and the flags.

The four sources are redistributable but are not redistributed: the build fetches them, and nothing built is
committed.

| Source | Licence | URL | SHA-256 |
|---|---|---|---|
| zlib 1.3.1 | zlib | `https://zlib.net/fossils/zlib-1.3.1.tar.gz` | `9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23` |
| Lua 5.4.7 | MIT | `https://www.lua.org/ftp/lua-5.4.7.tar.gz` | `9fbf5e28ef86c69858f6d3d34eccc32e911c1a28b4120ff3e84aaa70cfbf1e30` |
| SQLite 3.46.1 amalgamation, the version `cmake/DonkeyStorageDependencies.cmake` already pins | public domain | `https://www.sqlite.org/2024/sqlite-amalgamation-3460100.zip` | `77823cb110929c2bcb0f5d48e4833b5c59a8a6e40cdea3936b99e199dbbe5784` |
| musl 1.2.4, as `musl-gcc` links it | MIT | Ubuntu package `musl-tools` 1.2.4-2, not a download | the package version is recorded and checked |

The builds:

- `libz.so`, `lua` and `sqlite3` at -O0 and -O2, for x86-64 and for AArch64 (the cross compiler).
- `lua` at -O2 linked statically with musl, for x86-64 only. `musl-tools` has no AArch64 cross form; the output
  says so.
- Each build is kept unstripped and as a `strip` copy.

That makes 26 binaries. The provenance that `docs/DESIGN.md` §11.5 requires is written to the measurement output
for every binary: the source, licence, compiler and version, flags, level, architecture and the binary's SHA-256.

**Tasks and files.** The tools are a CMake script and a C++20 program, so no Python runtime is needed, in line with
`docs/DESIGN.md` §1, item 4.

- **T1 [ground truth]** `tools/r1/r1.json`, `tools/r1/build.cmake` (run with `cmake -P`) and `tools/r1/README.md`.
  - `build.cmake` downloads each source into a cache directory with `file(DOWNLOAD ... EXPECTED_HASH SHA256=...)`,
    so a hash mismatch stops it before anything is unpacked.
  - Before extracting, it lists the archive with `file(ARCHIVE_EXTRACT ... LIST_ONLY)` and refuses any member
    with an absolute path or a `..` component.
  - It compiles with the manifest's flags and `-ffile-prefix-map`, and writes `binaries.json`.
  - For every binary, `binaries.json` records the provenance above and the identity of the compiler that built
    that binary. The identity is the first line of that compiler's `--version` (`gcc`, or
    `aarch64-linux-gnu-gcc` for AArch64) and its package version (`gcc-13`, `gcc-aarch64-linux-gnu`,
    `musl-tools`). A change to either compiler is therefore seen on the binaries it built.
  - The ground truth for the stripped builds is the defined function symbols, with sizes, of the unstripped twin:
    every `SymbolKind::Function`. The ELF reader maps both `STT_FUNC` and `STT_GNU_IFUNC` to that kind
    (`src/binary/elf.cpp`). Both are counted as starts, because an IFUNC symbol's value is the start of its
    resolver, which is code.
  - The T2 tool reads these symbols through Donkey's own ELF reader (`donkey::load_binary`,
    `BinaryImage::symbols`). The CLI has no symbol-listing command, and none is needed.
  - Tests:
    - `cmake/checks/r1_build_refusals.cmake` runs `build.cmake` on two inputs: a source whose hash does not match,
      and a committed 1 KiB tar fixture with a `../escape` member (`tests/fixtures/r1/`, with provenance). It
      checks that both are refused.
    - `R1.ManifestSchema` (in `tests/unit/r1_test.cpp`) refuses unknown keys and a missing hash.
    - `R1.SymbolsMatchReadelf` compares, on one corpus library, the starts and sizes read through Donkey with the
      `FUNC` and `IFUNC` rows of `readelf -sW`. The library is built with one IFUNC, so both types are covered.
- **T2.** `tools/r1/r1_tool.cpp` (the C++20 program `donkey-r1`, built when `DONKEY_BUILD_R1_TOOL=ON`; its logic
  lives in a small library tested by `tests/unit/r1_test.cpp`), plus one change to the CLI.
  - The CLI change: `decompile --json` gains a `"notes"` array on each function, holding the lifter's notes in
    order. This only adds a field, so `kJsonSchemaVersion` stays 1. A CLI test checks the field on
    `${DONKEY_MUSL_PROGRAM}`, and the measurement does not scrape `// note:` comment lines.
  - The CI job runs `donkey-cli decompile --json --max-functions 1000000` on every binary, one process per binary
    under `timeout`.
  - `donkey-r1 measure` reads those outputs with `donkey::parse_json`, with limits raised to the size of the
    largest output. For each function it records the status: Complete, Partial, Unsupported, InvalidIR, or error.
    An error means the process failed, timed out or wrote unreadable output, and is recorded for the whole binary.
  - `measure` accepts output that has no `notes` array, such as the output of a CLI built before T2. Then it
    reports no reasons. The ratchet counts (Complete, Unsupported, InvalidIR, error and missed starts) never
    depend on notes, so a base CLI from before T2 can still be compared (see T3).
  - For each Partial function it records the first specific note and every note.
  - For each stripped binary it records the starts found, against the unstripped symbol starts: matched, missed
    and extra. That is G24's measure on R1.
  - It writes `r1-result.json` and a Markdown table, both uploaded as a CI artifact. The table of the 20 most
    frequent first notes goes into `docs/SUPPORT_MATRIX.md`, with the commit it was measured at.
- **T3.** The ratchet: `tools/r1/baseline.json` and `donkey-r1 check`.
  - The baseline holds counts for each binary (program, architecture, level, stripped or not): Complete,
    Unsupported, InvalidIR, error and missed starts. Each entry also records the identity of the compiler that
    built that binary and the binary's SHA-256. The hash covers every build input at once: the source, the flags,
    the manifest and the compiler.
  - The check always compares against the baseline as it is at the base commit
    (`git show <base>:tools/r1/baseline.json`), never against the file in the PR. A PR that edits the baseline
    therefore cannot lower the bar it is checked against. When the PR also changes `baseline.json`, the check
    verifies that the new file equals the counts the head measured.
  - The check fails when, for any binary, Complete drops, or Unsupported, InvalidIR, error or missed starts rise.
  - A count that improves passes and is printed. The PR that improves it runs `donkey-r1 check --update` and
    commits the new baseline.
  - If a binary's SHA-256 differs from its entry in the base baseline, the stored counts describe other bytes, so
    a comparison has to be made on the same bytes. That happens after a runner image update (a new compiler), or
    in a PR that changes a source version, a flag or the manifest. The job builds
    `donkey-cli` from the base commit (the PR's base SHA, or the previous commit on a push to `main`) and
    measures the same freshly built R1 binaries with it. It then checks the head against that base under the
    rules above.
    - A drop still fails.
    - A pass prints that the baseline is out of date, as a warning annotation. The next PR re-records the
      baseline with `--update`, and says that it does.
    - A change to the corpus or the compiler therefore cannot hide a regression. Such a change makes the job
      longer by one more CLI build.
  - The CI job is a new `r1` job in `.github/workflows/ci.yml` on `ubuntu-24.04`, with `gcc-aarch64-linux-gnu`
    and `musl-tools` installed. It builds the Release headless CLI and `donkey-r1`, then runs these steps in
    order:
    1. fetch and build R1;
    2. the T4 CTest, with `DONKEY_R1_DIR` set and `DONKEY_R1_REQUIRED=1`, so a skip fails in this job;
    3. decompile;
    4. measure;
    5. check.
  - A download is retried. A download that keeps failing is reported as a fetch failure, never as a ratchet
    result.
  - The budget: about 2 minutes to build the sources and, from the spike, about 2 minutes to decompile all 26
    binaries.
- **T4 [oracle]** `tools/r1/pure.json` and an executed comparison, `R1Oracle.PureFunctionsAgree`.
  - `pure.json` lists the R1 functions that can be called in isolation. Their arguments are integers or pointers
    to buffers the caller provides; they keep no global state, and every call they make can be modelled by the
    interpreter.
  - The candidates are the `libz.so` exports `adler32`, `adler32_z`, `crc32`, `crc32_z`, `adler32_combine`,
    `crc32_combine` and `zlibCompileFlags`. Lua's `lctype` helpers are macros, and its `lobject` functions are
    `LUAI_FUNC` (hidden visibility on ELF), so neither can be reached through `dlopen`, and Lua has no candidates.
  - A function joins the list only after its name is shown in `nm -D --defined-only` of the built library. The
    test checks this again and fails on a name that is not exported.
  - Each listed function runs natively through `dlopen` and through `donkey/ir/eval.h` on the same inputs, as
    the corpus does in `tests/unit/decompiler_corpus_test.cpp`.
  - Outside the `r1` job the test is skipped, with the reason given, when R1 has not been built. Inside the job
    it must run.
  - It reports verified Complete and unverified Complete separately.

**Done when.**

- T1 to T3 are merged, and the `r1` job is green on `main` with the baseline committed.
- The reason table is in `docs/SUPPORT_MATRIX.md`.
- The plans of G21, G01, G08 and G04 state how their order was checked against that table.
- The scorecard threshold for row 6 stays proposed until the owner fixes it after the first T2 baseline
  (`docs/PARITY.md` section 5).

**Pitfalls.**

- Never commit a downloaded or built file, and never skip a hash check, retries included.
- Never lower a baseline count to make CI pass. A drop is either a regression to fix, or a soundness fix whose PR
  says why the count fell. Only the second may lower the baseline, and its PR says so.
- The missed starts of a static musl build come from hand-written assembly with no unwind entries. They are a
  property of the binary, not noise, and stay in the count.
- The same source at the same level with the same compiler must give the same bytes. `binaries.json` records each
  SHA-256, so that two CI runs can be compared.

**T1 report (2026-11-21).** `tools/r1/r1.json` (the manifest) and `tools/r1/build.cmake` (fetch, check,
unpack and build, in CMake script mode) were done as planned.

On Ubuntu 24.04 x86-64, the script builds the 26 binaries in 2 minutes and writes the provenance of each to
`binaries.json`:

- the source with its version, licence and archive SHA-256;
- the toolchain, architecture, level and variant;
- the compiler's and the `strip` tool's `--version` line with their package versions;
- the flags;
- the binary's SHA-256.

A second build in another directory gave the same 26 SHA-256 values, so `-ffile-prefix-map` makes the
builds reproducible.

Three departures from the plan, each for a reason:

1. The hash is checked by the script after the download (`file(SHA256)`), not with `EXPECTED_HASH`. On a
   mismatch, CMake's own check stops the script with its own error and leaves the downloaded file on disk.
   The script instead deletes it, does not retry, and names both hashes.
2. The archive members are listed with `cmake -E tar tf`. `file(ARCHIVE_EXTRACT ... LIST_ONLY)` prints the
   list but does not return it. Every member must lie under the source's root, and an absolute path, a drive
   letter, a backslash or a `..` component is refused before anything is unpacked.
3. The test archives are made at test time with `cmake -E tar`, which keeps a `pkg-1/../escape.txt` member
   as written, so no archive is committed. The manifest schema is checked by `build.cmake`, the only program
   that reads `r1.json`, so its tests live in the same CMake check (`r1.build_script_refusals`): an unknown
   key, a missing key, a short hash and an unsafe root. `R1.SymbolsMatchReadelf` moves to T2, where
   `donkey-r1` first reads symbols.

The refusal check covers a wrong hash (the file is not kept), a `..` member, a member outside the root, the
four schema faults, and a good archive that is fetched and unpacked. It uses `file://` archives, so CTest
needs no network.

Not done in T1, and planned for T2 and T3: the decompile run, `donkey-r1`, and the CI job.

**T2 report (2026-11-21).** `donkey-r1` (`tools/r1/r1_tool.cpp` and `r1_measure.{h,cpp}`, a C++20
developer tool built with the tests and never installed) and `tools/r1/decompile.cmake` were done as planned.
The tool also needed two additions to `decompile --json`:

- a `"notes"` array, holding the lifter's notes in order;
- an `"unsupported"` array, holding the text of each distinct Unsupported statement.

Both are additive, so `kJsonSchemaVersion` stays 1. The `--no-pseudocode` flag leaves out the text and the
source map, which make up about 50 MB of SQLite's output. The status is still computed by formatting the
pseudocode, so InvalidIR is still found.

The measurement found four things:

1. **34 Partial functions gave no reason as a note.** Each of them has an instruction that is not lifted
   (`rol rdx, cl` in Lua's `rotl`, `syscall` in musl's wrappers, AArch64 `ldurb`). The only trace of it was
   a `/* unsupported: ... */` statement. The measurement now takes such an instruction as the reason when
   no specific note is given. Every Partial function of an unstripped build then has a reason; one Partial
   function of the stripped static musl build has neither a note nor an unlifted instruction.
2. **The order of reasons matters.** Putting unsupported instructions before notes made "unsupported
   instruction 'mov'" (1,544 functions) hide the thread-local storage note. The `%fs:0x28` load of the stack
   protector is an Unsupported `mov`. A specific note is therefore the first reason, and an unsupported
   instruction is the first reason only without one.
3. **Every found start of a stripped glibc build that is not a symbol is an import stub.** Those starts lie
   in `.plt`, `.plt.sec` or `.plt.got`, 966 in all. They are counted as stubs, apart from the 2 extra starts,
   which are both in static musl.
4. **The 109 missed starts** (measured at `2270daa`).
   - In each glibc x86-64 build they are five functions of the C runtime: `_init`, `_fini`, `frame_dummy`,
     `register_tm_clones` and `__do_global_dtors_aux`. Each glibc AArch64 build misses only `_init` and
     `_fini`; its other three have unwind entries. These are named by `DT_INIT`, `DT_FINI`, `DT_INIT_ARRAY`
     and `DT_FINI_ARRAY`, which the function discovery did not read; the G24 init and fini seeds (#88) now
     do.
   - In static musl they are 67 assembly functions with no unwind entry.

**Measured again at `3530b46`**, after the init and fini seeds and the Mach-O header fix:
- x86-64 is 1,269 of 8,406 Complete; AArch64 is unchanged.
- 14,816 of 14,887 stripped starts are found. The 71 missed are `register_tm_clones` in each of the six glibc
  x86-64 builds, which `frame_dummy` reaches by a tail jump, and 65 musl assembly functions.
- The 3 extra starts are musl's `_start`, `_init` and `_fini`, whose symbols are `NOTYPE`.

The CLI also states the analysis's own state (`"analysis_partial"` and `"analysis_diagnostics"`).
`measure` refuses an output whose analysis stopped at a resource limit (`analysis.instruction_limit`,
`analysis.block_limit`, `analysis.traversal_limit`), since functions may be missing from it. No R1 run hit
one. The analysis of every `libz.so` build and every AArch64 build is Partial for
`analysis.no_return_unverified` (G24-T3), which is recorded. That is the one diagnostic known to leave
function discovery whole. A binary with any other diagnostic, including an unknown one, is marked
`starts_may_be_missing`; no R1 binary is.

The results, the per-binary table and the 20 most frequent first reasons are in `docs/SUPPORT_MATRIX.md`
("Real programs").

Tests:

- `R1.ReadsBinaries`
- `R1.RefusesUnsafeOrIncompleteBinaries`
- `R1.RefusesAnAnalysisStoppedAtALimit`
- `R1.MarksAnalysesThatMayMissStarts`
- `cli.decompile_json_reports_an_analysis_limit`
- `R1.CountsADecompileOutput`
- `R1.AcceptsOutputWithoutNotes`
- `R1.RefusesUnusableDecompileOutput`
- `R1.NormalisesNotes`
- `R1.ComparesStarts`
- `R1.SymbolsMatchReadelf`: on a library with an IFUNC symbol, every `FUNC` and `IFUNC` start and size
  equals `readelf -sW`.
- `cli.decompile_json_lists_notes`
- `cli.decompile_no_pseudocode`
- `cli.decompile_no_pseudocode_needs_json`

**T4 report (2026-12-08).** `tools/r1/pure.json` and the executed comparison
`R1Oracle.PureFunctionsAgree` (`tests/unit/r1_oracle_test.cpp`) were done as planned.

- `pure.json` is schema 1: a `functions` array of at most 128 entries. Each entry names a binary of
  `binaries.json`, an exported symbol, its arguments (at most 8) and its result width. An argument
  has a `width` (8, 16, 32 or 64), an optional `max` (the largest value an integer takes) and an
  optional `buffer` (a pointer to that many writable bytes). The reader refuses unknown or missing
  keys, an unsafe binary name, a width that is not one of the four, a buffer on a non-64-bit
  argument or over 64 KiB, a `max` that does not fit the width, a duplicate entry, and more than
  128 entries or 8 arguments (`R1Oracle.ManifestSchema`).
- The manifest holds 14 entries: `adler32`, `adler32_z`, `crc32`, `crc32_z`, `adler32_combine`,
  `crc32_combine` and `zlibCompileFlags` of `libz-x86_64-glibc-O0.so` and `libz-x86_64-glibc-O2.so`,
  with the widths of `zlib.h` (`uLong` 64, `uInt` 32, `z_size_t` 64, `z_off_t` 64), a 256-byte
  buffer for the byte pointer and the length bounded by it. The AArch64 builds are not listed: the
  `r1` job is x86-64 and cannot call them (a foreign binary is reported and fails the test).
- Each entry runs 24 vectors: the small edge values first, then a deterministic pseudo-random
  stream; both runs get the same values and buffer bytes. The result is compared under the
  declared return width, and every argument buffer is compared after the call. A Complete
  function that differs fails with the vector and both values printed; a Partial function that
  differs is reported, not failed (Complete is the claim the oracle checks). Verified Complete and
  unverified Complete (Complete, but the interpreter could not run it) are reported separately:
  only the first is evidence.
- The function is found by address: `dlsym`/`GetProcAddress` gives the runtime address, which is
  turned into the image address (a PE's preferred base is added back), so a stripped binary works
  and a listed name that is not exported fails.
- The `r1` job now builds `donkey_unit_tests` too (tests were off) and runs
  `ctest -R '^R1Oracle'` with `DONKEY_R1_DIR` and `DONKEY_R1_REQUIRED=1` between the R1 build and
  the decompile; the step has a 300 s timeout, and the IR run is bounded by the interpreter's
  step limit, so neither a native call nor an IR loop can hang the job. Building the unit test
  binary for this one test is several minutes of the job: it lives with the other unit tests, so
  the job builds the one target that holds it.

What ran here (Windows x64, MinGW-w64 GCC 16.2.0): `donkey_unit_tests --gtest_filter=R1Oracle*`
ran `R1Oracle.ManifestSchema` (passes), skipped `R1Oracle.PureFunctionsAgree` with the printed
reason (R1 is not built), and ran `R1Oracle.HarnessAgreesOnAFixture`: the library built from
`tests/fixtures/r1/pure_fixture.c` gives `fixture_add`, `fixture_fib`, `fixture_sum` and
`fixture_weighted` Complete and verified on 24 vectors each. The last two take a 256-byte buffer
argument, and `fixture_weighted` takes it after an integer argument, so a buffer is not always
argument 0. With `DONKEY_R1_REQUIRED=1` and no `DONKEY_R1_DIR`, `R1Oracle.PureFunctionsAgree`
fails, as the job needs.

**Measured on 2026-12-12** (WSL Ubuntu 26.04 x86-64, GCC 15.2.0, musl 1.2.5; not the CI image,
which is Ubuntu 24.04 with GCC 13 and musl 1.2.4, so the R1 binaries are not the CI bytes):
`tools/r1/build.cmake` fetched and built all 26 R1 binaries, and `R1Oracle` ran with
`DONKEY_R1_DIR` and `DONKEY_R1_REQUIRED=1` on the Debug headless build
(`donkey_unit_tests --gtest_filter='R1Oracle*'`; the three tests pass). Of the 14 entries, 8 are
Complete and verified on 24 vectors each (`adler32_z`, `crc32_z`, `adler32_combine`,
`zlibCompileFlags`, at -O0 and -O2), 6 are Partial (`adler32`, `crc32`, `crc32_combine`, at -O0 and
-O2), each a wrapper that tail-calls (`jump leaves the function; treated as a tail call`, and `rax`
is read after a call that does not define it), so the interpreter cannot run the call
(`ir.eval_call: the call has no modelled signature`), and none is Complete with a result that
differs. A Partial entry is not evidence. All 14 `libz.so` entries are exported and found by
address. The GitHub `r1` job has not run this. A listed function that lifts Partial is reported; a Complete one that cannot be executed is counted
as unverified, never as verified.

### G21 Call sites and calling conventions (P0)

**Why.** Both reference tools print `r = f(a, b);`. Donkey prints
`sub_401000();`, with no arguments and no result.

**Donkey today.** On x86-64 under System V (ELF and Mach-O) and Win64 (PE), `lift_call` in
`src/ir/lift.cpp` resolves a direct call to a same-image callee when that callee lifts Complete, with its
own calls resolved the same way (G21-T2: call summaries computed bottom-up and kept in a per-image
`CallSummaryCache`; at most 8 levels, the evaluator's call depth; a recursive callee stays
unresolved), returns an integer and reads no stack-passed argument beyond the integer stack slots
the call passes (`known_callee`, T1 to T3 partial): the call carries the callee's System V (Win64 for a PE image: rcx, rdx, r8, r9)
arguments and result, `check_call_clobbers` refuses a read
of a register the callee may have changed, and the caller can be Complete. A callee's stack
arguments (G21-T3) are passed too when every slot it reads is provable (integer arguments only;
floating-point and structure arguments stay unresolved). Every other call, and
every AArch64 call (`src/ir/lift_aarch64.cpp`), keeps only its target and marks the function
Partial ("outgoing call arguments and return values follow no modelled ABI"). On the fixed list of
1,986 functions, 1,497 carried that note at `665c9e4` ([`AUDIT.md`](AUDIT.md)), 1,491 before the call summaries
and 1,489 after them: most callees that make a call also call an import or call through a register, so
they stay Partial and so do their callers. Baseline: 1,009 of the
1,893 functions of the first sample carried it.

**Tasks.**

- **T0.** Task-level plan, including the IR change (a call with explicit
  argument and result operands) and its verifier rules.
- **T1 [oracle].** The clobber model. After a call the caller-saved registers
  are undefined and the callee-saved ones are preserved (System V x86-64 and
  AAPCS64 first, Windows x64 next). The interpreter calls the real callee in
  the differential harness.
- **T2 [oracle].** Arguments and results from a known prototype: the callee's
  recovered signature inside the image, DWARF or PDB, an applied type (G05)
  or a type library (G22). Integer and pointer arguments in registers first.
- **T3.** Stack arguments, structures by value and through a hidden pointer,
  floating-point arguments (after G01).
- **T4.** Variadic calls. Count arguments only from a constant format string;
  otherwise the call is Partial.
- **T5.** A call to a no-return function ends the block (needs G24-T3).
- **T6.** Indirect calls: function pointers, vtable slots (the G10-T3
  call-site work), import stubs.
- **T7 [oracle].** Calls of C library imports: an executable model of each C
  function whose result ISO C fully defines, checked against the host's C
  library, so a caller of the function can be executed and compared with its
  compiled code. Plan and result below.
- **T8 [oracle].** The stack-protector canary on x86-64: `fs:0x28` is read as a fixed value that the function
  does not write, so a canary function can be executed and compared. Plan below.

**Done when.** No R1 function is Partial only because it calls, and the
corpus has call-heavy functions verified by execution.

**Pitfalls.** An argument count taken from register liveness is an inference.
Label it as one (`signature_inferred`) and never print it as certain. A wrong
prototype must fail the oracle, not print plausible code.

#### G21 call census on R1 (2026-11-21)

Before more G21 work, the R1 measurement counts why each call stays without arguments and a result.
`lift_call` and the AArch64 lifter record every such call on the lifted function
(`IrFunction::unresolved_calls`, with the kind of its target), `decompile --json` lists them, and
`donkey-r1 measure` counts them over R1. The table is in `docs/SUPPORT_MATRIX.md` ("Call census").

On the unstripped R1 builds at `c655bdf`, 3,044 Partial functions have an unresolved call as their only
specific reason:

- 2,471 are AArch64: 1,603 call only same-image functions, 781 also call imports, 87 call only imports.
  No AArch64 call was resolved then, whatever its callee (G21-T1/T2 for AAPCS64, below, resolves them).
- 491 are x86-64 functions whose only blocker is a same-image callee that did not resolve.
- 36 call only through a register, 20 through a register and a same-image callee.
- 15 call only an unresolved import, and 11 an import and a same-image callee.

Counted again with the notes an unresolved call causes counted as its own (a tail call's note, and the
clobber check's read of a register after a call that does not define it; G21-T1/T2 for AAPCS64), the same
bytes have 4,452 such functions: 2,471 AArch64 and 1,981 x86-64 (1,566 of them call only same-image
callees). With AArch64 calls resolved, 4,310: 2,330 AArch64 and 1,980 x86-64. With the AArch64 builds given
their sysroot (their no-return imports then bind) and the C library models on AArch64, 4,780: 2,800 AArch64 and
1,980 x86-64 (G21-T7 for AAPCS64, below). With no-return calls resolved (G21-T5, below), 4,727: 2,751 AArch64 and
1,976 x86-64.

Order this sets for G21:

1. AArch64 calls: T1 and T2 for AAPCS64. The call summaries of `src/ir/lift.cpp`, with x0-x7 arguments, an
   x0 result, the AAPCS64 clobber set, and the same oracle. This is the largest group.
2. The C library models of T7 for AArch64. `memset`, `memcpy` and `strlen` are the imports these functions
   call most. `__stack_chk_fail` comes before them all (472 functions). It is already a no-return import
   (G24-T3, `src/analysis/no_return.cpp`), so its block ends, but the call still keeps its caller Partial.
   A call that does not return has no result and nothing after it, so it needs no model: that is G21-T5.
3. The x86-64 same-image cascade (491): each such callee's own first reason, which the census of the callee
   gives, decides it.

#### G21 cascade attribution on R1 (2026-12-07)

`decompile --json` now lists the `target` of each unresolved call, so a caller that is Partial because its callee is can
be followed to the callee's own reason. Over the unstripped x86-64 R1 builds (AArch64 calls are not classified by target),
there are 31,460 unresolved `same_image` calls. The callee's own first reason is:

| Calls | The callee's first reason |
|---|---|
| 26,402 | its own outgoing call (the cascade) |
| 3,412 | a jump that leaves the function, treated as a tail call |
| 682 | the returned register is not determined by the definitions that reach the return |
| 239 | floating-point results assume the MXCSR rounding mode |
| 194 | the callee is Complete but its summary was rejected (stack argument, frame check, parameter order, depth) |

Following each cascade to the calls it ends in (a callee with several roots is split evenly), the roots of the 31,460 are
mostly: indirect calls (11,429), a cycle, that is recursion (6,111), calls of imports (5,473), then single causes of at most
2,386 (an undetermined return register). Indirect calls and recursion cannot be resolved without more information, so imports
are the lever this measurement finds. The imports at the end of the most cascades are `strcmp` (975), `memcmp` (456), `fileno`
(436), `isatty` (436), `_setjmp` (424), `getenv` (341), `localeconv` (298), `fputs` (212), `__longjmp_chk` (207),
`snprintf` (182) and `strncmp` (151).

`strcmp`, `memcmp` and `strncmp` have only a sign-only model (G21-T7, 2026-12-07): ISO C gives only the sign of their
result, and C libraries return different values, so the model returns -1, 0 or 1 and a caller is Complete only where a
bit-level taint check over the IR shows the result reaches nothing but a test of eax against zero (copies and `sete al`
are followed). Measured on R1: 2,505 to 2,531 Complete (x86-64 1,323 to 1,349), against an upper bound of +151: the compiler
often uses `cmp $1, %eax; sbb` or spills the result to the stack at -O0, which the check does not follow, so those callers
stay Partial.

**Upper bounds per blocker (2026-12-07).** How many more x86-64 functions could be Complete if one class of blocker were
resolved, counted over the unstripped R1 builds (8,406 functions, 1,323 Complete). A function counts when every note it
carries is one of the call-related ones (the call note, the clobber read, the undetermined return register after a call,
the inferred-signature and debug-name notes, the stack-protector assumption, and the generic notes every x86-64 lift
carries: "x86-64 subset; locals are not recovered" and the resolved-tail-call notes), and every unresolved call it makes is of the
resolved class or goes to a callee that would then be Complete (a fixpoint). These are upper bounds: nothing here is lifted
or executed, so a function may still fail the oracle.

| If this were resolved | Functions that could become Complete |
|---|---|
| `strcmp`, `memcmp` and `strncmp` calls | +151 |
| those and `fileno`, `isatty`, `getenv`, `localeconv`, `fputs`, `snprintf`, `strpbrk`, `floor` | +163 |
| every import call | +259 |
| direct self-recursion | +136 |
| tail calls | +117 |
| indirect calls | +666 |
| every one of these | +1,315 (1,323 to 2,638) |

Reading it: no single class is large; the three C library comparison functions are worth +151 (1.8 points of 8,406),
all imports +259. Indirect calls are the largest class (+666) but cannot be resolved by a model: the target is data. The
first count of this section (2026-12-07, earlier the same day) said only 5 functions were Partial because of those three
calls; that count left the debug-name and return-register notes out of its filter and was wrong, which this table corrects.
The order this gives for G21: the sign-only comparison models (+151 is an optimistic bound, not the sound model's gain: callers that use the comparison result beyond its sign stay Partial; measured later, it was +26), direct
self-recursion (+136, the function's own inferred signature), then tail calls (+117); indirect calls need a design of their own (G21-T6's task-level plan, below).

#### G21-T0 task-level plan (written 2026-11-14, before any G21 code)

Checked against: `src/ir/lift.cpp` (`lift_call`, the Call handling that marks the function Partial
with "outgoing call arguments and return values follow no modelled ABI"), `src/ir/eval.cpp` (the
`IrOp::Call` case, which fails with "calls are not interpreted"), `src/ir/ir.cpp` (verifier and
printer), `src/ir/abi.cpp` (ABI register tables), and `tests/unit/decompiler_corpus_test.cpp`
(the oracle; `tests/corpus/corpus.c` holds 3 files today).

**IR change.** `IrStatement` gains `std::vector<IrOperand> call_arguments` (in ABI order) and
`IrOperand call_result` (a register, or `None` when the callee's return is not used). A `Call`
keeps `a` as the target. The statement's `signature_inferred` flag (new bool) is set when the
argument count comes from the callee's inferred parameters rather than from a debug or type
source. Every printed call names the inference when it is one.

**Lifter (x86-64 SysV first).** `lift_call` resolves a direct target T to a function of the same
image in the CFG (a jump-stub or import is not resolved). It lifts T once with calls to other
functions not resolved (depth 1; the callee's own calls stay Partial), reads T's inferred
`parameters` (ABI register names) and its return width and return register, and emits the call
with those operands. Calls with an unresolved target keep today's form and stay Partial.

**Clobber model (T1).** After any call, caller-saved registers (rax, rcx, rdx, rsi, rdi, r8-r11,
xmm0-15) are unknown. Callee-saved (rbx, rbp, rsp, r12-r15) are preserved. A later read of an
unknown register marks the function Partial, not Complete. Windows x64 is a second table (T1
second step).

**Verifier rules.** Every argument operand has a width matching its ABI register; `call_result`
is a register that the clobber model defines; a call with arguments but no resolved signature is
rejected (`ir.call_signature`). A call's arguments are reads: the verifier checks that they are
defined on every path (an undefined argument marks the function Partial, it does not fail).

**Interpreter (the oracle's part).** `eval.cpp`'s Call case evaluates the callee's IR recursively
with the arguments, up to a depth of 8, and returns its result; a depth or an unresolved callee
fails with `ir.eval_call` as today. This is what lets the differential harness execute a caller.

**Printer.** `r = f(a, b);` when a result is used, `f(a, b);` otherwise, with the callee's name
from the function table. A `signature_inferred` call prints a trailing comment
`/* arguments inferred from callee */`.

**Corpus (T2 oracle).** At least six call-heavy functions added to `tests/corpus/corpus.c`:
arguments of 0 to 6 integer or pointer values, a result used and unused, a call inside a loop,
a call chain of depth 2, a recursive call (must stay Partial), and a call through a function
pointer (must stay Partial). The oracle compiles them at -O0 and -O2 on x86-64. A corpus function
is Complete only when the interpreter's result equals the compiled code's on every input.

**Tests (names to add).**
- `Ir.CallCarriesItsArgumentsFromTheCalleeSignature` (unit, from bytes: a caller of a two-argument
  callee in the same image)
- `Ir.CallToAnUnresolvedTargetStaysPartial` (unit)
- `Ir.CallerSavedRegistersAreUnknownAfterACall` (unit: a read of rax after a call is Partial)
- `Ir.VerifierRejectsACallWithoutASignature` (unit, hand-built IR)
- `DecompilerCorpus.CallHeavyFunctionsAgreeWithTheCompiledCode` (oracle, -O0 and -O2)
- `cli.decompile_prints_call_arguments` (CLI, a committed fixture with a two-argument call)

**Done when.** (1) the six corpus functions verify (Complete: executed and equal) at -O0 and -O2;
(2) every existing corpus result still agrees with the compiled code; (3) the CLI test prints a
call with arguments; (4) the count of sampled functions carrying "outgoing call arguments and
return values follow no modelled ABI" is measured before and after with `tools/audit`, both in
the PR. A function that still calls an unknown or recursive callee is Partial, and that is
reported as such.

**Pitfalls.** An argument count from register use is an inference: label it, never print it as
certain (`signature_inferred`). A wrong signature must fail the oracle, not print plausible code:
the oracle must run each call-heavy function with several inputs. The clobber model must not let
a value that a call changed be printed as the old one. Do not widen the subset by guessing at
callee-saved registers. Mutual recursion stops at depth 1 in the lifter, so the cost is bounded.

#### G21-T1/T2 for AAPCS64: AArch64 calls (written 2026-11-21, before the code)

**Measured first.** The census (above) puts 2,471 AArch64 functions Partial only because of calls. That
count misses the functions whose second note, "the returned register is not determined by the definitions
that reach the return; x0 is assumed", comes from the call. An unresolved call defines no x0, so a function
that returns what it calls has both notes. 1,965 AArch64 functions of the unstripped builds have exactly
those two reasons. Neither count says how many can become Complete: a call resolves only when its callee
is Complete. An estimate over five of the six AArch64 builds puts a ceiling on that. It took the CLI's JSON
and `objdump`'s `bl` targets and ran a fixpoint over the call graph, with the callee Complete and at most
eight levels below the caller. Callers left with no other reason:

| Calls that resolve | AArch64 functions that become Complete (ceiling) |
|---|---|
| same-image only | 222 |
| same-image, the ten C library models, and the no-return calls | 351 |
| as above, and functions without a returned value (`void`) | 435 |

The rest stay Partial because a callee is Partial for a reason of its own. Same-image calls come first: the
C library models and no-return calls reuse their machinery (G21-T7 and G21-T5 for AArch64, next).

**What changes.**

1. *Call summaries for AArch64* (`src/ir/lift.cpp`). `known_callee` accepts AArch64 images.
   `compute_summary` takes the AAPCS64 integer argument order (`x0`-`x7`, a parameter read as `w<n>` or
   `x<n>`) where it takes System V's on x86-64. A callee with a floating-point parameter or result stays
   unresolved, as on x86-64. `reads_incoming_stack_argument` is given the stack pointer and the offset of
   the first stack argument of each architecture: `rsp + 8` on x86-64, `sp + 0` on AArch64 (no return
   address on the stack).
2. *Lifter* (`src/ir/lift_aarch64.cpp`). A `bl` to a function whose summary resolves becomes a call with
   the callee's arguments, its result in all of `x0`, `signature_inferred` and the callee's write set,
   through the same `resolve_call_statement` (it takes the result register). A `b` to such a function (a
   tail call) is a call followed by a return of `x0`, as on x86-64. Every other call is unchanged.
3. *Clobber check for AAPCS64.* `check_call_clobbers` runs on AArch64 with the AAPCS64 caller-saved set:
   `x0`-`x18`, `x30` and `v0`-`v7`, `v16`-`v31`. A resolved call clobbers the caller-saved registers its
   callee writes, and always `x30`, which `bl` writes with the return address. An unresolved call clobbers
   all of them. NZCV is already unknown after a call (`flags_exact`).
4. *Frame check (new, both architectures).* Until now a summary has trusted the callee to keep the
   registers the ABI says it keeps. A summary is only sound when the callee's own code shows it:
   - every callee-saved register it writes is back to its entry value at every return (`x19`-`x29`, and
     `v8`-`v15` for their low 64 bits, on AArch64; `rbx`, `rbp`, `r12`-`r15` on x86-64 System V);
   - the stack pointer is back to its entry value;
   - on AArch64, `x30` is back to its entry value, because `ret` jumps to it;
   - on x86-64, no store writes the return address at entry `rsp`.

   The check is a forward dataflow over the callee's IR without passes. Each register holds its entry
   value, an entry stack address plus a known offset, or unknown. Each stack slot stored at a known offset
   holds the value stored. It is joined at block starts and iterated to a fixpoint. A store at an unknown
   stack offset forgets every slot. A store through a pointer that is not stack-derived is assumed not to
   write the callee's own save area below the entry stack pointer, which only a write through a dangling
   or overflowing pointer could do. This assumption is the check's one premise, and it is written in the
   code. A callee that fails is unresolved, and so are its callers' calls to it.

   The same check of `x30` applies to every AArch64 function's own returns: a function whose returns do
   not all see the entry `x30` is Partial. A function that calls must save and restore it, and only
   resolved calls let such a function be Complete at all.
5. *Interpreter* (`src/ir/eval.cpp`). A nested call on AArch64 runs the callee with the caller's `sp`
   (a `bl` pushes nothing), not `rsp - 8`.

**Oracle.** The call-heavy corpus functions (`c_call_*`) run on AArch64 hosts and under `qemu-aarch64`
(GCC 13.3, cross-compiled). On AArch64, the corpus test then expects them Complete and verified where the
callee chain lifts, as it does for System V. CI runs it natively on the `ubuntu-24.04-arm` and `macos-15`
runners.

**Tests (names to add).**
- `Ir.AnAArch64CallToACompleteCalleeCarriesItsArguments`: from bytes, a `bl` to a two-argument callee.
- `Ir.AnAArch64TailCallToACompleteCalleeReturnsItsResult`.
- `Ir.AnAArch64CallClobbersX30`: a read of `x30` after a resolved call is Partial.
- `Ir.ACalleeThatDoesNotRestoreACalleeSavedRegisterStaysUnresolved`: on x86-64 and on AArch64.
- `Ir.ACalleeThatLeavesTheStackUnbalancedStaysUnresolved`.
- `Ir.AnAArch64FunctionThatReturnsWithAnotherX30IsPartial`.
- `IrEval.AnAArch64NestedCallRunsOnTheCallersStack`.
- `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`: with the AArch64 expectation for
  `c_call_nested`.

**Done when.**
- The tests pass.
- Every corpus result that is Complete agrees with the compiled code on x86-64 and under `qemu-aarch64`.
- R1 is measured before and after, and the AArch64 rise is in the PR. The R1 ratchet passes. The only
  allowed exception is an x86-64 drop that the frame check explains, where the baseline is re-recorded and
  the functions named.

**Pitfalls.**
- `bl` writes `x30` whatever the callee does.
- `w<n>` writes zero the upper half of `x<n>`.
- A veneer or PLT stub between caller and callee uses `x16` and `x17`. It is not a function that lifts
  Complete, so the call stays unresolved.
- The upper 64 bits of `v8`-`v15` are caller-saved. A 128-bit read of them after a call is not lifted
  today (SIMD is Unsupported), and must be treated as clobbered once it is.

**Result (2026-11-21).**
- R1, unstripped: AArch64 rises from 839 to 1,086 of 7,450 Complete. In total that is 2,108 to 2,355 of
  15,856, against a same-image ceiling of 222 estimated before the code; tail calls to a resolved callee count
  too. x86-64 is unchanged at 1,269 of 8,406: the frame check refuses no x86-64 callee that resolved before.
  It is precise by byte. `sqlite3Atoi64` at -O2 keeps bytes 1-3 of its caller's `rbp` through
  `sete bpl; and ecx, ebp`, but only byte 0 reaches its result, so a refusal of every read of a caller's
  register would have cost `sqlite3DecOrHexToI64`, which tail-calls it
  (`Ir.TheFrameCheckFollowsTheCallersBytesThroughAMergedWrite`).
- The corpus under `qemu-aarch64` (GCC 13.3, 77 functions) goes from 58/56/51 to 65/62/57 Complete and
  verified at -O0, -O2 and -O3. Every `c_call_*` function is verified at every level, and the
  corpus test now asserts it.
- The check reads `xor r, r`, `sub r, r` and `sbb r, r` as reading nothing of `r`. Without the `sbb` case,
  two x86-64 callees of R1 at -O2 were refused, one in Lua and one in static musl Lua.

#### G21-T1 native callee oracle (done 2026-12-12)

**Measured first.** The T1 oracle compared a caller by interpreting its callee's lifted IR. A wrong
call summary (the registers a call is said to write) could not be seen that way: the interpretation
wrote what the callee IR wrote, whatever the summary said. The summary is what `check_call_clobbers`
uses, so it needs its own ground truth, the compiled callee.

**What changed.** `tests/corpus/call_probe.S` adds `donkey_call_probe`, a small assembly routine for
the three conventions the corpus runs on (System V x86-64, Windows x64, AAPCS64). It calls a
compiled function with integer arguments in the ABI's registers and stack slots, and records every
integer register before and after the call (`CallProbeOutput`). `DecompilerCorpus.
TheNativeCallProbeSeesTheRealCallee` checks the probe itself against the exported `c_add3` and
`c_many_args` (the arguments reach their ABI registers, the arguments past the register count reach
the stack, the ABI's registers hold, `rax` changes). `DecompilerCorpus.
CalleeClobbersMatchTheLiftedSummary` checks the resolved calls of every `c_call_*` corpus function
at every corpus level, except calls of a modelled library function, calls without a constant target or an analysed callee, and calls with more than ten arguments, and it leaves `x18` and `x30` out of the AArch64 register comparison: it lifts the caller, takes the summary from the call statement
(`call_writes`), calls the real callee at the call's address through the probe with 16 argument
vectors, and compares.

**What it checks, exactly.** For each captured register:
- a caller-saved register the summary names must change on at least one vector. This is an
  unconditional clobber over the corpus vectors: a register written only on a path no vector takes
  is not detected;
- a register the summary does not name must be preserved on every vector;
- a callee-saved register must be preserved whatever the summary says.
The lifted callee is also run on the same arguments, and its result must equal the real callee's,
masked to the inferred return width. Argument vectors are full 64-bit values even for a narrower
parameter (the ABI leaves the upper bits unspecified), so a callee that writes an argument register
back through a narrower register is seen to change it.

The test proves it can fail: for a checked call it adds a register the real callee never changed to
the summary and expects a mismatch, then removes a register it did change and expects another. Both
mutations must be reported, or the test fails.

**Measured.** Linux x86-64 (WSL, GCC 15.2): both tests pass, 65 resolved calls checked across the
corpus libraries. Windows x64 (MinGW-w64 GCC): the probe test passes and the summary test is
skipped, because Win64 call summaries are not modelled yet (the Win64 ABI table is another change).
AArch64: the probe assembles with the cross GCC and runs under `qemu-aarch64` in a small C harness
(register arguments, a ninth stack argument, and a callee that clobbers `x9`/`x10` are all seen); the
full unit test was not run on AArch64 here (no AArch64 C++ cross compiler on this host), and CI runs
it on the AArch64 runners.

**What remains Partial.** The probe captures integer registers only (the integer subset; SIMD
registers are not compared, and `x30` is not, since every `bl` writes it). The clobber check is
unconditional: a named register written only on a path the 16 argument vectors do not take is not
detected (the preservation direction is not affected: a register that never changes is reported
whether the write is conditional or not). A write of a value equal to the register's old value is
unobservable from outside. The probe keeps its own pointers in callee-saved registers, so it
assumes the callee follows the ABI for them; only callees that pass the frame check are probed.

#### G21-T3 Integer stack arguments (done 2026-12-09)

**Measured first.** The G21 cascade attribution (2026-12-07, above) counts 194 calls whose callee is
Complete but whose summary was rejected, for a stack argument, the frame check, the parameter order
or the depth together; it does not split them. R1 is not re-measured for this task: this host is
Windows, where the R1 builds are not available (tools/r1 fetches and builds Linux binaries). The
effect can only raise the Complete count: it resolves calls that stayed unresolved.

**What changes.**

1. *The callee's stack arguments* (`src/ir/lift.cpp`, `incoming_stack_parameters`, formerly
   `reads_incoming_stack_argument`). The dataflow over the callee's raw IR still maps every register
   that holds a stack address to its offset from the entry stack pointer, and still refuses an
   indexed access, a stack address stored or passed to a call, an address the tracking cannot
   follow, and a read that straddles the return-address boundary. Instead of refusing every read at
   or above the first argument (entry rsp + 8 on x86-64; entry sp on AArch64), it records them and
   returns one parameter per 8-byte slot from the first up to the highest one read, refusing a gap
   and a read that spans two slots. A callee that writes a slot without reading it takes no
   parameter for it.
2. *The call* (`apply_known_callee`). Each stack parameter becomes a read of the caller's own slot:
   `[rsp + offset - 8]` for a call (the call pushes the return address below the argument area),
   `[rsp + offset]` for a tail jump (the return address is already on the stack), `[sp + offset]` on
   AArch64. The verifier accepts a memory call argument only as a stack-pointer-addressed slot with
   no index, 1 to 8 bytes wide.
3. *The interpreter* (`src/ir/eval.cpp`). A nested call already places arguments past the register
   indices on the callee's stack argument area; a tail call now starts the callee on the caller's sp
   (it pushes no return address), so the callee reads the slot the caller read.
4. *A push of stack-relative memory* (`src/ir/lift.cpp`, `lift_push`). A push lowers to a stack
   pointer decrement and then a store, so a source addressed through the stack pointer was read
   at the decremented value, one slot too low. GCC 13.3 passes the two stack arguments of
   `c_call_stack` that way at -O2 and -O3 (`pushq 16(%rsp)` twice; `pushq 40(%rsp)` twice after
   the canary frame), so the callee read the return address as its seventh argument: the IR
   returned `0x616bb0001` against `0x1` at vector 0, where every argument of the caller is 0
   (7 x the interpreter's return-address marker, plus 1). The source is now read into a
   temporary before the decrement (`Ir.APushOfStackRelativeMemoryReadsItBeforeThePush`).

**Not passed.** Floating-point arguments (they depend on G01) and structures by value (or through a
hidden pointer): a callee with a floating-point parameter is refused by the parameter-order check,
and a stack argument wider than 8 bytes, or one whose address is taken, stays unresolved.

**Tests.** `Ir.CallerOfAFunctionThatReadsAStackArgumentPassesIt`,
`Ir.AStackArgumentKeepsTheWidthTheCalleeReads`,
`Ir.AStackArgumentThroughTheFramePointerIsPassed`,
`Ir.ACalleeWithAGapInItsStackArgumentsStaysUnresolved`,
`Ir.ACalleeThatTruncatesAStackAddressStaysUnresolved`,
`Ir.VerifierAcceptsAStackSlotArgumentAndRejectsAnotherMemoryArgument`,
`Ir.AnOptimisedSysVCallPassesItsStackArguments` (the -O2 System V shape read from a `sysv_abi`
build: the caller stores at `[rsp]`/`[rsp+8]`, the callee reads `[entry+8]`/`[entry+16]`),
`Ir.APushOfStackRelativeMemoryReadsItBeforeThePush`,
`Ir.AnX86CallPassesItsStackArgumentToTheCallee`,
`Ir.AnX86TailCallPassesItsStackArgumentToTheCallee`,
`Ir.AnAArch64CallPassesItsStackArguments`;
`cli.decompile_stack_argument_caller_passes_it` (fixture `tests/fixtures/calls/stack_argument-x86_64`)
and `cli.decompile_lea_stack_argument_caller_is_partial` (the lea case stays unresolved);
`DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode` with `c_call_stack` in `corpus.c`.

**Result (this host: Windows x86-64, MinGW).** Every test above passes. `c_call_stack` runs Partial
here because the host is Win64, where calls with arguments are not resolved; its Complete check is
for the Linux System V CI runs. R1 was not measured on this host, so no gain is counted here.
(With G21-T2 for Win64, below, `c_call_stack` and every other `c_call_*` function are Complete and
verified on this host too.)

#### G21-T2 for Win64: Microsoft x64 calls (done 2026-12-11)

**Measured first.** On Windows x86-64 the corpus is PE and runs under the Microsoft x64 convention
(`host_convention()` is Win64), but a call with arguments never resolved: the call summary checked
System V's rdi, rsi, rdx, rcx, r8, r9 order, and the first stack argument was placed at entry
rsp + 8. Before this task every `c_call_*` function was Partial at -O0, and every one whose callee
was not inlined was Partial at -O2 and above, and `docs/SUPPORT_MATRIX.md` said that Win64 (PE)
calls with arguments stay Partial.

**What changes.**

1. *The argument order* (`src/ir/lift.cpp`, `compute_summary`). Under Win64 the integer arguments
   are rcx, rdx, r8 and r9, in order, and the image format selects the convention: a PE x86-64
   image, not ELF, Mach-O or raw. A floating-point parameter is refused as on the other
   conventions (G01): it takes xmm<i> by argument position, and the call does not pass it.
2. *The stack arguments* (`compute_summary`). The first Win64 stack argument is at entry rsp + 40:
   the return address (8) and the 32-byte shadow space the caller allocates. `incoming_stack_parameters`
   and `apply_known_callee` are otherwise unchanged, so a call reads the caller's slot at
   rsp + 32 for the first stack argument, and a tail jump reads rsp + 40 (no return address).
3. *The frame check* (`src/ir/frame_check.cpp`). Its ABI is selected by architecture and format.
   Under Win64 the callee-saved set is rbx, rbp, rdi, rsi and r12-r15, the argument registers are
   rcx, rdx, r8 and r9, and the result is rax. A Win64 callee must restore rdi and rsi, which
   System V does not require.
4. *The clobber set* (`check_call_clobbers`). Win64's caller-saved set is rax, rcx, rdx, r8-r11 and
   xmm0-xmm5; xmm6-xmm15 are nonvolatile but stay in the set because the frame check follows only
   their low 64 bits. rdi and rsi are not in it: a resolved callee restores them (the frame check
   proves it), so a caller may read them after the call.
5. *The signature model* (`src/ir/abi.cpp`). The Win64 model lists the four integer registers and
   xmm0-xmm3 as separate families, as System V does: a callee that reads both rcx and xmm0 has two
   unprovable parameters, not one.

**Not done.** Floating-point arguments and results stay unresolved (G01): a callee that reads
xmm0-xmm3 or returns in xmm0 keeps its caller Partial, with no wrong register claimed.
Structures by value, varargs beyond a printf format, and indirect calls are G21's other tasks.

**Tests.** `Ir.Win64CallCarriesFourRegisterArguments`,
`Ir.Win64CallPassesStackArgumentsAfterTheShadowSpace`,
`Ir.Win64TailCallPassesStackArgumentsAfterTheShadowSpace`,
`Ir.Win64SignatureNamesFloatingPointArgumentsInXmmOrder`,
`Ir.Win64CalleeWithFloatingPointArgumentsStaysUnresolved`,
`Ir.Win64CalleeReturningInXmm0StaysUnresolved`,
`Ir.Win64CalleeThatClobbersAnArgumentRegisterBeforeReadingItStaysUnresolved`,
`Ir.Win64KeepsRdiAcrossAResolvedCall`; the Win64 assertion in
`DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`.

**Result (this host: Windows x86-64, MinGW-w64 GCC 16.2).** All eight tests pass. The corpus's
`c_call_*` functions go from Partial to Complete and verified at -O0, -O2, -O3 and -O3 with
x86-64-v2 (48 vectors each): Complete rises from 72 to 80 of 86 at -O0, 65 to 74 at -O2, 60 to 69
at -O3 and 61 to 70 at -O3-x86-64-v2. Two C library callers (`c_lib_count_words`,
`c_lib_memmove_shift`) also become Complete at -O2 and above, because rdi and rsi survive a modelled
call under Win64. No Complete result disagrees with the compiled code. R1 was not measured on this
host (the R1 builds are Linux binaries).

#### G21-T4 Variadic calls (plan written 2026-12-08, before the code)

**What a variadic call needs.** G22-T4 gives a call through an import stub the fixed parameters of
its library prototype, and stops there: a variadic callee reads more arguments than its prototype
names, so the call printed only the fixed part and stayed Partial. T4 reads the count when the
caller gives it: the format string, the prototype's last fixed parameter, is constant in the block,
and its conversions say how many arguments follow and of what class.

**What is read.** The printf family (`printf`, `fprintf`, `sprintf`, `snprintf`, `dprintf`,
`asprintf`, `syslog`, `err`, `errx`, `warn`, `warnx` and the glibc `__*_chk` fortified forms) and
the scanf family (`scanf`, `fscanf`, `sscanf` and the glibc `__isoc99_*` and `__scanf_chk` forms),
by the import name of the call target: another variadic function (`open`, `execl`) has no format,
so nothing is read from it. The wide-character variants (`wscanf`) are not read: their format is a
wide string, which a byte reader would misread. The format address comes from the last write of
the format register in the block, followed backwards through a move, a `lea` of a constant address
and an add or subtract of a constant; a load, a call or a value from another block is not followed.
The bytes are read from the loaded file (`LiftOptions::file_bytes`; the CLI, the JSON-RPC server and
the desktop app pass them), up to the first NUL and 256 bytes. The printf reader
(`src/ir/format_string.cpp`) reads each conversion: `%%` and `%m` read no argument, `*` width and
precision read an int each, `%d` and its family read 4 bytes (8 with `l`, `ll`, `j`, `z`, `t` or
`q`), `%s`, `%p` and `%n` read a pointer and `%c` an int, and `%f` and its family a double. The
scanf reader reads the same grammar differently, as the C standard defines it: every conversion
stores through a pointer, so every argument is 8 bytes wide whatever the length modifier (`%hhd`
is a `signed char *`, `%lf` a `double *`), a field width is a maximum and never an argument, `%*`
suppresses the store and reads no argument, and `%[` reads a scanset up to its closing `]` (a `]`
first is part of the set). A positional argument (`%1$d`) stops either read with a reason, as does
a printf long double (`%Lf`, not passed in a register) and an unknown conversion.

**What is passed.** The arguments after the fixed parameters go to the next System V integer
registers (`rsi` after printf's `rdi`; `rcx` and `r8` after snprintf's `rdx`), each as wide as its
conversion. The call prints them after the fixed part, for example
`rax = printf(rdi, (u32)rsi, (u32)rdx); /* prototype from musl-libc 1.2.4 */`.

**What stays Partial, with a note.** The caller of an import is never Complete (G22-T4: the import
is not executed), so this moves no Complete count. A conversion that reads a double is not passed
(G01: no floating-point argument), an argument past the sixth integer register is on the stack
(G21-T3), a format that is not a constant or not in the image, and a format the reader stops in,
each keep the arguments before it and add a note.

**Tests.** `FormatString.*` (the reader alone: printf widths, pointers, `*`, `%%`, `%m`, floating
point, long double, positional, unknown, truncated; scanf pointers whatever the length modifier,
`%*` suppression, widths that read nothing, scansets with a leading `]`, the `m` allocation
modifier, `%%`, positional, unknown, unterminated scanset). `Ir.Variadic*` in
`tests/unit/library_call_test.cpp` (from bytes: the format at `rdi` and at `rdx`, the integer
widths, a non-constant format, a call between the load and the call, a floating-point conversion,
a seventh argument, a non-format variadic function, an unmodelled conversion; for scanf: the
pointer widths, `%*` reading no argument, `fscanf`'s format at `rsi` and its first argument in
`rdx`, an unmodelled conversion, a non-constant format).

**Not done.** Floating-point variadic arguments (G01), stack arguments beyond the integer slots (G21-T3), a format that
reaches the call from another block or from memory, the wide-character format families, AArch64
variadic arguments past the fixed ones, and the Win64 prototype path.

#### G21-T5 Calls that do not return (written and done 2026-11-22)

**Measured first.** On R1 (unstripped, with the AArch64 sysroot and the C library models on AArch64), 149
Partial functions have only no-return imports among their unresolved calls: 75 AArch64, 74 x86-64. 125 of them
call only `__stack_chk_fail`, 20 only `__assert_fail`, 3 only `exit`, 1 only `abort`. 126 of the 149 call only
functions with no argument. `__stack_chk_fail` is called by 864 of the 4,780 functions that are Partial only
because of calls. Those that call other unresolved functions as well gain only when those resolve too, or when
their callees become Complete through this task.

**Why a no-return call needs no model.** Nothing after the call runs, so its result and the registers and
memory it changes never reach a return of the caller. The block already ends at the call (G24-T3). The
interpreter stops the path there (`ir.eval_no_return`), so the path is never compared. Only the call's
arguments remain, and they matter only to the printed call. A call printed without the arguments it is
passed would be wrong output.

**What changes.**

1. *Prototypes.* A fixed table of the no-return imports with known C prototypes:
   - no arguments: `abort`, `__stack_chk_fail`, `__chk_fail`, `__cxa_rethrow`, `__cxa_bad_cast`,
     `__cxa_bad_typeid`, `std::terminate` (`_ZSt9terminatev`);
   - `int`: `exit`, `_exit`, `_Exit`, `quick_exit`;
   - `__assert_fail(const char *, const char *, unsigned int, const char *)`;
   - `__fortify_fail(const char *)`.

   Variadic `err` and `errx`, `longjmp` (a `jmp_buf`), `__cxa_throw` and `_Unwind_Resume` stay as they are.
   So does a function of the image propagated from a no-return import, whose arguments are not known.
2. *Lifters* (x86-64 `lift_call` and tail calls, AArch64 `bl` and `b`). A call of an import stub or slot that
   the analysis marks no-return (`AnalysisResult::no_return`, the G24-T3 load-scope binding) is checked
   against the table by the import's name.
   - With a prototype, the call carries the prototype's argument registers (System V, Win64 or AAPCS64, an
     `int` in the low 32 bits) and no result.
   - `signature_source` names the table (`no-return prototype`).
   - It is not an unresolved call: it is left out of the census and adds no Partial note.
   - Every other call is unchanged.
3. *Verifier.* A call with `signature_source` and `no_return` may carry arguments and no result.
4. *Census.* `donkey-r1 measure` counts such calls nowhere. They are resolved.
5. *Printing.* A call with arguments notes where its prototype comes from. `abort();` prints as it is.

**Soundness.** Complete still means that every path that returns was run and compared. A path through a
no-return call ends at the call and is not compared. The function's other paths are compared as before. A
function whose every path ends at such a call already gets the note "no path returns", which keeps it Partial.
The binding is G24-T3's: the import must be shown to bind to the runtime library in the load scope, and a
program that defines `exit` itself does not get the mark.

**Tests (names to add).**
- `Ir.ACallOfStackChkFailEndsThePathAndLeavesTheCallerComplete`: x86-64 and AArch64, from bytes, with the
  no-return binding injected. The function is Complete and the call has no arguments.
- `Ir.ACallOfExitCarriesItsStatus`: `exit` gets `edi` or `w0`.
- `Ir.ANoReturnCallWithoutAPrototypeStaysPartial`: `longjmp`.
- `Ir.AFunctionThatOnlyReachesNoReturnCallsStaysPartial`.

**Done when.** The tests pass, R1 is measured before and after with the gain in the PR, and the ratchet passes.

**Result.** R1, unstripped: Complete rises from 2,399 to 2,455 of 15,856. AArch64 goes from 1,130 to 1,182, and
x86-64 from 1,269 to 1,273: most x86-64 callers of `__stack_chk_fail` read the canary through `fs` and stay
Partial for that reason. There is no InvalidIR, so every call given a prototype ended its block. The functions
Partial only because of calls go from 4,780 to 4,727. No other note changed in count: "no path returns" stays
at 147, and functions whose only other note was the call now show the next one first. No corpus function calls
one of these imports, so none is executed through such a call yet. The tests are from bytes, on both
architectures.

#### G21-T7 for AAPCS64: C library models on AArch64 (written and done 2026-11-22)

**Measured first.** On R1 with AArch64 calls resolved, `memcpy`, `memset` and `strlen` are, after
`__stack_chk_fail`, the imports that the most functions Partial only because of calls call. On AArch64 none of
the ten models applied: `modelled_call` accepted x86-64 images only. R1 decompiled the AArch64 builds without
their libraries, so none of their imports was bound to the C library in the first place
(`analysis.no_return_unverified` on every AArch64 build).

**What changes.**

1. *Lifter.* `internal::modelled_libc_call` and `internal::apply_libc_model` (`src/ir/lift.cpp`) take the
   model of a call or tail call target for both lifters. On AArch64 the target is a direct `bl` or `b` to an
   import stub the analysis binds to the C library (AArch64 has no call through a GOT slot; a `blr` through a
   register stays unresolved). The arguments are `x0`-`x2` (an `int` in `w0`-`w2`), the result all of `x0`.
   An import stub's own `br x17` is not a call of the model.
2. *Clobber check and call summaries.* A modelled call clobbers the AAPCS64 caller-saved set and `x30`
   (unchanged: an unresolved call clobbers all of them). A callee's summary counts the AAPCS64 set for a
   modelled call it makes, where it counted System V's.
3. *R1.* `tools/r1/r1.json` names a sysroot for the AArch64 toolchain (`/usr/aarch64-linux-gnu`, Ubuntu's
   `libc6-arm64-cross`, the glibc the builds link against), and `tools/r1/decompile.cmake` passes it as
   `--sysroot`. A toolchain whose sysroot is missing stops the run, so no measurement silently loses its
   bindings.

The interpreter, the verifier, the frame check and the models are unchanged: each model reads and writes the
bytes ISO C says, whatever the architecture. A callee that passes a stack address to any call has no summary
(`reads_incoming_stack_argument`), so a model never reads a callee's saved registers through a pointer
(`Ir.ACallArgumentThatPointsAtASavedRegisterPassesTheCallersValue`).

**Tests.** `Ir.AnAArch64CallOfAModelledCLibraryFunctionPassesAapcs64Registers` (a `bl` and a `b` to a bound
stub: the registers, the result and no Partial note; without the binding the call stays Partial);
`DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode` on AArch64 requires all 33 `c_lib_*` results
Complete and verified. With the models turned off for AArch64, it fails for every one of them.

**Result.** Under `qemu-aarch64` (GCC 13.3), the corpus goes from 65/62/57 to 76/73/68 Complete and verified of
77 at -O0, -O2 and -O3. On R1, unstripped:

| Step | AArch64 Complete | Partial only because of calls |
|---|---|---|
| AArch64 calls resolved (G21-T1/T2 for AAPCS64) | 1,086 of 7,450 | 4,310 |
| with the AArch64 sysroot | 1,086 | 4,793 |
| with the C library models on AArch64 | 1,130 (15.2%) | 4,780 |

The sysroot alone changes no Complete count. Its no-return imports now end their blocks, so 483 functions whose
other reason was the unbound no-return call count as Partial only because of calls. Of the 44 new Complete
functions, 37 are in the -O0 builds (Lua 7, SQLite 30) and 7 at -O2 (Lua 1, SQLite 6). x86-64 is unchanged. The
stripped copies gain the same. `__stack_chk_fail` is now called by 864 of the functions Partial only because of
calls: a call that does not return still keeps its caller Partial, which is G21-T5.

#### G21-T7 C library calls with executable models (written and done 2026-11-18)

**Why first among the call tasks.** On the fixed sample most functions that are Partial because of
a call call an import, not a function of their own image, and the most common imports are C library
functions. A call of an import can only be Complete when the interpreter can run something that
does what the library does, for every input, so each function needs an exact model.

**Binding (needs G24-T3).** An import's call is modelled only when every reference to the name binds
to the C library: on ELF by the load scope (`ElfLoadScope`, the same walk as the no-return marks:
`bind_runtime_imports` gives both, as `AnalysisResult::c_library_imports`), on PE when its DLL is a
Microsoft C runtime. A shared library's imports bind first in the scope of the program that loads it,
so a shared library gets bindings only with `--program` (the corpus test passes its own
executable). A sanitizer build of the program, which defines `strlen` itself, binds there: the call
then stays Partial.

**Models.** `donkey/ir/libc_models.h`: strlen, strnlen, memchr, strchr, strrchr, strspn, strcspn,
memcpy, memmove, memset. Each reads and writes exactly the bytes ISO C says, counts a step per byte,
and fails on undefined input (an overlapping memcpy: `ir.eval_model`; an unmapped byte:
`ir.eval_memory`), and on input where C libraries differ: memchr, strchr and strrchr search only
for an ASCII character (Microsoft's strrchr, on the Windows CI host, does not find a character
whose `int` has bits above the low byte, where glibc's does). memcmp, strcmp and strncmp have sign-only models (x86-64 only; see G21-T7 sign-only models, above): the
model gives -1, 0 or 1, and a caller that uses the result other than in a test against zero stays Partial.

**IR.** `IrStatement::call_model` names the function. The arguments come from its prototype (System V
`rdi, rsi, rdx` or Win64 `rcx, rdx, r8`, an `int` in the low 32 bits), the result is all of `rax`,
and the call may change every caller-saved register (the clobber check and a callee's call summary
count them all). `signature_inferred` stays false: the prototype is not an inference. The verifier
refuses a call that names a function without a model or passes another number of arguments. Tail
calls and conditional tail calls are modelled too; an import stub's own jump is not.

**Tests.** `LibcModels.AgreeWithTheHostCLibrary` (4,000 random inputs; a model that took the first
match for strrchr, or copied memmove forward, fails it), `LibcModels.*` for the int argument, the
terminator, unmapped bytes, the step budget, the evaluator and the verifier;
`DecompilerCorpus.CLibraryCallsNeedTheProgramThatLoadsTheLibrary`; eleven `c_lib_*` corpus
functions in `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`.

**Result.** GCC 13.3, Linux x86-64: 43 of the 44 `c_lib_*` results (-O0, -O2, -O3, -O3 x86-64-v2)
are Complete and verified on 48 vectors each. `c_lib_memcpy_sum` above -O0 stays Partial: it zeroes
`ecx` with `xor ecx, ecx` after the call, which the clobber check reads as a read of a clobbered
register (the zeroing idiom is the next fix). On the fixed sample of 1,986 functions
(`tools/audit/sample_list.py`): Complete 177 → 180, and functions noted "no modelled ABI"
1,493 → 1,486. The sample's callers mostly call other imports too (allocation, I/O, formatted
output), and two of its seven binaries are shared libraries measured without their program. Re-measured
on 2026-11-18 with W1b and the library scope of G24-T3 (#76) merged in: Complete 177 → 180 again,
and the gotos (13,758 in 913 functions) are the same with and without the models.

**Zeroing idiom (2026-11-19).** A zeroing `xor r, r` or `sub r, r` reads no value of `r`: the clobber
check no longer counts it as a read of a register the call clobbered, and parameter inference no
longer counts it as a parameter read (`Ir.AZeroingIdiomAfterACallReadsNoClobberedValue`,
`Ir.AZeroingIdiomIsNotAParameterRead`). `c_lib_memcpy_sum` above -O0 is now Complete and verified, so all 44
`c_lib_*` results are (`DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode` requires the 44). On the fixed
sample: Complete 180 → 183, gotos unchanged (13,758 in 913 functions).

#### G21-T8 The stack-protector canary on x86-64 (plan written 2026-12-07, before any code)

**Why now.** The tutorial walkthroughs (`docs/TUTORIAL_WALKTHROUGHS.md`, F7) found that 5 of the 11 Partial
functions of the programs a beginner opens are Partial first because of `fs:0x28`. The pre-R1 spike of G20 counted
1,646 Partial functions, across its seven x86-64 builds, whose first specific note is an `fs`- or `gs`-relative access
of any offset (the table at the top of G20); how many of those are `fs:0x28` is the measurement T8 does first. Distribution compilers turn the protector on
(`-fstack-protector-strong`), so most real functions with a local array carry it. It is the largest single reason
after calls.

**What the code does today.** `src/ir/lift.cpp` (around line 3381) sees an operand with a segment override on any
instruction except `lea`, emits `Unsupported`, marks the function Partial with `kSegmentRelativeNote`, and sets the
flags state to unknown. That refusal is correct and stays for every access except the one idiom below. The decoder
already carries `memory.segment` (`src/decode/decode.cpp`, 418 to 436).

**The idiom.** GCC and Clang on x86-64 Linux emit, in the prologue, `mov %fs:0x28, %rax` (or `%rcx`, `%rdx`)
followed by a store of that register to a frame slot, and in each epilogue a reload of the slot, a `sub %fs:0x28, %reg`
(or `xor`/`cmp`) and a `jne` to a block that calls `__stack_chk_fail`. Windows and macOS x86-64 use other
mechanisms (`__security_cookie`, `___stack_chk_guard` read through a GOT slot), neither of them a segment access,
and the AArch64 Linux guard is read from a GOT slot with `adrp`/`ldr`. This task does not touch them; T1 measures
how many functions each causes.

**The model.** A read of exactly `fs:0x28`, 8 bytes wide, on an ELF x86-64 image, as a load into a register or as
the source of `sub`, `xor` or `cmp`, is a load of one opaque, thread-constant 64-bit value. Nothing else is
accepted: another offset, a write, `gs`, a 32-bit access, a read through an index register, or an ELF image for
another operating system keeps today's Unsupported and Partial.

- IR: a new operand form, `IrOperandKind::ThreadCanary`, rather than a `Memory` operand with a segment, so no
  pass can mistake it for ordinary memory and the verifier can say what it may appear in (source only, 8 bytes).
  The printer shows it as `__stack_chk_guard` (a name, with the note "stack-protector canary"), never as an address.
- The check stays visible. The epilogue compare and the call of `__stack_chk_fail` are ordinary IR (the call is the
  no-return import of G21-T5), so the pseudocode shows `if (canary != saved) __stack_chk_fail();`. Dropping the
  check from the output is a readability choice for a later task, because it is only correct when the slot is
  provably unwritten by the function's own stores; T8 does not make it.
- What the model assumes, and what the oracle compares. The model is sound only for executions in which nothing
  changes the canary or the saved copy between the prologue and the check. The oracle cannot test the opposite: an
  execution that reaches `__stack_chk_fail` stops with `ir.eval_no_return` and is not compared (G21-T5), and the
  harness runs only in-bounds inputs. So the claim a `Complete` canary function carries is "equal to the compiled
  code on every input on which the compiled code returns", the same claim every other function carries, and it
  says nothing about corrupting inputs. Two cases leave that claim open and are handled by rule, not by hope:
  - *Stores through a pointer.* A function that is handed a pointer could, in principle, store to the thread
    block, and native code would then abort at the check while the IR returns. T8 does not claim to exclude it. A
    canary function with a store through a pointer the analysis cannot show to be a frame slot, an argument buffer
    or an image section keeps the labelled assumption "the canary is assumed unmodified" in its notes, printed
    with the result like `signature_inferred`; a function with no such store carries none. The assumption is
    visible and counted, not silent.
  - *The saved slot's address.* A `lea` of the saved slot (its address taken) makes the function Partial, because the
    slot could then be written through a pointer the frame model does not follow.

**The oracle.** `Complete` still means executed and compared with the compiled code, so the harness must give
the evaluator the same value the compiled code reads.

- `IrEvalOptions` gains `thread_canary`, an optional 64-bit value. A `ThreadCanary` read with no value set is
  `ir.eval_unsupported`, so no test passes by reading an invented zero.
- The differential harness (`tests/unit/decompiler_corpus_test.cpp`) reads the real value in the test process with
  inline `mov %fs:0x28, %rax` and passes it. The native call and the IR run then see the same canary on every
  platform that has one; on others the canary tests skip with a stated reason, they do not pass vacuously.
- New corpus targets build with `-fstack-protector-all` at `-O0`, `-O2` and `-O3`
  (`tests/CMakeLists.txt` today passes `-fno-stack-protector` to every corpus target so nothing exercises the
  check). Functions: a function with a local array indexed by an argument, one with a loop writing a local buffer
  within bounds, one that calls a same-image callee that has its own canary, one that returns early before the
  epilogue check, and one with two returns. Each is compared on several arguments, including ones that make a
  path through the loop vary.
- A failing path is not compared: if the canary check were to fail, the compiled code aborts, so the harness only
  runs inputs within bounds, and a test asserts the IR run of an input that corrupts the saved slot (a store
  through a hand-built IR, not a real overflow) reaches the `__stack_chk_fail` call and stops with the no-return
  result.

**Tests (names to add).**
- `Lift.ACanaryReadIsOneOpaqueValueAndNotMemory0x28` from bytes of the GCC prologue and epilogue: no
  Unsupported, no `kSegmentRelativeNote`.
- `Lift.OtherSegmentAccessesStayUnsupported`: `fs:0x30`, `gs:0x28`, `fs:0x28` as a 4-byte read, `fs:[rax]`, a write
  to `fs:0x28`, and `mov %fs:0x0, %rax` (the TLS base).
- `Lift.ACanaryReadOnANonElfImageStaysPartial` (PE and Mach-O).
- `Ir.TheVerifierRejectsACanaryOperandAsADestination`.
- `Ir.EvaluatingACanaryReadWithoutAValueFails`.
- `DecompilerCorpus.CanaryFunctionsAgreeWithTheCompiledCode` at the three levels, with `Complete` required for the
  functions that call nothing else (the ones that call `__stack_chk_fail` only on the failing path).
- `Ir.ACorruptedSavedCanaryTakesTheFailurePath`: stops with the no-return result and is not compared.
- `Lift.ALeaOfTheSavedCanarySlotMakesTheFunctionPartial`.
- `Lift.AStoreThroughAnArgumentPointerCarriesTheCanaryAssumption` and `Lift.AFrameOnlyFunctionCarriesNone`.
- The existing ratchet: R1 must not drop in any binary.

**Measured first.** Before the code, T8's first commit counts, on R1 and on the walkthrough programs, the functions
whose first specific note is the segment note, split by offset and width, and the number whose only blocker is
that note. If the idiom above covers fewer than 90% of the segment-noted functions, the plan is revised before
any lifting code. The number goes in the PR.

**Expected effect.** The 5 walkthrough functions become Complete only if nothing else blocks them; the walkthrough
file says 5 of 11 Partial functions have this as their first reason, and the second reason is not yet measured.
The R1 gain counts every function that becomes Complete, including callers that resolve through a callee that
completes (a call resolves only when its callee is Complete, G21-T2), so it is not bounded by the count of first
notes. Functions that also call imports stay Partial for G21's call reasons. The PR states the measured gain, the
number of Complete functions that carry the "canary assumed unmodified" assumption, and does not predict either here.

**Pitfalls.**
- A model that reads a constant would be wrong: the value is random per process, so any test that passes with a
  fixed constant proves nothing. The harness uses the real value and a second value, to show the result does not
  depend on it.
- Treating every `fs` access as the canary would hide real thread-local variables (`errno` reads are `fs:` with a
  negative offset). Only `fs:0x28`, 8 bytes, stays exact. The offset is the glibc and musl x86-64 value; it is
  recorded in one constant with that comment, and a binary for another libc is not assumed.
- Printing the check as always true would be a fabricated result. T8 keeps the check in the output.

**Done when.** The tests pass at Debug and Release, R1 is measured before and after with every binary not lower, the
walkthrough programs are re-measured and `docs/TUTORIAL_WALKTHROUGHS.md` is updated with the new count, and the
G21 row, `docs/SUPPORT_MATRIX.md` and `docs/DESIGN.md` §17.2 say what is now modelled.

**Result (2026-12-07).** Measured first: in libsqlite3, libz and the walkthrough builds every `%fs:` access of the
canary kind is `mov %fs:0x28,R` or `sub %fs:0x28,R` (1,429 and 24 sites; no other offset), so the idiom covers all of
them and the plan stands. Built as planned except for one deviation: the canary is a read-only pseudo-register,
`__stack_chk_guard` (8 bytes), not a new operand kind, because a new kind touches about 60 sites in the verifier,
printer and passes, while a register is handled by all of them and only the evaluator and the frame check had to
learn it (the frame check treats it as the thread's own value, not a caller's register). The lifter rewrites exactly
the idiom (`mov`, `sub`, `xor`, `cmp` with a 64-bit register and `fs:0x28`, 8 bytes, no base or index, ELF x86-64) and
nothing else; the loader does not record the operating system, so "glibc and musl layout" is an assumption of the
offset, stated in the code. `IrEvalOptions::thread_canary` carries the value; a read with none fails with
`ir.eval_unsupported`.
- Corpus: `corpus.c` rebuilt with `-fstack-protector-all` at -O0, -O2 and -O3 joins `kLibraries`; the harness reads
  the real canary with `mov %fs:0x28` and gives it to the interpreter. Complete and verified: 76, 76 and 70, the same
  functions as the plain builds (the same six O3 SIMD loops are not evaluated); no WRONG. 222 canary functions are
  executed and compared with the compiled code.
- Unit tests: `Ir.ACanaryReadIsOneOpaqueValueAndNotMemory0x28`, `Ir.EvaluatingACanaryReadNeedsTheCanaryValue`
  (two canaries give the same result), `Ir.OtherSegmentAccessesStayUnsupported`,
  `Ir.ACanaryReadOnANonElfImageStaysPartial`, `Ir.ALeaOfTheSavedCanarySlotMakesTheFunctionPartial`,
  `Ir.AStoreThroughAPointerCarriesTheCanaryAssumptionAndAFrameOnlyFunctionDoesNot`, and the failure path and the hard cases: `Ir.ACorruptedSavedCanaryTakesTheFailurePath` (a corrupted saved canary reaches `ir.eval_no_return`), `Ir.ACanaryCopiedThroughARegisterIsStillFollowedToItsSlot`, `Ir.AnOverwrittenCanaryRegisterIsNotTakenForTheCanary`, `Ir.TheSavedCanarySlotIsFollowedAcrossAStackPointerChange`, `Ir.AStoreThroughRbpThatIsAnArgumentCarriesTheAssumption`, `Ir.ACanaryAsAMemoryBaseWithNoCanaryValueFailsTheEvaluation`. The slot tracking follows copies by register family, the entry-relative frame address across `rsp` changes, and `rbp` only after `rbp = rsp` in the entry block; what it cannot resolve is Partial.
- R1 (unstripped, `donkey-r1 measure`): Complete 2,455 to 2,505 of 15,856. x86-64 1,273 to 1,323 of 8,406 (15.7%):
  Lua -O0 174 to 181, Lua -O2 77 to 80, SQLite -O0 587 to 615, SQLite -O2 212 to 224; zlib and AArch64 unchanged.
  The ratchet passes. The first-note count of the segment note falls to 14. The assumption note is on 28 Complete functions of the
  unstripped x86-64 builds (SQLite -O0 14, SQLite -O2 8, Lua -O0 4, Lua -O2 2) and on many Partial ones, whose
  first reason is another (the R1 tool treats the note as generic, because it says how a function was lifted, not why
  it is Partial).
- Tutorial walkthroughs: still 8 of 19 Complete. The canary no longer blocks any of the 11 Partial functions, but
  each also calls an import, so calls are their only reason now (F10).
- The assumption. A canary function that stores through a pointer not shown to be a frame slot keeps the labelled note
  "assumes the stack-protector canary is not modified by a store through a pointer". A note does not model such a
  write: a caller that passes the address of the thread block would make the compiled code abort where the IR returns.
  That needs an argument that points into the thread block, which valid C cannot construct, and the oracle cannot test
  it. It is a decision of mine, open to reversal by the owner: the stricter alternative keeps every such function
  Partial and costs the 28 Complete R1 functions that carry the note.

#### G21-T6 Indirect calls: task-level plan (written 2026-12-11, before any T6 code)

Checked against: `src/ir/lift.cpp` (`lift_call` resolves only `instruction.direct_target`, through
`known_callee_of`; every other call keeps its operand and marks the function Partial;
`compute_summary` refuses a resolved call whose target is not a `Constant`;
`check_call_clobbers_impl` reads `call_writes` only when `signature_inferred`),
`src/ir/lift_aarch64.cpp` (the `bl` call and the `b`/`br` tail call; every unresolved one is kind
`AArch64`, so a call through a register is not told apart there), `src/ir/vtable_calls.cpp`
(`name_vtable_calls` tracks registers and stack cells with joins and names a proven RTTI slot after
the lift, as a comment: the call stays indirect and gets no signature), `src/ir/eval.cpp` (the Call
case runs `callees(value_of(a))`, at most 8 deep), `src/ir/abi.cpp` (System V and AAPCS64 argument
registers, inferred from read-before-write), `src/analysis/cfg.cpp`
(`resolve_indirect_call_targets`, G24-T7: a path-local bounded-table match that adds Call edges),
`include/donkey/analysis/analysis.h` (`import_slots`, `no_return`, `c_library_imports`),
`include/donkey/analysis/cfg.h` (`CfgEdgeKind::Call`, `JumpTable`) and `include/donkey/ir/ir.h`
(`IrStatement::call_arguments`, `signature_inferred`, `call_writes`, `call_model`,
`signature_source`, `virtual_call_name`, `IrUnresolvedCall::Kind`).

**Goal.** An indirect call gets arguments and a result only when every target it can reach is
proven, every one of those targets has a summary, and those summaries agree on the ABI. Otherwise
it keeps today's form and its function stays Partial. A proven target is never printed as a direct
call, and a target that is only named (a vtable method, an import) is never a target.

**Measured first.** These are the ledger's numbers, not new ones; T6-S1 measures the classes.
- Cascade attribution (2026-12-07, above): of 31,460 unresolved same-image calls on the unstripped
  x86-64 R1 builds, 11,429 root in an indirect call, more than a cycle (6,111) or an import
  (5,473). One indirect site roots many callers' cascades, so this is not 11,429 sites: the call
  census counts 1,765 unresolved calls through a register or other non-import memory
  ([`SUPPORT_MATRIX.md`](SUPPORT_MATRIX.md), call census).
- Upper bound table (2026-12-07): if indirect calls were resolved, +666 of the 8,406 x86-64 R1
  functions could become Complete (1,323 were Complete when it was measured), against +259 for
  every import and +136 for direct self-recursion. It is an upper bound by its own definition:
  nothing was lifted or executed for it.
- Call census: 36 x86-64 functions are Partial only because of a call through a register, 20 more
  through a register and a same-image callee. On AArch64 every register call is counted
  `aarch64_other`, so the AArch64 size of the class is not known yet (T6-S1 splits it).
- G24-T7 proves an x86 bounded-table call today, but on the 1,986-function sample only 1 call has
  the GOT-slot form the audit script matches, and its AArch64 form and measurement are not done.
  Consuming only what it proves today would move few of the +666: the evidence must cover the
  load-then-call and join forms (T6-S2). That is why the first step measures before the second
  builds.
- G10-T3 names vtable calls but proves no target. The method name is display only.

**The target set T6 consumes.** One record, filled by analysis and read by the lifter:

```cpp
struct IndirectCallTargets {
  enum class Evidence : std::uint8_t { BoundedTable, LoadedSlot, JoinedConstants };
  std::uint64_t site = 0;              // the indirect call or indirect tail jump
  std::vector<std::uint64_t> targets;  // sorted, unique, each a Function::address
  Evidence evidence = Evidence::JoinedConstants;
  bool complete = false;  // every execution of the call goes to a target in `targets`
};
std::map<std::uint64_t, IndirectCallTargets> AnalysisResult::indirect_calls;
```

Contract: `complete` implies a non-empty `targets`, and every target is the address of a function
the analysis found. An incomplete record is never read for a signature (it may be counted). No
target ever comes from a name: an import's name, a vtable method's name or a symbol's name is
display, and only a value the analysis computed is evidence.

**The four questions, settled.**

1. *A proven target's labelled signature.* `IrStatement` gains
   `std::vector<std::uint64_t> indirect_targets` (sorted, unique) next to the existing
   `call_arguments`, `dest`, `signature_inferred` and `call_writes`. The signature is the
   *agreement* of every target's Positive summary: equal `parameters` (same `abi_register`,
   `width` and `floating_point`), equal `stack_parameters` and equal `return_width`.
   `call_writes` is their union and the summary height their maximum. The label is
   `signature_inferred`, as for a direct call, plus a note naming the count, plus a bounded
   printer comment:
   `((void (*)(void))rax)(a, b); /* 2 proven targets: sub_a | sub_b; signature agreed */`.
   The call's operand is never replaced by a constant. A disagreement (one target
   takes `rsi`, another does not) keeps the call unresolved: passing the union would be sound but
   is a later rule, measured first. The oracle case is in T6-S6: the native call runs the real
   function pointer, and the IR call resolves the same target at runtime and runs that callee's IR.
2. *Function pointers, vtable slots and import stubs.* By evidence at the call, never by name.
   Import stub: a direct call of a `Function` with `import_name` (already the direct paths).
   Import slot: the operand's address is in `analysis.import_slots`; the model, prototype and
   no-return paths own it, and it is never a same-image target. Vtable slot: `find_rtti_slot`
   proves the address (`virtual_call_name`, G10-T3); it stays display only, because the proof runs
   after the lift and a call's signature is needed *during* the callee's lift for its summary. A
   vtable call can still resolve from the value set (an inlined constructor stores a constant
   vptr), and then the target list and the slot name must agree or the call stays Partial.
   Function pointer: every other indirect operand; its targets come only from the value set.
3. *Pairing with G24-T7's AArch64 form and measurement.* One record and one resolver, two rows.
   G24-T7 owns the instruction-level evidence and the count of resolved sites (x86 now, AArch64
   next); G21-T6 owns the consumer contract and the count of functions that become Complete.
   T6-S7's AArch64 lifter half is architecture-neutral and tested with an injected record; its
   AArch64 R1 gain is reported only once the resolver's AArch64 form is DONE. Neither row claims
   the other's number, and both use the same `donkey-r1 measure` output extended by T6-S1.
4. *Never claiming a wrong target Complete.* Four gates. (1) The record must be `complete`: a
   value set joined with Unknown, a capped set, an unreadable entry or a value that is not a
   function start makes it incomplete. (2) Every target must have a Positive summary and the
   signatures must agree. (3) The IR keeps the indirect operand and the printer never shows a
   direct call. (4) The evaluator resolves the runtime target from the operand's value and fails
   if it is not in the list, and the corpus vectors must run every proven target. Complete still
   means executed and compared with the compiled code, and the R1 ratchet must not drop.

**Steps (each one PR).**

- **T6-S1 [ground truth] The indirect census and a per-class upper bound.** `decompile --json`
  lists each indirect call's site and operand class (`import_slot`, `bounded_table`,
  `vtable_slot`, `data_slot`, `register`, `other`) and its targets when the record proves them (a
  call that got a signature is no longer in `unresolved_calls`, so the class table counts it as
  resolved); `lift_aarch64.cpp` classifies an AArch64 call's target by the same kinds instead of
  always `AArch64`; `tools/r1/r1_measure.{h,cpp}` counts the classes and computes each class's
  upper bound with the +666 table's fixpoint; `tools/r1/r1_tool.cpp` prints the table;
  `docs/SUPPORT_MATRIX.md` gets it. Test: `R1.CountsIndirectCallsByClass` (a synthetic JSON with
  one of each class), and the existing `R1.CountsUnresolvedCalls` stays. Done when the counts and
  bounds are in the PR; the largest class sets T6-S2's first shape.
  **T6-S1 result (2026-12-11): PARTIAL.** The census is in: `decompile --json` gives each indirect
  call's site and operand class (`import_slot`, `bounded_table`, `vtable_slot`, `data_slot`,
  `register`, `other`), the targets G24-T7 proves (and the ones it drops as non-function), AArch64
  calls are classified by target kind, and `donkey-r1 measure` prints each class's sites and upper
  bound (`R1.CountsIndirectCallsByClass`, plus the existing tests). Measured here on R1's x86-64
  glibc builds only (libz, lua and sqlite3 at -O0 and -O2), rebuilt in WSL with gcc 15.2 because the
  host has no ELF cross toolchain for R1's pinned gcc-13 or for the AArch64 and musl builds: 6
  unstripped binaries, 7,448 functions, 1,106 Complete. Sites and upper bound (the +666 fixpoint,
  over functions that make an unresolved call): `register` 695/+394, `data_slot` 506/+105, `other`
  438/+38, `import_slot` 4/+0, `bounded_table` 0/+0, `vtable_slot` 0/+0; the direct classes are
  `same_image` 30,330/+2,846 and `import` 4,513/+373. `register` is the largest indirect operand
  class, so T6-S2's first shape is its value set. Not measured: the pinned R1 bytes and the AArch64
  builds, so S1 is not DONE. The value-set reasons (an unbounded index, a join, disagreeing
  targets, a non-function value) need T6-S2's resolver; this step records the class, the proven
  targets and the dropped ones.

- **T6-S2 The target record, from a join-aware value set.** Files:
  `include/donkey/analysis/analysis.h` (the record), `include/donkey/analysis/cfg.h`
  (`ControlFlowGraph::indirect_calls`), `src/analysis/cfg.cpp` (the resolver),
  `src/analysis/analysis.cpp` (copy it into the `AnalysisResult`) and
  `include/donkey/binary/image.h` + `src/binary/elf.cpp` (`Section::read_only_after_relocation`,
  set from `PT_GNU_RELRO`: a table in `.data.rel.ro` is writable in the file but read-only after
  the loader relocates it). A forward abstract interpretation over a function's instructions on
  its CFG, x86-64 first (T6-S7 adds the AArch64 shape): per register and stack cell, Unknown, a
  finite set of constants (cap 16) or a base plus an index bound. `mov`/`lea`/constant arithmetic, a `cmp`/`ja`/`jae` bound on the in-range path, a
  mask or `sete`+`movzx` as 0/1, loads from constant addresses read the file only in a section that
  is not writable or is read-only after relocation (and never an `import_slots` address: the
  import paths own it), loads from base plus bounded index read each entry, joins union (a capped
  or disagreeing join is Unknown) and a call clobbers the caller-saved set. Tests:
  `Cfg.AnIndirectCallThroughAJoinedConstantGetsBothTargets`,
  `Cfg.ABoundedTableIndexReadsEveryEntry`, `Cfg.ACappedValueSetIsNotComplete`,
  `Cfg.AnUnreadableTableEntryIsNotComplete`, `Cfg.ATargetThatIsNotAFunctionStartIsNotComplete`,
  `Elf.RelroSectionsAreMarked`; the existing
  `Cfg.X86IndirectCallThroughABoundedTableGetsItsTargets` also checks the record.
  Status (2026-12-11): **PARTIAL**. Done: the record and its five states, path-enumeration joins
  over the G24-T7 value set, `call r` constants, Call edges only from complete records,
  `cfg --json`, PT_GNU_RELRO sections. Tests: `Cfg.X86IndirectCallThroughABoundedTableGetsItsTargets`,
  `Cfg.X86IndirectCallWithOneBadEntryIsNotComplete`, `Cfg.JoinedPathsThatAgreeMakeOneCompleteSet`,
  `Cfg.JoinedPathsThatDisagreeKeepTheUnionButStayIncomplete`,
  `Cfg.ABoundedPathAndAnUnboundedOneAreNotComplete`, `Cfg.ALoopCapsTheRecord`,
  `Cfg.AnIndirectCallThroughAJoinedConstantGetsBothTargets`,
  `Cfg.AnIndirectCallThroughALinearChainGetsOneTarget`, `Cfg.AnEmptyProvenSetIsRecordedAsEmpty`,
  `Cfg.ATargetThatIsNotAFunctionStartIsNotComplete`, `Cfg.AWritableTableIsNotReadEvenWhenRelro`,
  `Elf.RelroSectionsAreMarked`. Not done: the forward abstract interpretation (register/stack
  cells, masks, `sete`) and the x86-32/AArch64 shapes. Review corrections (2026-12-13): the
  two tests above stand as the current record; added `Cfg.APartialWidthDefinitionDoesNotProveTheRegisterTarget`,
  `Cfg.AWriteToASecondOperandStopsTheRegisterScan`, `Cfg.ASharedJumpEdgeIsKeptInEachWalkThatProducedIt`,
  `Cfg.ARestrictedBuildJoinsFromTheSelectedSeedsEntry`, `Cfg.AEmptyPathIsNotProvedWhenBothOutcomesReachTheCall`,
  `Cfg.AWrappedTableCountIsNotAnEmptySet`, `Cfg.CancellationDuringTheIndirectCallJoinIsObserved`,
  `Incremental.NewSeedForAConstantCallTargetMatchesFull`, `Incremental.ACallBecomingSharedByAFreshWalkFallsBack`,
  `Incremental.AssembledIndirectCallsAreSortedBySite`, `Elf.IsolatedLoadPreservesRelroFlags` and
  `cli.cfg_shared_tail_indirect_*`. Still PARTIAL; no Complete count moved. `cmov*` follow-up
  (2026-12-21, still PARTIAL): `X86ValueResolver` in `src/analysis/cfg.cpp` resolves x86 `call r`
  backward (memoized, 128-step cap, 16-target `cmov` cap) through `mov`/`movabs` (immediate,
  register copy, non-writable RIP-relative slot, bounded read-only table load with displacement
  0), RIP-relative `lea`, and all 30 `cmovcc` mnemonics (unioning both arms without assuming the
  condition; 32-bit `cmov` zero-extends both arms; any unknown, partial-width, writable/RELRO,
  non-code, or capped arm stays incomplete/lower-bound). `writes_register` also stops at
  `cmpxchg8b`/`cmpxchg16b`, `cdq`/`cqo`/`cwd`/`cdqe`/`cwde`/`cbw`, `xlat`/`xlatb`, `lahf`,
  `rdtscp`/`rdpmc`/`rdmsr` and `xgetbv`. Tests: `Cfg.X86IndirectCallThroughCmov*` and
  `Cfg.X86IndirectCallThroughDisplacedTableIsUnresolved`. Verified on Windows x86-64 MinGW GCC
  16.2: `c_call_choice` is now Complete and verified (48/48 vectors, both targets executed) at
  -O2, -O3 and -O3-x86-64-v2 (-O0 remains Partial due to stack-slot spill; `c_call_unbounded`
  and `c_call_mixed` remain Partial). Not yet: stack cells, masks and `sete`, CFG-level
  multi-path constant-set agreement, AArch64 `csel`, and an R1 re-measurement.
- **T6-S3 The lifter's agreement rule.** Files: `src/ir/lift.cpp` (`known_callee_at` extracted
  from `known_callee_of`, `known_indirect_callee`, `apply_known_callee` recording the targets,
  `compute_summary`'s resolved-call branch reading `indirect_targets`) and
  `include/donkey/ir/ir.h` (the field). It applies to the call and indirect tail-call sites
  (`call *r`, `jmp *r` lifted as a call and a return, and AArch64 `blr`/`br`). All targets must
  answer Positive at the remaining budget; otherwise no signature, with a note saying which gate
  failed. Tests:
  `Ir.IndirectTargetsThatAgreeCarryTheirSignature`,
  `Ir.IndirectTargetsThatDisagreeKeepTheCallUnresolved`, `Ir.AnIncompleteTargetSetIsIgnored`,
  `Ir.ACalleeWithAResolvedIndirectCallGetsASummary` (a caller of it resolves).
  Status (2026-12-11): **PARTIAL** (x86-64 done; AArch64 wired, not measured). Done:
  `IrStatement::indirect_targets`; `known_callee_at` extracted from `known_callee_of`;
  `known_indirect_callee` reads only a complete record, requires every target's summary Positive
  at the remaining budget and equal parameters (ABI register, width, integer/float class), stack
  parameters and return width, and takes the union of the write sets and the tallest height;
  `apply_known_callee` records the target set; `compute_summary` counts a resolved indirect
  call's targets; the x86 call and tail-call paths and the AArch64 `bl`/`br` paths (through
  `resolve_known_call`) use the rule, and the printer appends the bounded target comment (four
  names, then the count of the rest). Tests: `Ir.IndirectTargetsThatAgreeCarryTheirSignature`,
  `Ir.IndirectTargetsThatDisagreeKeepTheCallUnresolved`, `Ir.AnIncompleteTargetSetIsIgnored`,
  `Ir.ATargetWithANegativeSummaryKeepsTheCallUnresolved`,
  `Ir.ACalleeWithAResolvedIndirectCallGetsASummary`, `Ir.IndirectTargetCommentIsBounded`.
  Not done: no corpus case (the call-heavy corpus has no function-pointer dispatch, and the
  target-coverage oracle is T6-S6's `DecompilerCorpus.IndirectCallsAgreeWithTheCompiledCode`);
  the S2 resolver records `call` sites only, so no record feeds the tail-call paths yet; the
  AArch64 record was not produced at S3 (T6-S7 adds its resolver); the vtable slot name and
  the target list are not cross-checked; the evaluator's membership check is T6-S4; the
  verifier rules and CLI output are T6-S5. No Complete count moved.
- **T6-S4 The evaluator.** File: `src/ir/eval.cpp`. A call with `indirect_targets` takes its
  runtime target from `value_of(a)`; it must be one of them (`ir.eval_indirect_target` otherwise),
  and the nested run is the direct call's. A missing value fails; there is no fallback to the
  static list. Tests: `IrEval.AResolvedIndirectCallRunsItsRuntimeTarget`,
  `IrEval.AResolvedIndirectCallToAnUnlistedTargetFails`.
  Status (2026-12-11): **DONE**. `src/ir/eval.cpp`: a Call with a non-empty `indirect_targets`
  reads its runtime target from `value_of(a)` before the callee lookup and fails with
  `ir.eval_indirect_target` when the target is not in the set (even when callee IR exists for
  it). A target in the set runs through the direct call's nested run unchanged (callee lookup,
  signature, stack arguments, depth limit); an empty set keeps the old lookup. A missing value
  fails and keeps the first error the operand read recorded (e.g. `ir.eval_memory`); no target
  is ever taken from the list. Tests: `IrEval.AResolvedIndirectCallRunsItsRuntimeTarget` (a
  two-target set selects the target matching the runtime value),
  `IrEval.AResolvedIndirectCallToAnUnlistedTargetFails`,
  `IrEval.AResolvedIndirectCallWithNoRuntimeValueFails` and
  `IrEval.AnUnresolvedIndirectCallKeepsItsRuntimeLookup`. The full suite passes except the two
  known Windows failures (`DecompilerCorpus.JumpTableIsRecoveredWithEvidence`,
  `DecompilerCorpus.ParameterNamesComeFromTheDebugInformation`); no Complete count moved.
- **T6-S5 Verifier, printer and CLI.** Files: `src/ir/ir.cpp` and
  `apps/donkey-cli/commands.cpp`. Rules: `indirect_targets` only on a Call, sorted, unique and
  non-zero; non-empty requires `signature_inferred`; not together with `call_model` or
  `signature_source`. The printer keeps the indirect operand, prints the arguments, and appends
  the bounded target comment (four names, then "and N more"). Tests:
  `Ir.VerifierRejectsIndirectTargetsWithoutASignature`,
  `Ir.VerifierRejectsAnUnsortedOrDuplicatedTarget`,
  `cli.decompile_prints_an_indirect_call_with_proven_targets`.
  Status (2026-12-11): **PARTIAL**. Done: `IrVerifyContext` and the
  `verify_ir(function, context)` overload; the verifier rejects `indirect_targets` outside a
  Call, a zero, unsorted or duplicated target, a set without `signature_inferred`, a set with
  `call_model` or `signature_source`, a set on a constant (direct) operand, and an indirect call
  with an inferred signature but no target set (the evaluator's membership contract of
  T6-S4); with the analysis' function starts it rejects a target that is not a decoded function
  start. `PseudocodeOptions::function_starts` lets the printer's own verifier apply that check,
  and `decompile` passes the image's starts. `decompile --json` prints each function's
  `signature_inferred` and its `indirect_calls` (address, targets, signature_inferred);
  `functions` prints each indirect call's record in JSON and marks a resolved site in text.
  Tests: `Ir.VerifierAcceptsAResolvedIndirectCall`,
  `Ir.VerifierRejectsIndirectTargetsWithoutASignature`,
  `Ir.VerifierRejectsAnUnsortedOrDuplicatedTarget`,
  `Ir.VerifierRejectsAnIndirectTargetThatIsNotAFunctionStart`,
  `Ir.VerifierRejectsAnInferredSignatureWithoutTargets`,
  `Ir.VerifierRejectsIndirectTargetsWithANamedSignature`,
  `Ir.VerifierRejectsIndirectTargetsOnADirectCall`,
  `Ir.VerifierRejectsIndirectTargetsOutsideACall`,
  `Ir.PrinterChecksIndirectTargetsAgainstFunctionStartsWhenGiven`,
  `Ir.AnUnresolvedIndirectCallPrintsNoTargetComment`,
  `cli.decompile_prints_an_indirect_call_with_proven_targets`,
  `cli.decompile_json_records_indirect_targets`,
  `cli.functions_shows_a_resolved_indirect_call`,
  `cli.functions_json_shows_a_resolved_indirect_call`, on
  `tests/fixtures/calls/indirect_dispatch-x86_64` (an ELF64 laid out by
  `make_indirect_dispatch.py`). Not done: the verifier checks the target list's shape, not that
  the call's arguments equal the targets' agreed summaries (a summary is not part of the IR;
  T6-S3's lifter rule enforces that at construction), and it does not cross-check the vtable
  slot name against the target list. No Complete count moved.
- **T6-S6 The corpus oracle.** Files: `tests/corpus/corpus.c`,
  `tests/unit/decompiler_corpus_test.cpp`, `docs/SUPPORT_MATRIX.md` (the corpus count).
  `c_call_choice` (a conditional function pointer: the join of two constants) must be Complete
  and verified at -O0 and -O2 where the convention resolves; `c_call_table` (a read-only table
  with a clamped index) is Complete at -O0 when T6-S2 reads every entry, and the level is recorded,
  not required, until it does; `c_call_unbounded` (no bound) and `c_call_mixed` (targets with
  different signatures) must be Partial at every level. The vector generator forces the argument
  that selects each target, and the test fails if a target of a Complete case never ran. Test:
  `DecompilerCorpus.IndirectCallsAgreeWithTheCompiledCode` plus the Partial assertions in
  `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode`.
  Status (2026-12-11): **PARTIAL**. Done: `corpus.c` has the four indirect cases.
  `c_call_table` dispatches through a read-only three-entry table with a 64-bit index that is
  masked and then bounded, so the x86-64 code is `and; cmp; ja; call *table(,index,8)`; its
  targets take no argument (a callee summary requires the ABI's first argument registers in
  order, which is known for System V and AAPCS64 only, so a call with arguments stays
  unresolved on Win64). `c_call_choice` is a conditional function pointer, `c_call_unbounded`
  a masked index with no bound, `c_call_mixed` a table whose targets disagree (no argument
  against two); the last two tables are not `const`, so no compiler folds the dispatch into
  direct calls. `DecompilerCorpus.IndirectCallsAgreeWithTheCompiledCode` reads each function's
  complete records, requires the IR's claimed set to be the record's, requires Complete when it
  claims one, runs all 48 vectors plus one forced vector per in-range selector, runs the real
  function pointer natively and the same target at runtime in the IR, identifies the executed
  target from the targets' distinct results, requires the IR's target to equal the native one
  and to be in the proven set, and requires every proven target to be executed. The unbounded
  and mixed variants are asserted Partial at every level in both tests, and the four cases are
  excluded from the AArch64 "every `c_call_*` is Complete" assertion until T6-S7.
  Measured on Windows x86-64 with MinGW GCC 16.2.0: `c_call_table` is Complete and verified at
  -O2, -O3 and -O3-x86-64-v2 with its three targets proven, claimed and each executed; Partial at
  -O0 (the pointer is loaded from a stack slot, which S2 does not track). After the 2026-12-21
  `cmov*` follow-up to T6-S2, `c_call_choice` is also Complete and verified at -O2, -O3 and
  -O3-x86-64-v2 (48/48 vectors, both targets proven, claimed and executed), and Partial at -O0
  (stack slot). `c_call_unbounded` and `c_call_mixed` are Partial at every level. Not done:
  `c_call_choice` and `c_call_table` are not proven at -O0 (stack slots), and Linux/macOS/AArch64
  levels have not been re-measured here (AArch64 `csel` is not modelled).
- **T6-S7 AArch64.** Files: `src/ir/lift_aarch64.cpp`, `src/ir/lift.cpp` (the shared merge) and
  `tests/unit/decompiler_corpus_test.cpp`. `blr xN` and `br xN` (a tail call) use the same
  agreement rule; the caller-saved set at a call is AAPCS64. The resolver's AArch64 bound shape
  (`cmp wN, #imm; b.hi`) is T6-S2's AArch64 form and G24-T7's remaining work; until it is DONE
  the unit test injects the record and the qemu corpus requires Complete only where the record is
  produced. Tests: `Ir.AnAArch64IndirectCallToAgreeingCalleesCarriesTheirSignature` and the
  AArch64 half of `DecompilerCorpus.IndirectCallsAgreeWithTheCompiledCode`.
  Status (2026-12-16): **RECONCILED WITH G24-T7**. G24-T7's AArch64 resolver landed
  first (#205, #235), and the S7 branch's own resolver duplicated it, so the merged
  `resolve_aarch64_indirect_call_targets` in `src/analysis/cfg.cpp` is G24-T7's reviewed
  one, with S7's one proven addition ported: an indexed load may be its own index
  register's destination (GCC reuses the register for the address), because the load
  consumes the index for its address, while any other write of the index between the
  bound and the call still refuses the proof. S7's `Aarch64BoundsCheck` helper and its
  seeding of a table base computed before the check were dropped in favour of G24-T7's
  bounds and base handling. S7's joined-paths union is not carried: paths that disagree
  on the table base produce NoInformation with no target rather than a union, which
  `Cfg.AArch64JoinedPathsThatDisagreeKeepNoTargets` records. Tests kept:
  `Cfg.AArch64IndirectCallThroughABoundedTableIsAgreed`,
  `Cfg.AArch64IndirectCallWithOneTargetIsSingle`,
  `Cfg.AArch64IndirectCallWhoseLoadOverwritesTheIndexIsProven`,
  `Cfg.AArch64IndirectCallWithOneBadEntryIsNotComplete`,
  `Cfg.AArch64IndirectCallWithoutABoundHasNoInformation`,
  `Ir.AnAArch64IndirectCallToAgreeingCalleesCarriesTheirSignature`. The AArch64
  corpus assertions are enabled where the record is produced and stay asserted
  Partial elsewhere. Not measured here: this host is Windows x86-64, so no AArch64
  corpus library ran; which levels produce the record is recorded, not required,
  until the AArch64 CI measures it. Not done: `br` tail-call sites get no record from
  the S2 record (it records `call` sites only), and `csel`/mask selection
  (`c_call_choice`) is not modelled.
- **T6-S8 R1 and the docs.** Measure R1 before and after on x86-64 and AArch64, run the ratchet,
  put the gain and the resolved-site count in the PR, and update the G21 row,
  `docs/SUPPORT_MATRIX.md`, `docs/DESIGN.md` §17.2 and `docs/PARITY.md` row 6.

**What stays Partial or Unsupported.** An indirect call whose set is incomplete: a function
pointer parameter (`call *%rdi` with `rdi` from the caller), an object's vptr, a table with an
unbounded index, a capped set, a slot whose file value is not the runtime address, or an entry
that is not code. A complete set with a target that is Partial, on a cycle, deeper than 8, or with
a floating-point return. Targets that disagree on the signature (a conservative rule; the union is
a later measured step). Vtable slots: named only (G10-T3); the method name is never a target.
Calls through import slots and stubs: the import paths, unchanged. Win64 and x86-32: unchanged,
the ABI tables have no Win64 order and x86-32 passes no register arguments.

**Out of scope.** Points-to analysis of heap objects, struct fields and C++ construction beyond
constant addresses; resolving a vtable call from RTTI alone; cross-image indirect calls;
interposition (a GOT slot another library may define is not resolved to the local function);
import binding (G24-T3); exception handling; and the union rule for disagreeing signatures.

**Pitfalls.** The 11,429 is a cascade root count, not a function count: one site roots many
callers, and the +666 is an upper bound, not a prediction. A value set joined with Unknown or
capped must be incomplete, never "the targets I saw". Reading a writable data slot from the file
is a guess (a runtime store changes it): only a section that is not writable, or is read-only
after relocation (`PT_GNU_RELRO`), or a tracked store, proves a value. A PIC table entry is a
relocation addend: the analysis works at link-time addresses (base 0), which is what a RELATIVE
relocation holds, but a symbolic or non-RELATIVE entry may not be the runtime address, so an
entry that does not name a function start is dropped, not guessed. The
runtime membership check is the oracle's guard: without it a wrong set passes by running the
listed target while the compiled code runs another. The clobber set is the union: a target that
preserves `rcx` does not make `rcx` preserved after the call.

**Done when.** The tests pass at Debug and Release; R1 is measured before and after with the
ratchet green and the gain in the PR; `c_call_choice` is Complete and verified at -O0 and -O2 on
x86-64 (and on AArch64 once T6-S7's record is produced), the unproven and disagreeing cases are
Partial, and every target of a Complete case ran in a vector; the census reports the resolved
indirect sites; and the G21 row, `SUPPORT_MATRIX.md`, `DESIGN.md` §17.2 and `PARITY.md` row 6 say
what is now resolved: a proven indirect call with an agreed signature, with vtable slots still
named only.

### G22 Type libraries (P1)

**Why.** IDA Pro's type libraries and Ghidra's data type archives give every
imported function a prototype and every system structure a layout before the
user does anything.

**Donkey today.** A type store, a bounded C declaration parser, and `apply_prototype`
(G05). Only tests call `apply_prototype`: the CLI's `project type apply` records an application,
and the decompiler does not read it (G05-T3 and T4). No bundled declarations.

**Tasks.**

- **T0.** Task-level plan.
- **T1.** A versioned library file: C declarations for one platform and ABI,
  read by a bounded reader with a fuzz target.
- **T2 [owner decision].** A generator that builds libraries from headers
  whose licence is on the allowed list, with provenance. Candidates: musl
  (MIT) for libc and POSIX, Microsoft's win32metadata (MIT) for the Windows
  API. Headers under other licences need a decision before use.
- **T3.** Apply prototypes to imports by name, and to functions identified by
  G09, with provenance `TypeLibrary`. A user edit always wins.
- **T4.** The decompiler shows typed arguments at calls (needs G21-T2).

**Done when.** The libc calls of R1 show prototypes with no user action, and
each applied type records where it came from.

**Pitfalls.** Never copy an IDA type library or a Ghidra data type archive.
Generate from headers and record the header version.

#### G22-T0 task-level plan (written 2026-11-15, before any G22 code)

Checked against: `include/donkey/project/types.h` and `src/project/types.cpp` (`TypeTable`, `TypeKind`,
`TypeProvenance`, `types_from_debug_info`, `types_from_pdb`); `include/donkey/project/cdecl.h` and
`src/project/cdecl.cpp` (`parse_c_declarations`, `CDeclarationOptions`); `include/donkey/ir/prototype.h`
and `src/ir/prototype.cpp` (`apply_prototype`, `IrPrototype`); `include/donkey/project/project.h` and
`src/project/project.cpp` (`TypeApplication`, `set_type_application`, the migrations, latest v7);
`apps/donkey-cli/commands.cpp` (`command_project_type`, the `add`, `list` and `apply` actions);
`src/binary/elf.cpp` (the symbol loop from line 419), `src/binary/pe.cpp` (imports, line 345),
`src/binary/macho.cpp` (imports, line 400); `include/donkey/binary/link.h` (`resolve_imports`);
`include/donkey/binary/plt.h` (`plt_stub_imports`); `src/ir/lift.cpp` (`lift_call`, line 2021);
`src/ir/ir.h` (`call_arguments`, `signature_inferred`); `signatures/PROVENANCE.md` and
`docs/SIGNATURES.md` (the closest precedent: a versioned set with a licence and a provenance record);
`fuzz/fuzz_cdecl.cpp`, `tests/fuzz/corpus/cdecl` and the fuzz block of `CMakeLists.txt`.

**What exists today.**
- The type store validates references, cycles and ABI sizes. `TypeProvenance` has `User`, `Dwarf`,
  `Pdb`, `Inferred` and `Library`. Nothing assigns `Library` yet.
- `parse_c_declarations` parses a C subset into `TypeDefinition`s with provenance `User`. It refuses a
  preprocessor line (`cdecl.preprocessor`), a variable (`cdecl.variable`), a parenthesised
  declarator such as a function pointer (`cdecl.parenthesized_declarator`), and an unknown type name.
  Built-in names are the fixed-width integers, `size_t`, `ptrdiff_t`, `intptr_t` and `uintptr_t`.
  `wchar_t`, `va_list`, `FILE`, `time_t` and `off_t` are not built in.
- `TypeDefinition` has `variadic`. `IrPrototype` has no variadic field, so `apply_prototype` cannot
  express a `printf`-style prototype.
- `apply_prototype` changes an `IrFunction` that has a body. An import has no lifted body in its image,
  so it cannot be the target of `apply_prototype`.
- `type_applications` (`image_id`, `address`, `kind`, `type_id`) is written with `INSERT OR REPLACE`
  and has no provenance column. A library application written there would replace a user one.
- The CLI `project type apply` stores an application. It does not call `apply_prototype`, and the
  decompiler does not read applications (G05-T3 and G05-T4 status). Outside the tests, nothing in
  `src/` or `apps/` calls `apply_prototype`. The G22 "Donkey today" line says prototype application
  comes from the CLI; that is not the case (see the report note below).
- ELF import names: the symbol loop reads `.symtab` and `.dynsym` and keeps each name as written
  (`sanitize_name`). It dedupes on (name, address, kind, imported). Symbol version data
  (`.gnu.version`, `.gnu.version_r`) is not read. A `.symtab` name can carry a version suffix, such as
  `getenv@GLIBC_2.2.5` (seen in the string table of `tests/fixtures/calls/calls-x86_64`); a `.dynsym`
  name does not. So one import can appear twice under two names. This comes from the code and the
  fixture's string table. It has not been run through `donkey-cli`.
- PE: an import by ordinal is named `ordinal_N` (`pe.cpp` line 349). The image does not hold the name
  of the DLL export.
- Mach-O: the name is kept as written. The reader does not drop the C leading underscore (not checked
  against a Mach-O fixture, so this is expected, not measured).
- Cross-image import binding (`resolve_imports`) matches by name only. It does not map ordinals.
- Bundled data: `signatures/musl-1.2.4.json` and `signatures/PROVENANCE.md` exist. Nothing installs
  them. `CMakeLists.txt` has no `install()` rule for `signatures/`, and the tests find the directory
  through the `DONKEY_SIGNATURE_DIR` define. There is no install path for bundled libraries.
- The IR call fields from G21 are `call_arguments` and a `signature_inferred` bool. A library source
  needs more than a bool (see T4).

**T1 — library file format.**

- *Shape.* A versioned text file. A first line `donkey-typelib 1` (format version). Then header lines
  `key: value`, up to a blank line. The rest is C text for `parse_c_declarations`. The reader splits the
  header before the parser runs, so the parser never sees a `#` line.
- *Header keys (required unless noted).* `library`, `library_version`, `platform` (linux, freebsd,
  windows, macos), `architecture` (x86_64, aarch64), `abi` (sysv, win64, aapcs64), `data_model` (LP64 or
  LLP64), `pointer_size`, `long_size` (these map to `CDeclarationOptions`), `char_is_signed`, `source`
  (package or URL, with its version), `source_sha256`, `licence` (an SPDX identifier), `licence_file`
  (where the licence text came from), `licence_sha256` (of that licence text), `generator` (a name and
  version), `generator_command` (the command line), `preprocessor` (its name and version, or `none`),
  `created` (an ISO 8601 date), `body_sha256` (of the C text), `declarations` (the count).
  Repeated, in this order after the single keys, each optional unless T2 requires it: `source_file`
  (one line per header or archive used: `<relative path> <sha256>`, at most one line per path), `macro`
  (one per macro set: `NAME=value`), `skipped` (one per declaration left out: `<name>: <reason>`) and
  `note`. The reader keeps every record, in order, as the library's provenance and refuses a malformed
  value, a repeated path, or a single key given twice.
- *Bounds (proposed; to be measured in T2).* The whole file at most 4 MiB, the C text at most
  `kMaxCDeclarationBytes` (1 MiB, the existing limit), at most 20,000 declarations, header lines at most
  256 bytes and at most 4,096 of them (the repeated `source_file` and `skipped` records
  can be many). Nesting stays at `kMaxCDeclarationNesting` (64).
- *The reader refuses* (each with a stable `typelib.` code and the line where it can be located):
  a missing or other format line; an unknown key; a single key given twice (the repeated records
  `source_file`, `macro`, `skipped` and `note` may repeat); a missing required key; a platform,
  architecture, ABI or data model outside its enum; a `pointer_size` or `long_size` other than 4 or 8;
  a data model that contradicts the ABI (LLP64 with `long_size` 8, for example); a `body_sha256` that
  does not match the C text; a `declarations` count that does not match the parsed count; a file or
  count over its bound; any C construct the parser refuses (the parser's `cdecl.` code is passed on
  with the library's line); a duplicate declaration name; a name used both as a type and as a function;
  any result that fails `TypeTable::validate`.
- *Where files live.* Bundled libraries: an install directory that does not exist yet (T1 adds the
  `install()` rule for a `typelibs/` directory, next to the existing `signatures/`). User libraries: a
  per-user directory whose path the code does not define yet; T1 picks it with the same rule the
  project path uses (to check in `src/project/project.cpp` before choosing).
- *Fuzz.* `fuzz/fuzz_typelib.cpp`, registered in the fuzz block of `CMakeLists.txt` the way `fuzz_cdecl`
  is (sanitizers, `donkey::project`). Seed corpus in `tests/fuzz/corpus/typelib/`: one valid small file,
  and one seed for each refusal above. A run of 60 s with no finding.
- *Tests.*
  - `TypeLib.ReadsAHeaderAndItsDeclarations` (unit, a hand-written fixture in `tests/fixtures/types/`).
  - `TypeLib.TypesCarryTheLibraryProvenance` (unit: every type has `TypeProvenance::Library`).
  - `TypeLib.RefusesAnUnknownFormatVersion` (negative).
  - `TypeLib.RefusesABodyThatDoesNotMatchItsHash` (negative).
  - `TypeLib.RefusesAFileOverItsBounds` (negative, file and declaration count).
  - `TypeLib.RefusesADataModelThatContradictsItsAbi` (negative).
  - `TypeLib.RefusesAVariableAndAFunctionPointer` (negative: the parser refusals, with the library line).
  - `TypeLib.ErrorsAreLocated` (the `line L, column C:` text survives).
  - `fuzz_typelib` (fuzz, 60 s clean under ASan and UBSan).
- *Done when.* The tests and the fuzz run pass on Linux x86-64 with `-Werror`; a fixture library loads
  with provenance `Library`; each refusal above has a test and a stable code; the install rule is in
  `CMakeLists.txt` and the `install` target copies the directory (checked on Linux).

**T1 report (2026-11-15).** Done. What was built and what was measured:
- `include/donkey/project/typelib.h` and `src/project/typelib.cpp`: `read_type_library` (no file
  access) and `load_type_library` (checks the file size before it reads anything). The format is
  described in [`TYPELIBS.md`](TYPELIBS.md) and in the header comment. Every refusal in the list
  above has a stable `typelib.` code, plus `typelib.carriage_return` (a CR byte: line endings must be
  LF), `typelib.record_order` and `typelib.io`. A parser refusal keeps its `cdecl.` code, and its
  `line L, column C:` names the line in the library file.
- Two choices made here. (1) `declarations` counts the body parsed with the built-in names only, so
  a library must parse on its own. It is parsed once, on its own, so the table it is read into
  cannot change what its text means; its types are then moved up to take their ids from that
  table's `next_id()`. (2) Names follow C's two name spaces: struct,
  union and enum tags share one, and typedef and function names share the other. `struct stat` next
  to the function `stat`, and `typedef struct point point`, are accepted. A typedef and a function
  with one name is `typelib.type_and_function`, also when the typedef names an untagged struct. Any
  other repeat within one name space is `typelib.duplicate_name`. The parser lists the names it
  declares with their name space (`CDeclaredName`, a new optional output of
  `parse_c_declarations`).
- Tests: 32 `TypeLib.*` tests in `tests/unit/typelib_test.cpp`, the eight named above among them, one
  for each refusal code, and one that accepts a tag and an ordinary name with one spelling. The fixture
  is `tests/fixtures/types/typelib-small.dtl` (hand-written, MIT; 18 declarations), and it loads with
  provenance `Library`.
- Fuzz: `fuzz/fuzz_typelib.cpp`, registered next to `fuzz_cdecl`. The seed corpus is
  `tests/fuzz/corpus/typelib/` (31 seeds: three valid files, an empty body, and one seed for each
  refusal; each seed was checked to reach the outcome its name gives). Review found that a fuzz build
  compiled only the harnesses with `-fsanitize`: the libraries, the parsers included, had no coverage
  instrumentation and no ASan or UBSan, for every fuzz target. A fuzz build now compiles every target
  with `-fsanitize=fuzzer-no-link,address,undefined` (`CMakeLists.txt`). With that, a 60 s run of
  `fuzz_typelib` (Clang 18, Linux x86-64) started from 9,466 coverage edges, made 76,090 runs, grew the
  corpus to 304 inputs and found nothing; `fuzz_cdecl` made 414,063 runs in 60 s and found nothing.
- Install: `cmake/DonkeyPackaging.cmake` installs `typelibs/` to `share/donkey/typelibs` (Linux and
  FreeBSD), `typelibs` (Windows) and `Donkey.app/Contents/Resources/typelibs` (the macOS app). Checked
  on Linux only: `cmake --install build/headless-linux --prefix <dir>` installs
  `share/donkey/typelibs/README.md`. No library is bundled: `typelibs/` holds a README, because the header
  sources are T2's owner decision.
- Per-user libraries: `src/project/project.cpp` has no per-user directory rule (the caller passes
  the project path), so T1 defines none. `load_type_library` takes a path, and T3 chooses where user
  libraries live.
- Builds: GCC Debug 888/888 tests, Clang Debug 888/888, GCC Release 889/889 (each with `-Werror`), all on
  Linux x86-64. The new files also pass a MinGW-w64 `-fsyntax-only -Werror` check. macOS, Windows and
  FreeBSD are covered by CI only.

**T2 — generator [owner decision].** The owner decides which header sources are allowed. This plan
does not pick one. Licences below are as I understand them and must be checked in each source before
T2 starts.

| Source | Licence (to check) | Covers | Input form | Notes |
|---|---|---|---|---|
| musl 1.2.4 headers | MIT (`signatures/PROVENANCE.md` records the MIT licence of the musl package) | libc, POSIX | C headers | The same library as the shipped signature set. Needs a C preprocessor (`gcc -E` or `clang -E`) as a build-time tool. The owner decides whether that tool is allowed in the generator. |
| Microsoft win32metadata | MIT (check the repository's licence file) | Windows API | ECMA-335 `.winmd` metadata, not C | Not C text. T2 would need a metadata reader (a new parser, with its own fuzz target and its own task), or a converter outside the repo whose output is checked by T1. |
| MinGW-w64 headers | Mixed, per file (check each file) | Windows CRT and Win32 | C headers | Each file's licence must be read. Mixed files need an owner decision. |
| glibc headers | LGPL-2.1 with exceptions (check) | glibc | C headers | Rule 4 of section 1 forbids LGPL. Only the owner can waive it. Listed so the owner sees the choice; not recommended here. |
| Linux UAPI headers | GPL-2.0 with the Linux-syscall-note exception (check) | system calls and kernel structures | C headers | Rule 4 forbids GPL. The note concerns user-space use; whether that is enough is the owner's decision. |
| FreeBSD headers | BSD-style (check per file) | FreeBSD libc | C headers | Needs a FreeBSD build target to be useful. |
| Apple SDK headers | Apple SDK licence | macOS | C headers | Excluded: AGENTS.md forbids SDK headers in the repository, and they are not an input option. |
| Hand-written declarations from public standards | Each standard's text has its own copyright (check) | libc, POSIX | Hand-written C | An option only. The owner decides whether a set written by hand from these texts is acceptable, and records the reason. |

*What each generated library records* (the provenance `T1` reads back): the source package or URL and
its version; the SHA-256 of each header or archive used; the SPDX licence and the licence file's path
and hash; the generator name and version; the command line, the preprocessor and its version, and the
macros set; the platform, architecture, ABI and data model; the creation date; and a list of every
declaration that was skipped and why (for example a variable, a function pointer, or an unknown name).
Skipped declarations are listed, never dropped quietly.

*Decisions needed from the owner before T2 starts.* (1) Which sources are allowed. (2) Whether a
preprocessor tool may run in the generator (a build-time dependency). (3) Whether a metadata reader for
`.winmd` is in scope, and under which task. (4) Whether any LGPL or GPL headers may be used, and under
what waiver. (5) Whether hand-written declarations are acceptable, and from which sources.

*Decided (owner, 2026-11-17).* (1) Permissive sources only: musl 1.2.4 headers (MIT) first, then FreeBSD headers
(BSD-style, each file's licence checked), and MinGW-w64 files whose own licence is permissive (each file checked;
a file with a mixed or copyleft licence is skipped and listed). (2) A C preprocessor (`gcc -E` or `clang -E`) may run
in the generator at build time; it is never a runtime dependency. (3) A `.winmd` reader for win32metadata (MIT) is in
scope as its own later task, with its own fuzz target. (4) No LGPL or GPL headers (glibc, Linux UAPI). (5)
Hand-written declarations are acceptable only to fill a gap a permissive source leaves, each citing the section of
the public standard it follows.

**T2 report (2026-11-17).** Done for musl, the first source the owner allowed (decision of 2026-11-17: permissive
sources only, a preprocessor at build time). What was built and measured:
- `include/donkey/project/typelib_gen.h`, `src/project/typelib_gen.cpp`: `split_c_declarations` (top-level
  declarations of preprocessed text, one line each, with the words that do not change a type dropped) and
  `make_type_library`: each candidate is appended to the kept text, and the whole text is parsed from an empty
  type table, as the reader parses the file; the candidate is kept when that parse succeeds and the names it
  declares are new. Everything else is listed as `skipped` with the reason, never dropped. An input with a
  pragma that may change a layout (`pack`, `scalar_storage_order`, or any pragma not known to change no type)
  is refused (`typelib_make.pragma`). The output is read back with `read_type_library` before it is
  returned.
- `donkey-cli typelib make` and `typelib show`. `tools/typelib/make-musl.sh` runs `gcc -E -P -nostdinc
  -D_GNU_SOURCE` on every top-level header of the `musl-dev` 1.2.4-2 package (90; `wait.h`, which only
  redirects, is left out), with each header's path and SHA-256 recorded.
- `typelibs/musl-1.2.4-x86_64-linux.dtl`: 1,563 declarations kept, 3,323 types (scalars, pointers and arrays
  included), 223 skipped and listed (variables, function pointers and other parenthesised declarators,
  `__builtin_va_list` and the `v*printf` family that uses it, function definitions, names declared again, and
  what depends on them). 104 KiB. Regenerated on Ubuntu 24.04 x86-64 with `CREATED=2026-11-18`, `musl-dev`
  1.2.4-2 and GCC 13.3.0, the output is byte-identical to the committed file (`cmp`, 2026-11-20). Kept since the C parser
  evaluates constant expressions and lays out bit-fields (below): `struct timespec` (padded with
  `int :8*(sizeof(time_t)-sizeof(long))*(1234==4321);`), `struct stat`, `sigset_t`, `fd_set`, `cpu_set_t`,
  `fenv_t`, `jmp_buf`, `sem_t` and the `pthread_*_t` types, each with GCC's size and alignment for the same
  headers. Review of #70 (2026-11-18): attributes that may change a type are no longer dropped, literals no
  longer count as delimiters, the kept text and each declaration are parsed together (so a tag named first by
  a forward reference is completed by its definition: `struct sigaltstack` and 46 other declarations are
  kept now), and a skipped record names the declarator the parser refused.
- Tests: `TypeLibMake.SplitsTopLevelDeclarations`, `TypeLibMake.KeepsWhatParsesAndListsTheRest`,
  `TypeLibMake.RefusesAnInputWithNothingKept`, `TypeLibMake.RefusesOptionsTheFormatRefuses`,
  `TypeLibMake.LiteralsAreNotDelimiters`, `TypeLibMake.TypeChangingAttributesAreNotDropped`,
  `TypeLibMake.AForwardReferencedTagIsCompletedByItsDefinition`,
  `TypeLibMake.ASkippedRecordNamesTheRefusedDeclarator`, `Types.CDeclarationsListTheNamesTheyDeclareWithTheirNameSpace`
  (a definition that completes a forward reference is listed with `completes`),
  `TypeLibMake.ShippedMuslLibraryLoads` (`puts`, `memcpy`, `strlen`, `malloc`, `open`, `fopen` as Library
  functions, `printf` variadic, `struct sigaltstack` complete with `ss_size`; `struct stat`, `struct timespec`,
  `struct itimerspec`, `sigset_t`, `pthread_attr_t`, `pthread_mutex_t`, `fd_set`, `fenv_t`, `cpu_set_t`,
  `jmp_buf` and `sem_t` at GCC's size and alignment, `st_size`, `st_atim` and `st_ctim` at GCC's offsets; and
  `pthread_create` listed as skipped for its function pointer), `cli.typelib_show_musl`.
- C parser, for the review of #70 (G05): integer constant expressions in array sizes, enumerator values and
  bit-field widths (literals typed as C11 6.4.4.1 types them, enumeration constants, `sizeof(type)` and
  `sizeof expr`, casts to integer types, the unary `+ - ~ !`, the binary `* / % + - << >> < > <= >= == != & ^ |
  && ||`, `?:`, and a comma inside parentheses where it is not evaluated, with the promotions and usual
  arithmetic conversions; the untaken side of `&&`, `||` and `?:` and the operand of `sizeof` are not
  evaluated; division by zero, bad shift counts and signed overflow are errors, and syntax outside these, such
  as `++`, `--`, `->`, assignment or a function call, is refused even where it would not be evaluated), and bit-fields laid out as the
  System V ABI lays them out (a field does not cross a unit of its type; an unnamed one pads without aligning
  the struct; width zero moves to the next unit). Tests: `Types.BitFieldsAreLaidOutAsTheCompilerLaysThemOut`
  and `Types.ConstantExpressionsFollowC` compare with GCC 13.3 on x86-64 Linux; `Types.ParserErrorsAreLocated`
  covers each new error and the nesting bound, which expressions inside `sizeof(struct { ... })` share.
- Second review of #70 (2026-11-20): a parameter list is a scope (C11 6.2.1), so a tag first named in a
  prototype is the prototype's own incomplete type, not a later file-scope definition, and an enumeration
  constant declared there no longer replaces a file-scope one after it; a definition of an outer tag inside a
  parameter list is refused (`cdecl.prototype_tag`). Enumeration constants are names (an untagged enum of
  constants is kept: the `REG_*` constants of `<sys/ucontext.h>` and 25 others), and a constant declared twice
  in one scope, or with a typedef's name, is `cdecl.redefinition`. A cast keeps its type until an operator
  promotes it (`sizeof((unsigned char)1)` is 1), a `_Bool` bit-field is at most one bit wide, `++`, `--` and
  `->` are tokens the subset refuses, a directive's `#` may follow spaces, `typelib make --char-signed` takes
  only `true` or `false`, and `make-musl.sh` records `_GNU_SOURCE=1`, the value `-D_GNU_SOURCE` defines.
  Tests: `Types.PrototypesAreScopes`, `Types.ACastKeepsItsTypeUntilAnOperatorPromotesIt`,
  `TypeLibMake.LayoutPragmasAreRefused`, `TypeLibMake.AnUntaggedEnumIsKeptForItsConstants`,
  `cli.typelib_make_rejects_a_bad_char_signed`, and new cases in `Types.ParserErrorsAreLocated`. `fuzz_cdecl`
  (clang 18, ASan and UBSan) ran 544,286 inputs in 91 s with no finding; Debug 1,024/1,024 and Release
  1,025/1,025 pass on Linux x86-64.
- Third review of #70 (2026-11-20): bit-field layout follows the library's declared ABI
  (`CDeclarationOptions::bit_fields`, from the `abi` header through `bit_field_layout`). System V x86-64
  and AAPCS64 place bit-fields alike, but an AAPCS64 record is also aligned to the type of each unnamed
  bit-field; Win64 and any other ABI refuse a bit-field (`cdecl.bitfield_abi`) instead of using the System V
  rules. An unnamed bit-field is kept as a padding field (`TypeField::padding`: no name, its bits, or for
  width zero a marker at the offset it moves to), so a trailing `int :0;` or `int :3;` counts in the size the
  type store checks; a record that the ABI aligns more than its members carries that alignment
  (`TypeDefinition::alignment`, now also for structs and unions). Project schema v8 stores `padding`
  (migration from v7: every existing member stays a member). Tests:
  `Types.BitFieldsAreLaidOutAsTheCompilerLaysThemOut` (System V x86-64, GCC 13.3) and
  `Types.Aapcs64BitFieldsAlignTheRecordToUnnamedBitFields` (aarch64-linux-gnu-gcc 13.3 run under
  qemu-aarch64) check the same 14 declarations against each compiler, with trailing unnamed bit-fields;
  `Types.PaddingFieldsAndRecordAlignmentAreChecked`, and
  `Types.PaddingAndRecordAlignmentSurviveTheProjectAndItsMigration`. The musl library text is unchanged.
  `fuzz_cdecl` now picks the bit-field rules from its first byte too; it ran 605,844 inputs in 91 s with no
  finding. Debug 1,027/1,027 and Release 1,028/1,028 pass on Linux x86-64.
- Fourth review of #70 (2026-11-20): `bit_field_layout` takes the platform too (AAPCS64 bit-fields only on
  Linux and FreeBSD; Apple arm64 departs from AAPCS64 and refuses them). A type declared inside a prototype is
  marked `TypeDefinition::local` (stored in schema v8 with the padding flag), so a later parse against the same
  table, as a second `project type add`, does not see its tag or constants at file scope. A parameter name and
  a prototype's enumeration constant hide a typedef or an outer constant in the declarators after them; a
  parameter in an array bound is `cdecl.not_constant`. A comma operator is accepted where it is not evaluated.
  Comments in the generator's input are spaces. A prototype named after a typedef or an enumeration constant is
  `cdecl.redefinition`, so the generator skips it rather than write a library the reader refuses. An empty
  record with its own alignment has a power-of-two alignment and a size of 0 or that alignment. Every schema
  step stops before its SQL when `BEGIN IMMEDIATE` fails, so a busy database is never left between versions. Tests: `Types.PrototypeScopeLastsAcrossParses`,
  `Types.ParameterNamesAndPrototypeConstantsHideOuterNames`, `Types.ACommaOperatorIsAllowedOnlyWhereNotEvaluated`,
  `Types.AMigrationThatCannotBeginChangesNothing`, `TypeLibMake.CommentsAreSpaces`,
  `TypeLibMake.BitFieldsFollowTheAbiAndThePlatform`, and new cases in `Types.PaddingFieldsAndRecordAlignmentAreChecked`.
  `fuzz_cdecl` ran 573,326 inputs in 91 s with no finding.
- CI evidence for the parser and the shipped library: the `ci` workflow passed at a28d681 (the reviewed head,
  which includes every test named above and `TypeLibMake.ShippedMuslLibraryLoads`):
  [run 44775011731](https://github.com/palaashatri/donkey/actions/runs/44775011731): Linux x86-64 and
  AArch64, macOS arm64, Windows x64 (MinGW-w64) headless, the desktop shell under Xvfb, and clang-format.
- Not done here: FreeBSD and MinGW-w64 libraries (allowed, each file's licence to be checked), the `.winmd`
  reader, and function pointers (parenthesised declarators, G05).
  Applying a library to code is T3.

**T3 — application.**

1. *Name matching.* ELF: strip a version suffix (`@VERSION` or `@@VERSION`) before matching, and keep the
   version in the record. If one name has several versions with different prototypes, apply none and
   record `ambiguous`. A `.symtab` and a `.dynsym` entry with the same stripped name are one import.
2. *PE.* Match by name. An ordinal import (`ordinal_N`) is not matched. Matching it needs the export
   name table of the DLL, which the image does not hold; that waits for a second image (G15-T2 binds by
   name only).
3. *Mach-O.* Strip one leading underscore before matching. Check the rule on a Mach-O fixture before
   relying on it.
4. *Functions identified by G09.* The library prototype goes through `apply_prototype` on the matched
   function's body, which works today. The G09 name stays; the type's provenance is `Library`.
5. *Provenance per application.* Add a `source` column (user, dwarf, pdb, library, inferred) to
   `type_applications`, with a schema migration (v8 to v9) and a test that opens a v8 project. Order:
   a user application is never replaced by a library one; a DWARF or PDB type is not replaced by a
   library one; a user edit replaces a library application.
6. *Name collisions.* A library type name that matches a user, DWARF or PDB type is a collision. The
   table is per project. `parse_c_declarations` assigns ids from `known.next_id()`, so the merge must
   remap ids. A collision keeps the existing type and records a diagnostic. A library layout is never
   applied to a pointer whose debug type has a different layout.
7. *Display.* The CLI `project type list` and `apply` show the source. The printer labels a library
   prototype the way `signature_inferred` is labelled today, with the library name and version.
8. *CLI.* A verb to load a library file into a project and one to list the libraries loaded. Final
   names are chosen in T3 and listed in the PR.

- *Tests.*
  - `TypeLib.AppliesALibraryPrototypeToAnImportedName` (unit, an ELF fixture that calls `puts`).
  - `TypeLib.VersionedNameMatchesTheUnversionedLibraryName` (unit: `memcpy@GLIBC_2.14` matches `memcpy`).
  - `TypeLib.AmbiguousVersionsApplyNothing` (negative).
  - `TypeLib.OrdinalImportIsNotMatched` (negative, a PE fixture with an ordinal import).
  - `TypeLib.UserAndDebugTypesWinOverALibrary` (unit, both orders).
  - `TypeLib.SameNameDifferentLayoutIsACollision` (negative).
  - `Types.MigratesFromSchemaV8` (unit: an older project opens; existing rows get source `user`).
  - `cli.project_type_library_apply` (CLI, a committed fixture project).
- *Done when.* The fixture ELF shows its `puts` and `memcpy` prototypes in the CLI with provenance
  `Library`; a user edit replaces the library application; the schema migration test passes; the PE
  ordinal and Mach-O checks are recorded in the PR. The R1 corpus check (G20-T1) comes later, when R1
  exists.

**T3 report (2026-11-17).** What was built:
- `include/donkey/project/typelib_apply.h`, `src/project/typelib_apply.cpp`: `merge_type_library` (library types
  join the project's table with fresh ids; a name the table already has in the same C name space keeps the
  existing type, references move to it, and the collision is listed, with `differs` when the layouts differ),
  `import_match_name` (ELF `@VERSION`/`@@VERSION` and one Mach-O underscore removed), `match_import_prototypes`
  (`ordinal_N` never matches; one name with two versions is `ambiguous`), `library_prototypes` (only function
  types of provenance Library are prototypes) and `apply_library_prototypes` (a FunctionPrototype application with
  source Library at each matched stub; an address that already has a prototype of another source keeps it, as
  `kept: user`).
- Schema v9 (v8 is T2's padding column): `type_applications.source` (existing rows become `user`) and a
  `type_libraries` table; the v9 step also repairs the two type columns an early v5 database lacks. `Project::set_type_application` never lets a
  library application replace another source, and any other source replaces a library one.
- `c_declaration` (`types.h`): a type as C (`int puts(char *)`), used by the CLI and the note.
- CLI: `project type library add <db> <library.dtl>`, `project type library list <db>`, `project type library
  apply <db> <image-id>` (refused when the project has no library, `project.no_type_library`, or a library is
  for another architecture, `project.type_library_architecture`), and `project type applications <db>
  <image-id>` (each application with its source). `decompile --project` adds `note: library prototype (musl-libc
  1.2.4): int puts(char *)` to the stub's own pseudocode.
- Sites are the functions the analysis names by an import (G24-T4): PLT stubs and PE thunks. A GOT or IAT call
  with no stub has no function to carry a prototype, so it gets none here; T4 types the call itself.
- Measured (after the review below) on six programs of Alpine Linux 3.18, whose C library is musl 1.2.4-r3,
  with their libraries extracted from the Alpine packages as the sysroot: 727 of 2,428 import stubs get a
  prototype (busybox 1.36.1-r7 313/377, sqlite3 3.41.2-r4 88/105, git 2.40.4-r0 190/241, python3.11 3.11.12-r1
  0/5 whose imports are libpython's, openssl 3.1.8-r0 68/1,562 whose imports are mostly libssl and libcrypto,
  curl 8.12.1-r0 68/138). Every other stub is `no prototype`: no musl declaration (`__stack_chk_fail`,
  `__cxa_finalize`) or another library's function. On the seven glibc binaries of `docs/AUDIT.md` none is
  applied: their imports bind to `libc.so.6`, which the musl library does not describe. (Before the review the
  apply step matched names only and gave those glibc binaries 807 of 2,725 musl prototypes; musl's and glibc's
  prototypes differ for some names, `strerror_r` among them, so that count was not evidence.)
- Tests: `TypeLib.AppliesALibraryPrototypeToAnImportedName`, `TypeLib.AUserPrototypeWinsOverTheLibraryInBothOrders`,
  `TypeLibApply.*` (merge, collisions, `VersionedNameMatchesTheUnversionedLibraryName`, `AmbiguousVersionsApplyNothing`,
  `OrdinalImportIsNotMatched`, `OnlyLibraryFunctionTypesArePrototypes`), `Types.CDeclarationPrintsCDeclarators`,
  `Types.MigratesFromSchemaV8`, and the CLI chain `cli.project_type_library_apply*`,
  `cli.project_type_applications_show_the_source`, `cli.decompile_notes_a_library_prototype`.
- Checks recorded, not done: no PE fixture has an ordinal import. Mach-O images are refused: the analysis does
  not bind their stubs to their imports.

**T3 review (2026-11-20, CodeRabbit on bef6007, 32 findings).** The apply step matched an import to a library
prototype by name alone, so the musl library gave glibc programs musl's prototypes. It now applies a prototype only
where the import is shown to bind to a file the library describes:
- Format: a repeated `provides: <file>` record (a SONAME, or a file name), first among the records; the musl
  library provides `ld-musl-x86_64.so.1` and `libc.musl-x86_64.so.1` (regenerated; its body is unchanged).
- Binding: `import_sites` binds each reference of each stub (its versions read from the dynamic symbols, not the
  stub's name) with the G24-T3 load scope, which now follows musl's loader for a program whose interpreter is
  `ld-musl-<arch>.so.1` (the C library's names are the loader; musl's search path; no cache, no preload; versioned
  references Unknown). On PE, the import's DLL. Mach-O is refused (`project.type_library_format`).
- Fit: each library records its platform, ABI, data model and `provides` (schema v9's `type_libraries`), each type
  the library that brought it (`types.library`); a prototype applies only for its own library's ABI
  (`library_misfit`), and `decompile --project` names that library, not every loaded one.
- Load: `Project::load_type_library` takes the write lock, refuses a duplicate, reads the types, merges and writes
  the types and the record in one transaction, so two loads cannot merge from one snapshot and a failed load
  leaves nothing. The merge skips prototype-local tags, treats a typedef-named record as an ordinary name, and
  compares collisions through the types they refer to.
- Also: the CLI reloads a project image with its recorded architecture and checks it; reports
  `analysis_partial`; refuses an image the project does not have; `set_type_application` fails on a read error
  instead of replacing another source's row. The parser keeps a declared-only tag incomplete across parses (no
  `sizeof` of it), sizes `long double` by the ABI (refused when unknown), refuses an enumeration constant from the
  project outside `int`, refuses a struct and a union (or enum) of one tag, and gives a typedef and a function of
  one name `cdecl.type_and_function` in both orders; parse options default to no bit-field rules, and
  `project type add` takes them from the project's images when they share one ABI. The type store refuses a
  bit-field of a non-integer type; a printed declaration spends a shared budget. The generator skips a declaration
  with an assembler label, reads its input to the end, and writes beside the output and renames.
- Tests added: `ElfLoadScope.Musl*`, `NoReturn.AMuslProgramsAbortBindsToTheLoader`, `TypeLib.ALibraryDoesNotApplyToAnotherCLibrary`,
  `TypeLib.AnUnshownProviderAppliesNothing`, `TypeLib.AppliesAWin64LibraryToPeImportThunks`,
  `TypeLib.ALoadStoresItsTypesAndRecordTogether`, `TypeLib.ReadsProvidesRecords`, `TypeLib.DeclarationOptionsFollowTheAbi`,
  `TypeLibApply.CollisionsCompareTargetsAndMemberTypes`, `TypeLibApply.PrototypeTagsDoNotCollide`,
  `TypeLibApply.ATypedefNamedRecordIsAnOrdinaryName`, `TypeLibApply.TheMatcherNeedsLibraryProvenance`,
  `TypeLibMake.AnAssemblerLabelIsSkipped`, `Types.ATagOnlyDeclaredStaysIncompleteAcrossParses`,
  `Types.LongDoubleFollowsTheTarget`, `Types.AWideEnumConstantIsNotNarrowed`, `Types.TagsOfDifferentKindsShareOneNameSpace`,
  `Types.ABitFieldNeedsAnIntegerType`, `Types.APrintedDeclarationIsBounded`, and the CLI tests
  `cli.project_type_library_apply_refuses_another_c_library`, `..._refuses_mach_o`,
  `cli.project_type_applications_refuses_a_missing_image`, `cli.project_type_add_*_bit_fields_*`. The fixture
  `tests/fixtures/loadscope/musl` (a program linked with musl-gcc, and a stand-in loader) is described in its
  PROVENANCE.

**T3 review, second round (2026-11-20, CodeRabbit on 93ea0ad, 19 findings).**
- No-return binding: a file merely named `libc.so` is no longer the C library; the load scope marks the object
  it found as musl's loader (`ElfScopeLibrary::musl_loader`), and that is the evidence
  (`NoReturn.AFileNamedLibcSoIsNotTheCLibrary`, a glibc program needing a returning `libc.so`).
- musl search: tests for the path file (`:` and line ends), its default directories, an unreadable path file, a
  library with a version table, and a dlopen scope (`ElfLoadScope.MuslSearchesItsPathFileOrItsDefaultDirectories`,
  `MuslDoesNotBindIntoAVersionedLibrary`, `MuslDlopenSearchIsNotKnown`; fixtures in `tests/fixtures/loadscope/musl`).
- Merge: a library type that depends on a collision that differs is not added (`dependent`); two libraries keep
  their own prototype of one name, and the apply step takes the first whose library fits and provides the import's
  file; collision comparison visits each pair once per query under a budget.
- Apply: imports by ordinal come from the PE import directory, not the `ordinal_` name prefix; a 32-bit image
  (ELF x32 included) has no library ABI; a prototype another connection wrote meanwhile is reported `kept`.
- Storage: a migration step re-reads the version under the write lock and skips what another connection did;
  loads roll back on an exception from the merge; `project type add` reads, parses and writes in one transaction
  (`Project::update_types`); a type store layout of a declared-only record is refused (`type.incomplete`).
- Generator: every declaration of an assembler-labelled name is skipped; `typelib make` writes to a file it
  creates exclusively under a random name. CLI refusal tests check the exit status (`cmake/checks/expect_refusal.cmake`).
- Not done here: a per-user library directory (the caller passes the path), the desktop app, and typed call
  arguments (T4, after G21).

**T3 review, third round (2026-11-21, CodeRabbit on de2f6d4, 14 findings).**
- musl search, checked against musl 1.2.4's `ldso/dynlink.c` (`load_library`, `fixup_rpath`, `path_open`): the path
  file is found beside the loader's own directory; RUNPATH and RPATH split on line ends too; a list with a `$`
  token other than $ORIGIN is ignored whole; a relative entry (of a search list, the path file or a needed name with
  a `/`) is Unknown; a needed name's tokens are not expanded (`ElfLoadScope.MuslSplitsARunpathOnLineEnds`,
  `MuslIgnoresARunpathWithAnotherToken`, `MuslPathFileRelativeEntryIsNotKnown`,
  `MuslReadsThePathFileBesideItsOwnDirectory`; two new fixtures). Later in the round: the search stops at the
  first file musl opens, so a file of the name that is not a library is Unknown (`MuslStopsAtTheFirstFileItOpens`),
  and the path file ends at a NUL (`MuslPathFileEndsAtANul`).
- Storage: `Project::write_transaction`; `set_type_application` checks and writes in one, and
  `apply_library_prototypes` reads the table and writes every prototype in one, so a candidate is checked against
  the table its id is written into. A type library field with a NUL is refused. The migration race test uses a
  hook at the lock request instead of a sleep.
- PE: a thunk's DLL and ordinal flag come from the IAT slot it jumps through (`Function::import_slot`), not its name.
- Merge: collision comparison stops at a depth of 128 (frame sizes measured for GCC and Clang, x86-64 and AArch64) (`CollisionComparisonDepthIsBounded`). Generator: a tag
  named like an assembler-labelled function is kept (`ATagNamedLikeALabelledFunctionIsKept`).
  `expect_refusal.cmake` rejects a crash or timeout.
- Kept as it is: a v8 struct or union with no size and no members becomes incomplete in v9. v8 stored a
  forward declaration and a completed empty record (a GNU extension; ISO C has no empty struct) the same way, so
  the migration cannot tell them apart; incomplete only refuses to measure it, while complete would give a forward
  declaration a size of 0. Such a record stays incomplete: a later `project type add` of its body is refused as a
  redefinition, since completing a stored forward declaration in a later parse is not supported yet.

**T4 — typed arguments at calls (needs G21-T2 and the G21 ABI tables).**

- *What G21 must give.* `call_arguments` in ABI order and the result `dest`, for a direct call
  (G21-T2 is PARTIAL: integer arguments and result, same-image callees, System V, Win64 and
  AAPCS64). Three things G21 does not
  yet give: (a) a call signature built from an `IrPrototype`, not from a lifted callee; (b) a signature
  source enum in place of the `signature_inferred` bool, with values inferred, debug, type and library;
  (c) an argument register table for each ABI in use. Same-image PE calls have a Win64 table since
  G21-T2 for Win64, but the library-prototype path below stays unresolved on PE until it has one too.
- *How a library prototype drives a call.* The argument count comes from the prototype's fixed
  parameters, not from register use. Each argument's width and class come from the prototype. The
  operands are the ABI registers in order. Floating-point arguments wait for G21's floating-point step.
  A register the caller reads for its own use is not evidence of an extra argument. An argument
  register beyond the prototype's parameters that the caller writes before the call and never reads
  afterwards is only a possible mismatch, not proof: the write can be dead code that the callee does
  not read either. The prototype is applied as written, the call prints its arguments, the write is
  reported as a possible mismatch (with its address), and the caller stays Partial as every caller of
  an import does. Nothing in this check changes a prototype.
- *Import calls.* `lift_call` (`src/ir/lift.cpp`) sees only the call target address. The import name comes
  from `plt_stub_imports` (`include/donkey/binary/plt.h`), which cfg.cpp already uses (`cfg.cpp` line
  986). T4 passes that name into the lifter for calls through a PLT stub. A call through a register
  loaded from a GOT slot stays unresolved (G15-T2 says so).
- *Verification of an import call.* The interpreter runs same-image callees only. An import has no body
  here, so the caller of a library call cannot be checked by execution, and the rule in section 1
  (Complete means executed and compared) keeps its caller Partial. The arguments are printed and
  labelled. The plan leaves the way to check the prototype open; the options are for the T4 spike:
  (1) run the real program under the Linux debugger (G14) and compare the argument registers at each call
  with the prototype's arity and widths; (2) compare the prototype with the debug information of an
  unstripped build of the same library version; (3) no check: the call stays labelled Partial. Option
  (3) is what the code does by default. The owner decides whether options (1) or (2) are wanted.
- *Varargs.* A variadic prototype (`printf`) gives its fixed parameters. G21-T4 reads the arguments
  of a constant format string and adds the integer ones after the fixed part; otherwise the call's
  argument list is the fixed part, and the call stays Partial.
- *Tests.*
  - `Ir.LibraryPrototypeSuppliesTheArgumentsOfAnImportCall` (unit, hand-built IR and a PLT stub fixture).
  - `Ir.ImportCallNamesItsTargetThroughThePltStub` (unit).
  - `Ir.VariadicPrototypeLeavesTheCallPartial` (unit).
  - `Ir.LibraryCallerStaysPartial` (unit: the caller of an import is Partial).
  - `Ir.UnreadArgumentRegisterWriteIsReportedAsAPossibleMismatch` (the caller sets `rdx` just before
    calling a one-parameter function and never reads it: the prototype is applied unchanged and the
    write is reported, not treated as an argument).
  - `Ir.DeadArgumentRegisterWriteDoesNotChangeTheCall` (a dead `rdx` write before a call to a
    one-parameter function that does not read `rdx`: the printed call has one argument, the report
    says "possible mismatch", and nothing else changes).
  - `Ir.CallerReadOfAnArgumentRegisterIsNotAnExtraArgument` (the caller reads `rdx` for its own use around
    a call to a one-parameter function; the prototype is applied, no contradiction).
  - `DecompilerCorpus.LibraryCallsAreLabelledAndNotComplete` (oracle: the call prints with its
    arguments, and the caller is not Complete).
  - `cli.decompile_prints_library_arguments` (CLI, the ELF fixture of T3).
- *Done when.* The unit and CLI tests pass; every corpus result that was Complete is still Complete and
  equal to the compiled code; the import-call verification option chosen by the owner is recorded; no
  import caller is Complete unless the owner has accepted a different rule in writing.

**T4 report (2026-11-21).** A direct call to an import stub with a library prototype application, on x86-64
System V (ELF and Mach-O), passes `rdi` to `r9` as wide as the prototype's integer, enum and pointer
parameters (at most six: a prototype with a seventh, which goes on the stack, is not used), and returns
in `rax`; a result typedef'd to void is void; it prints as `rax = puts(rdi); /* prototype from musl-libc 1.2.4 */`.
The import is not executed, so the caller stays Partial (section 1). A variadic call passes its fixed part
and is Partial; since G21-T4 it also passes the integer arguments of a constant format string (the
G21 block above). An argument register past the prototype that the block writes and does not read before
the call is noted as a possible mismatch, never taken as an argument. A call with an executable C library
model (G21-T7) is run from the model instead. PE and a prototype with a non-integer parameter or
result take no prototype. AArch64 direct calls and tail calls given a prototype take up to the eight
argument registers, a variadic one its fixed arguments only, and the caller stays Partial
(`Ir.AArch64LibraryPrototype*`); arguments on the stack are not read. Measured on six Alpine 3.18 (musl 1.2.4) programs, whose 727 stubs get a
prototype (T3): 14,656 calls in 3,795 of 13,407 functions print one (busybox 2,876, curl 689, git 9,538,
openssl 581, sqlite3 972; python3.11's twelve functions call libpython only), with 80 possible-mismatch
notes. The glibc audit binaries get none, as no glibc library is shipped. Not done: the check of a
prototype against the program's behaviour (options (1) and (2) above, an owner decision), GOT calls
without a stub, stack arguments (a seventh integer parameter), AArch64 and Win64 argument tables,
floating-point and struct arguments.

**Pitfalls.**
- Never copy an IDA type library, a Ghidra data type archive or a `.winmd` file into the repository.
  Generate from a source whose licence is allowed, and record the source's version and hash.
- Record the header version in every library. A library built from a different version of the same
  headers gives a different body hash, and the reader must refuse a body that does not match.
- A wrong prototype must fail a check, not print plausible code. For a function with a body, the check
  is the oracle. For an import, it is the option the owner picks in T4.
- ABI differences: LP64 (Linux, macOS) and LLP64 (Windows) differ in `long`; `char` is signed on
  x86-64 and Apple arm64 but not on Linux AArch64 (`CDeclarationOptions::char_is_signed`). Windows x64
  and System V pass arguments in different registers. A library must carry its data model and ABI,
  and the reader must refuse a mismatch with the target.
- A type library is a per-project table. A library type must not change a user, DWARF or PDB type.
- Keep the ELF version suffix out of the library's names; keep it in the provenance.

### G23 Unwind tables and exception handling (P1)

**Why.** `.eh_frame` and `.pdata` give the exact start and length of almost
every function in a stripped binary. Exception tables give the `try` and
`catch` regions. Both reference tools read them.

**Donkey today.** `src/binary/eh_frame.cpp` reads the FDE ranges of ELF `.eh_frame` (CIE
versions 1, 3 and 4; the pointer encodings the FDEs use) and `src/binary/pdata.cpp` the PE x64
RUNTIME_FUNCTION entries, skipping chained ones; both seed function starts, and a table that cannot
be read in full makes the analysis Partial with a diagnostic (T1 done, T2 partial). The FDE's LSDA
pointer is kept too, and `src/binary/lsda.cpp` reads the call-site table of `.gcc_except_table`
(T4 partial: landing pads seed functions and become CFG edges; the action and type tables are not
interpreted and the IR does not model exceptions). `src/binary/xdata.cpp` reads the x64
UNWIND_INFO records, their chains, and the SEH and `__CxxFrameHandler3` handler data (T5). CFI
programs and ARM64 unwind data are not read (T3). Baseline
([`AUDIT.md`](AUDIT.md)): before T1, recall against the FDE starts was 33.0% (`python3.12`) to
88.5% (`bash`); it is now 100%, which shows the seeds are read, not that discovery works without
them.

**Tasks.**

- **T0.** Task-level plan.
- **T1.** `.eh_frame` and `.eh_frame_hdr`: CIE and FDE records as function
  ranges with provenance. Bounded and fuzzed. Oracle: `readelf
  --debug-dump=frames`.
- **T2.** PE x64 `.pdata` and `.xdata` (`RUNTIME_FUNCTION`, `UNWIND_INFO`,
  chained entries), then the ARM64 forms. Oracle: `llvm-readobj --unwind`.
- **T3.** Mach-O `__unwind_info` and `LC_FUNCTION_STARTS`.
- **T4.** The Itanium LSDA (`.gcc_except_table`): landing pads become CFG
  edges, and the decompiler marks the protected region. The result stays
  Partial until the handler semantics are modelled.
- **T5.** MSVC C++ exception data and SEH scope tables.

**Done when.** G24-T1 shows the gain in function-start recall on stripped R1
binaries, and a C++ fixture with `try`/`catch` shows its regions.

#### G23-T0 task-level plan (written 2026-11-17, before any T3 code)

Checked against: `src/binary/macho.cpp` (the load commands it reads: `LC_SEGMENT`/`LC_SEGMENT_64`,
`LC_UUID`, `LC_MAIN`, `LC_UNIXTHREAD`, `LC_SYMTAB`; every other command is skipped by its size),
`src/binary/eh_frame.cpp` and `src/binary/pdata.cpp` (T1, T2: bounded readers with a record limit and a
malformed count), and `src/analysis/analysis.cpp` (unwind starts become seeds with the `from_unwind`
provenance; a table not read in full makes the analysis Partial with a diagnostic).

**T3 — Mach-O function starts and compact unwind.** Two readers, in this order.

1. *`LC_FUNCTION_STARTS`* (load command 0x26, a `linkedit_data_command`: `dataoff`, `datasize`). The
   loader records the table's file range on the image after checking that it lies inside the file
   (`macho.bad_function_starts` otherwise; a second such command is refused too). A new reader,
   `read_function_starts` in `src/binary/function_starts.cpp`, decodes the ULEB128 deltas: the first is
   the offset from the start of the `__TEXT` segment (the segment with file offset 0), each later one
   from the previous start; a zero delta or the end of the data ends the list (the linker pads with
   zeros). A ULEB128 longer than 10 bytes or past 64 bits, a start outside `__TEXT`, and more than 2^20
   entries are refused with stable codes (`function_starts.*`). On 32-bit ARM the low bit (Thumb) is
   cleared from each start. A fuzz target (`fuzz_function_starts`) runs the reader on raw bytes.
   *Analysis:* each start inside an executable section is a seed with a new provenance,
   `from_function_starts` (the linker's table, not an unwind record), shown by `functions --json`. A
   table that cannot be read makes the analysis Partial with the reader's diagnostic.
   *Fixture:* `tests/fixtures/function_starts/`: a C file whose two static functions are reached only
   through a pointer table in data, built for x86-64 and arm64 with clang 18 and `ld64.lld` 18, then
   stripped with `llvm-strip`, so only the table names them. *Oracle:* `llvm-objdump --macho
   --function-starts`.
   *Tests:* `FunctionStarts.MatchTheOracle` (both fixtures, every address), `FunctionStarts.RefusesBrokenTables`
   (an overlong ULEB128, a start past `__TEXT`, the entry limit, a range outside the file),
   `Analysis.MachOFunctionStartsSeedAStrippedBinary` (all four functions found and marked; one without
   the table), `cli.functions_marks_function_starts`.
   *Measurement:* functions found on the stripped fixtures before and after, and recall against the
   table on `tests/fixtures/dsym/dbg`.
2. *`__TEXT,__unwind_info`* (compact unwind, version 1): the header (common encodings, personalities,
   index array), the first-level index (function offset, second-level page offset, LSDA index offset),
   regular second-level pages (kind 2: function offset and encoding per entry) and compressed pages
   (kind 3: a 24-bit offset from the index entry's function offset and an 8-bit encoding index).
   Every page and entry is checked against the section; the counts are bounded by the page size. Each
   entry's function offset is a start; the encodings (frameless, frame-based, DWARF) are kept for later
   use and not interpreted here. Starts become seeds with the `from_unwind` provenance, as `.eh_frame`'s
   do. Oracle: `llvm-objdump --macho --unwind-info`. Fuzz target `fuzz_unwind_info`. The measurement
   is the agreement with `LC_FUNCTION_STARTS` on the same fixtures (both should name the same starts;
   any difference is listed).

**T4 — Itanium LSDA** (refined and implemented 2026-12-08; PARTIAL). The CIE augmentation `L`
gives each FDE's LSDA pointer, which `EhFrameFunction::lsda` now keeps (the T1 reader skipped
it). `src/binary/lsda.cpp` reads `.gcc_except_table` at that address (`read_lsda`,
`read_lsda_of_image`): the header (LPStart and TType encodings and pointers, the call-site
encoding), then the call-site table (start, length, landing pad, action), bounded by the section
and by the table length, with a call-site limit. The action and type tables are skipped, not
interpreted. The analysis attaches every call-site range to the function of its FDE
(`Function::exception_ranges`) and seeds each landing pad as a function of its own
(`from_exception_handler`), so handler code is reached and lifted. The CFG adds a `LandingPad`
edge from each call inside a range to its pad. The decompiler marks each such call
(`/* may throw: landing pad 0x... */`), notes the protected range, and never reports the function
Complete: "exception handling is not modelled". A handler's own function is Partial too.
Fuzzed by `fuzz_lsda`. Owner decision: whether a function with landing pads can ever be
Complete (the implemented default is no).

**T4 report (2026-12-08).** What was done is in the refined outline above. The oracle fixture is
the committed `tests/fixtures/rtti/hierarchy-aarch64-nopie` (C++ with destructor cleanups, GCC
13.3 AArch64, `-O0`): its one FDE with `zPLR` data is `use_hierarchy` at 0x400a84, and
`readelf --debug-dump=frames` prints `Augmentation data: 3b 00 00 00` for it; the pointer field is
at 0x4012e9 by the record layout, and 0x4012e9 + 0x3b = 0x401324, the start of
`.gcc_except_table`. Its 15 bytes (`ff ff 01 0b ac 01 20 8c 02 00 ac
02 04 00 00`) were decoded by hand: LPStart and TType omitted, uleb128 call sites, the table 11
bytes long, with one protected range 0x400b30..0x400b50 whose landing pad is 0x400b90 (the
destructor cleanup that ends in `_Unwind_Resume`), and one range 0x400bb0..0x400bb4 (the
`_Unwind_Resume` call) with no pad. That is 1 landing pad and 2 call-site entries with code in
them (plus the terminator), both checked against the disassembly of the function with Donkey's own
AArch64 disassembler, since this host's binutils cannot disassemble AArch64. No ELF x86-64
`try`/`catch` fixture was built here: the MinGW-w64 GCC of this host uses SEH (`.pdata`/`.xdata`,
no `.gcc_except_table`), so T5 is its form. Tests: `Lsda.ReadsTheFixtureCallSites`,
`Lsda.ReadsLPStartTTypeAndUlebCallSites`, `Lsda.ReadsUdata4CallSites`,
`Lsda.AnOmittedLPStartUsesTheFunctionStart`, `Lsda.EmptyTableHasNoCallSites`,
`Lsda.RefusesTruncatedTables`, `Lsda.RefusesEncodingsItCannotFollow`,
`Lsda.RefusesMoreCallSitesThanTheLimit`, `Lsda.RefusesAPointerSizeThatIsNeitherFourNorEight`,
`Lsda.AnImageWithoutTheLsdaAddressRefusesIt`, `Lsda.ReadsABigEndianTable`,
`EhFrame.ReadsTheLsdaPointerOfAnFde`,
`EhFrame.AnLsdaEncodingTheReaderCannotFollowKeepsTheRangeAndIsCounted`,
`EhFrame.FixtureFdeLsdaMatchesTheExceptTable`, `Cfg.LsdaCallSitesGiveLandingPadEdges`,
`Ir.LsdaLandingPadFunctionStaysPartial`, and `cli.decompile_marks_the_landing_pad`.
`fuzz_lsda` is in the fuzz section with two seed inputs (`tests/fuzz/corpus/lsda/`); this host has
no Clang, so it was not run here. Not done: the handler is lifted as its own function, not merged
into the function that protects it (the IR has no exception edges); catch clauses are not named
(the action and type tables are not read); a call-site range whose FDE start is not a seeded
function is not attached; 32-bit and big-endian LSDA are unit-tested on synthetic bytes only.

**T5 - Windows x64 exception data** (refined and done for x64, 2026-12-08). The reader is
`read_xdata_of_image` (`src/binary/xdata.cpp`, `include/donkey/binary/xdata.h`), fed by
`PdataReadResult::directory`, which now keeps every RUNTIME_FUNCTION entry (chained ones included)
with its UNWIND_INFO RVA.

1. *UNWIND_INFO.* Version 1 and 2, the flags, prolog size, frame register and offset, and every
   unwind code with the extra slots of its operation (PUSH_NONVOL, ALLOC_SMALL/LARGE, SET_FPREG,
   SAVE_NONVOL(_FAR), SAVE_XMM128(_FAR), PUSH_MACHFRAME; an unknown operation stops the code array
   and makes the record malformed). A CHAININFO record names a RUNTIME_FUNCTION; the chain is
   followed up to 32 links with loop detection, and the codes of every link are reported in chain
   order. A handler flag gives the handler RVA; the language data follows it.
2. *Language data.* The handler is named through a symbol or a short jump thunk to an import slot
   (`jmp [rip+disp]`, `jmp rel32`). `__C_specific_handler`: the scope table is inline at the
   handler data field - count, then {begin, end, handler, jump} RVAs - and a record is kept only
   when begin < end, both lie inside the function, and both targets are in executable sections.
   `__CxxFrameHandler3`: the field holds a pointer to a FuncInfo shared by the function and its
   funclets (magic 0x19930520/21/22); the try block map, each block's handler array (adjectives,
   TypeDescriptor RVA and its decorated name, catch object, handler funclet, frame), and the
   IP-to-state map are read. `__CxxFrameHandler4` (2026-12-22): decoded when the handler name proves
   FH4 — 1-byte `FuncInfo4` header (rejecting reserved bit 7), optional `bbtFlags`, optional
   `dispUnwindMap` (validated if non-zero), optional `dispTryBlockMap`, `dispIPtoStateMap`,
   1..5-byte compressed unsigned integers (bounds-checked via `donkey/core/checked.h`),
   `TryBlockMap4` (rejecting `tryLow > tryHigh` or `> INT32_MAX`), `HandlerMap4` (adjectives,
   TypeDescriptor RVA/name, catch object offset, handler RVA validated executable, `contIsRVA` and
   0..2 continuation addresses; reserved mode 3 stops as incomplete), and contiguous or separated
   (`SepIPtoStateMap4`) delta-encoded IP-to-state maps (state stored as `state + 1`, capped by
   `ExceptionBudget`). A FuncInfo found only by magic 0x19930522 (no handler name) is still left
   undecoded, because FH3 and FH4 share that magic; the 0x19930520/21 magics, which predate FH4,
   still decode. An unknown personality (GCC's LSDA on MinGW, for example) is left as unknown data.
3. *Analysis.* After the CFG walk, each call inside a protected region gets an `ExceptionHandler`
   CFG edge to the handler funclets: the SEH filter and `__except` body, or every C++ catch whose
   try state range holds the call's state. The analysis stays Partial with
   `analysis.exception_handling_not_modelled`, and an unreadable table gives
   `analysis.xdata_incomplete`: handler semantics (unwinding, catch matching) are not modelled.

*Fixtures.* `tests/fixtures/windows_exceptions/{seh_fixture.c,cpp_fixture.cpp}` (own source),
built with MSVC 19.44 into `tests/fixtures/binaries/windows-exceptions-{seh,cpp,cpp-fh4}-x64.exe`;
the README has the command lines and the expected addresses.

*Oracle and cross-check.* `llvm-readobj` is not installed on the build machine, so every
UNWIND_INFO field was compared with `dumpbin /unwindinfo`; the language data (which dumpbin does
not print) was decoded and checked against the disassembly (scope ranges inside the function,
every handler target a .pdata start or an instruction) and the RTTI TypeDescriptor.

*Tests.* `Xdata.ReadsTheUnwindInfoOfTheSehFixture`, `Xdata.ReadsAScopeTableWithSeveralRecords`,
`Xdata.ReadsTheFuncInfoOfTheCppFixture`, `Xdata.ReadsTheFuncInfo4OfTheCppFh4Fixture`,
`Xdata.AnalysisLinksFh4CatchHandlersAsEdges`, `Xdata.NonPeImageYieldsNothing`,
`Xdata.FollowsAChainedUnwindRecord`, `Xdata.RefusesAChainedUnwindLoop`,
`Xdata.RefusesACodeArrayPastTheSection`, `Xdata.AnalysisLinksHandlerFuncletsAsEdges`,
`Xdata.AnalysisLinksCatchHandlersAsEdges`, `Xdata.UnnamedSharedMagic22FuncInfoIsNotDecoded`,
`Xdata.UnnamedMagic20FuncInfoStillDecodes`, `Xdata.Fh4HandlesSeparatedIpMapAndContinuationModes`,
`Xdata.Fh4RefusesMalformedTruncatedAndReservedInputs`.
`fuzz_xdata` runs the reader over a parsed image (corpus: the three fixtures).

*Measured.* The SEH fixture's `seh_protected` (0x140001018) has one scope record
0x14000101c-0x140001027 with filter 0x140001c46 and body 0x140001027; the analysis adds both as
`ExceptionHandler` edges from the call at 0x14000101c. The C++ fixture's `catcher`
(0x140001000) has one try block (states 0-0) with a `MyError` catch at 0x140001ca6 and a
catch-all at 0x140001cca; the call at 0x14000100d gets both as edges. The FH4 fixture's `catcher`
(0x140001000) decodes with the same try block (states 0-0, catch state 1), `MyError` catch at
0x140001ca6 (`adjectives=9`, `catch_object_offset=0x20`) and catch-all at 0x140001ccd
(`adjectives=0x40`), and IP entry `0x140001004 -> state 0`; the call at 0x140001004 gets both as
`ExceptionHandler` edges (`dec` 2->3, `undec` 1->0). Every UNWIND_INFO field agrees with
`dumpbin /unwindinfo`. On Windows System32 DLLs (`read_xdata_of_image`, 2026-12-22): 0 malformed
across all 12 checked DLLs, and `10,806/10,806` named `__CxxFrameHandler4` functions decoded
cleanly with 0 incomplete and 0 invalid records (`1,091` try blocks, `1,251` catches, `17,259`
IP-to-state entries): `msvcp140.dll` 434/434 (dec 6->440, undec 604->170),
`msvcp140_atomic_wait.dll` 11/11 (dec 4->15, undec 11->0), `concrt140.dll` 229/229 (dec 9->238,
undec 259->30), `d3d11.dll` 3,555/3,555 (dec 94->3,649, undec 4,287->732), `combase.dll` 9/9
(dec 117->126, undec 1,566->1,557), `shell32.dll` 2,082/2,082 (dec 16->2,098, undec
10,798->8,716), `windows.storage.dll` 4,486/4,486 (dec 17->4,503, undec 14,823->10,337).
`ucrtbase.dll` keeps 8 unnamed `0x19930522` handlers undecoded; `ntdll.dll`'s 1,001 undecoded
handlers carry no imported `__CxxFrameHandler4` name (so they stay `Unknown`).

*Fuzzing.* `fuzz_xdata` is the libFuzzer target. libFuzzer is not installed on this Windows host
(no clang), so the same harness body was driven locally by a mutation loop over four PE fixtures
(the three exception fixtures and `pdata-pe-x86_64.dll`): 200,004 runs originally and 50,000 runs
after FH4 decoding, clean. The first run found a real bug (a .pdata entry with UNWIND_INFO RVA 0
was reported as a function with version 0), now fixed. Clang CI runs `fuzz_xdata` separately.

*Not done:* unnamed `__CxxFrameHandler4` (shared magic `0x19930522` or non-imported handlers),
FH4 destructor unwind-map entries (`UWMap4` actions are not decoded), ARM64 unwind data (T2), the
version 2 epilog/spare unwind codes (the epilog code is read, not interpreted), and modelling the
handlers (so the functions stay Partial).

**Order and status.** T3 part 1 first (smallest, and the only start table a stripped Mach-O
executable keeps besides compact unwind), then part 2, then T4, then T5. T1 is DONE and T2 PARTIAL
(chained entries skipped, `.xdata` not read); T2's `.xdata` part belongs with T5.

**T3 report, part 1 (2026-11-17).** `LC_FUNCTION_STARTS` done as planned. The loader records the
table's range (`BinaryImage::function_starts_offset`, `_size`; the fat slice's offset added; a table
outside the file or a second command is `macho.bad_function_starts`). `read_function_starts`
(`src/binary/function_starts.cpp`) decodes it with the bounds of the plan; the analysis seeds each start
and marks it `from_function_starts`, shown by `functions --json`. Measured: on the stripped fixtures
(`tests/fixtures/function_starts`, x86-64 and arm64) Donkey found 1 function of 4 before (the entry) and 4
of 4 after, every start equal to `llvm-objdump --macho --function-starts`; on `tests/fixtures/dsym/dbg`
(not stripped) both starts were already found and now also carry the mark. `fuzz_function_starts`: 60 s,
10.4 million runs, clean. Tests: `FunctionStarts.MatchTheOracle`, `FunctionStarts.AnImageWithoutATableHasNoStarts`,
`FunctionStarts.DecodesDeltasAndStopsAtZero`, `FunctionStarts.RefusesBrokenTables`,
`FunctionStarts.LoaderRefusesATableOutsideTheFile`, `Analysis.MachOFunctionStartsSeedAStrippedBinary`,
`cli.functions_marks_function_starts`. Not checked: a 32-bit ARM image (the Thumb bit is cleared by
the rule, on synthetic bytes only) and an Apple-linked binary (the fixtures are LLD's).

**T3 report, part 2 (2026-11-21).** `__TEXT,__unwind_info` was done as planned, with one correction to the
plan: the linker folds a run of adjacent functions that share an encoding into one entry, so an entry's function
is always a start, but not every start has an entry. Compact unwind is therefore a subset of
`LC_FUNCTION_STARTS`, not the same list.

The reader is `read_unwind_info` (`src/binary/unwind_info.cpp`). It reads the header, the common encodings, the
first-level index with its final sentinel, and regular (kind 2) and compressed (kind 3) second-level pages. Every
array, page and entry is checked against the section before it is read. A structural fault refuses the whole
section with a stable code, and the analysis is then Partial with that diagnostic. The faults are:

- `unwind_info.bad_header`: a wrong version, or a header too short;
- `unwind_info.outside_section`: data that lies outside the section;
- `unwind_info.bad_index`: no final sentinel, offsets that decrease, a page missing, or a range that wraps;
- `unwind_info.bad_page`: an unknown page kind, or an entry outside its index range;
- `unwind_info.bad_encoding_index`: an encoding index that names nothing;
- `unwind_info.unsorted`: entries out of order;
- `unwind_info.too_many`: more than 2^20 entries.

Each entry's start becomes a seed with the `from_unwind` provenance, except an entry whose encoding has `UNWIND_IS_NOT_FUNCTION_START`, which marks a range inside a function, as `.eh_frame` and `.pdata` starts do. The
encodings are kept and not interpreted.

Measured on new fixtures (`tests/fixtures/unwind_info`, x86-64 and arm64, clang 18 and `ld64.lld` 18, linked with
`-no_function_starts` and stripped):

- Before, Donkey found 3 of the 6 functions, the ones reached by a call or as the entry. After, it finds 6 of 6,
  and every entry and encoding equals `llvm-objdump --macho --unwind-info`.
- On the `LC_FUNCTION_STARTS` fixtures, the one entry of each image (all four functions there share an encoding)
  is one of the table's starts.
- `fuzz_unwind_info` ran for 60 s, 12.7 million runs, clean.

Tests:

- `UnwindInfo.MatchTheOracle`
- `UnwindInfo.EntriesAreASubsetOfTheFunctionStarts`
- `UnwindInfo.AnImageWithoutTheSectionHasNoEntries`
- `UnwindInfo.ReadsRegularAndCompressedPages`
- `UnwindInfo.AnIndexWithOnlyTheSentinelHasNoEntries`
- `UnwindInfo.RefusesBrokenSections`
- `UnwindInfo.RefusesAWrappingRange`
- `UnwindInfo.AnIsolatedLoadGivesTheSameEntries`
- `UnwindInfo.AgreesWithFunctionStarts`
- `Analysis.MachOUnwindInfoSeedsAStrippedBinary`
- `cli.functions_marks_unwind_info`

Not checked:

- A regular page in a linked image. LLD writes compressed pages only, so the regular form is tested on synthetic
  bytes.
- An Apple-linked binary.
- The DWARF-mode encodings' `__eh_frame` FDEs. The Mach-O `__eh_frame` is not read yet.

Found on the way, and not fixed here: the stripped Mach-O fixtures list a function at the image base
(0x100000000), the Mach-O header, both before and after this change.

### G24 Analysis of stripped binaries (P0)

**Why.** Finding the functions of a stripped binary is the core of both
reference tools. Everything else works on what this step finds.

**Donkey today.** `src/analysis/analysis.cpp` seeds functions from the entry
point, exported function symbols, call targets and the unwind tables (G23-T1, T2). A walk stops
at a jump or a fall-through into another function's start and at an import stub (T2 partial), and
its traversal work is bounded. There is no prologue scan, no no-return analysis, no thunk
classification and no stack-depth analysis, so a binary without unwind tables gets the first three
seed sources only. On the stripped own CLI, recall against its symbols is 99.9% with 99.9%
precision ([`AUDIT.md`](AUDIT.md), "Function starts at `6af21ee`").
Baseline ([`AUDIT.md`](AUDIT.md)): function-start recall 85.8% on the stripped own CLI against
its symbols (precision 100.0%); against `.eh_frame` entries, 68.0% on the stripped CLI, and
33.0% to 88.5% on the system binaries, with precision 98.9% to 100%.

**Tasks.**

- **T0.** Task-level plan.
- **T1 [ground truth].** The measurement: for each R1 program, compare the
  function starts found in the stripped binary with the symbols and DWARF of
  the unstripped one. Report precision and recall, and ratchet them in CI.
- **T2.** More seeds, most reliable first: unwind tables (G23), code
  addresses stored in data and relocations (function-pointer tables, vtables,
  `.init_array`), tail-call targets, and prologue patterns last. A function
  found by a heuristic carries that provenance.
  *Gap starts (x86 and x86-64, ELF and PE; done 2026-12-07).* After the first graph is built, code that no function
  reaches becomes a start (`Function::from_gap`, `AnalysisOptions::gap_function_starts`) when it is in
  `.text`, follows a return, a trap or (16-aligned) an unconditional jump with only padding
  between, opens with `endbr64`, `push` or `sub rsp`, is outside every unwind-table range, is not
  the target of any jump, and runs to a terminator in 4,096 bytes of valid instructions.
  Measured on R1 x86-64 with `.eh_frame` removed from the stripped binaries (recall of named
  functions, before to after): lua -O2 70.2% to 90.5%, sqlite3 -O2 64.9% to 90.9%, lua -O0 83.3% to
  99.9%, sqlite3 -O0 81.4% to 99.9%, libz -O2 96.2% to 99.5%. Wrong starts: 0 with `.eh_frame`
  present on every x86-64 R1 binary; without it 0 to 3 per binary, except 63 in lua -O2 (glibc and
  musl), whose bytecode interpreter takes its handler addresses from a label table (`&&label`) and
  each handler opens with `endbr64`. Without an unwind range, a handler block is not told apart
  from a function; that is the known limit, and why the start carries its provenance.
  *Code addresses in data (ELF and PE; done 2026-12-11).* `read_code_pointers`
  (`include/donkey/binary/code_pointers.h`, `src/binary/code_pointers.cpp`) scans allocated,
  non-executable, file-backed sections, relocations first: ELF `.rela.dyn`/`.rel.dyn` entries
  that name an executable address (RELATIVE and IRELATIVE, whose addend or place is an address of
  the image, and absolute or `GLOB_DAT` entries against a defined `.dynsym` symbol), then PE
  `.reloc` base relocations (DIR64 and HIGHLOW, whose stored preferred VA is the address), then
  pointer-aligned words. The analysis seeds a value as a function
  (`Function::from_data_pointer`, `AnalysisOptions::data_pointer_function_starts`) only when it
  is a decoded instruction boundary and not a known start, not covered by a known function's
  blocks, not inside an unwind range (a pointer into a function does not split it), and not in
  user data or a removed start. Like gap starts it runs after the first graph and rebuilds it,
  and it runs before the gap scan, which takes its starts as known. The scan is capped at 4,096
  starts (`analysis.data_pointer_limit`, the analysis is Partial) and the reader at 65,536
  entries; a relocation table it cannot read in full leaves `analysis.data_pointer_incomplete`.
  Tests: `DataPointers.*` (8: a raw table with a mid-instruction entry rejected, an ELF relative
  relocation, relocation over word evidence, a PE base relocation, a pointer into a function, the
  option off, both caps) and `Incremental.NewDataPointerStartMatchesFull`. Not done: Mach-O
  chained fixups (its data is scanned as raw words), prologue patterns, and
  Thumb pointers (the low bit set). R1 was not re-measured: the R1 corpus is built on Linux.
  *Tail-call targets (x86, x86-64 and AArch64; done 2026-12-12).* After the data pointer starts
  and before the gap scan (which takes its starts as known), a direct unconditional jump, or a
  conditional jump whose fall-through leaves its function too, seeds its target
  (`Function::from_tail_call`, `AnalysisOptions::tail_call_function_starts`, the jump in
  `Function::tail_call_site`) when: the target is executable decoded code, not a known start,
  not covered by another function's blocks (the function the jump is in is the one exception: a
  followed jump lies in its blocks by construction, so "outside every known function" is
  checked against every other one, and a jump into a known function never splits it), not in an
  unwind range, user data or a removed start; every edge into it is a direct jump (or the taken
  edge of the conditional jump itself); it is laid out like a start (no decoded instruction
  runs into it, or the last non-padding one is a return, a trap, or a 16-aligned unconditional
  jump); and its region, followed inside the function, neither reaches the function's entry (a
  loop) nor shares the function's span with the rest (a target in the middle of the body is a
  branch); on x86 and x86-64 its own code also keeps the stack balanced (followed from its entry
  with the height known, it never pops above its entry, writes `rsp` only by a constant add or sub,
  returns at height zero; an indirect jump is taken only at zero), so a shared epilogue that pops
  the jumper's frame is no function (its summary can never resolve, and seeding it split the
  jumper's body out: `Analysis.ASharedEpilogueOfTheJumperIsNotAFunction`). The scan is capped at
  1,024 starts (`analysis.tail_call_limit`, the analysis is Partial). Tests: `Analysis.TailCallTargetSeedsAFunction`,
  `Analysis.ATailCallTargetNeedsAStartLikeLayout`,
  `Analysis.AJumpIntoAKnownFunctionDoesNotSplitIt`, `Analysis.AUserDataRangeStopsATailCallSeed`,
  `Analysis.AConditionalTailCallSeedsItsTarget`,
  `Analysis.AArch64TailCallTargetSeedsAFunction`,
  `Analysis.TheTailCallCapStopsWithADiagnostic`, `Incremental.NewTailCallStartMatchesFull`,
  `Incremental.PreviousTailCallNoEditMatchesFull`,
  `Incremental.RemovedTailCallStartMatchesFull`. R1 (x86-64 GCC 13.3, Ubuntu 24.04), with the
  frame rule: the stripped musl-static `lua` goes from 113 to 120 Complete and from 65 to 24 missed
  starts, the unstripped one stays at 125 Complete, and the six stripped x86-64 glibc builds that
  missed one start each now miss none; the ratchet (`tools/r1/ci-check.sh` against `origin/main`) passes. Without the frame
  rule the seed set gave 118 Complete and 23 missed, with `strchr`, `__strchrnul` and `__fmodeflags`
  Partial on the unstripped binary (125 to 123, a ratchet failure).
- **T3.** No-return functions: known names first (`exit`, `abort`,
  `__stack_chk_fail` and the like), then propagation through the call graph.
- **T4.** Thunks and import stubs are named for their targets; a jump is
  classified as a tail call or a branch.
- **T5.** Data in code: jump tables in `.text`, literal pools, padding. Bytes
  that are not proven code are not decoded silently.
- **T6.** The stack-pointer delta at every instruction (needed by G21-T3 and
  by frame locals without a frame pointer).
- **T7.** Bounded value propagation for indirect branch and call targets.

**Done when.** Proposed thresholds on stripped x86-64 R1: recall and
precision of function starts both at least 98%.

**Pitfalls.** Recall bought with false functions is worse than a gap. Measure
precision in the same run.

**Precision fix (2026-11-21).** In an image with sections, an address inside an executable segment but in no section
is no longer treated as code. On Mach-O, the exported `__mh_execute_header` symbol had made the header at the start
of `__TEXT` a "function" with no blocks. Across every binary fixture in `tests/fixtures`, and on `bash`,
`python3.12`, `ls` and `libc.so.6`, the set of functions found changes only on the four Mach-O images
(`function_starts/starts_x86_64`, `starts_arm64`, `dsym/dbg` and its dSYM), which each lose that header.
An image without sections (an ELF with its section headers removed, a raw image) still falls back to its segments.
A Mach-O relocatable object (`MH_OBJECT`) keeps its sections at the addresses written, so its `__text` starts at
address 0: an executable section at address 0 is still code (ELF's address-0 sections are the non-allocated ones,
never executable). The tests are `Analysis.TheMachOHeaderIsNotAFunction` and `Analysis.AMachOObjectKeepsItsFunctions`.

**Initialisation and termination functions (2026-11-21).** G20-T2's R1 measurement found 109 missed starts in the
stripped builds. In each glibc x86-64 build they were five functions of the C runtime: `_init`, `_fini`,
`frame_dummy`, `register_tm_clones` and `__do_global_dtors_aux`. In each glibc AArch64 build they were only
`_init` and `_fini`; the other three have unwind entries there. The loader or the runtime calls these functions,
and no call in the image reaches them.

`read_init_fini_of_image` (`src/binary/init_fini.cpp`) reads two sources and takes their union:

- `DT_INIT`, `DT_FINI`, and the init, fini and preinit arrays with their `*SZ` sizes;
- the `.init`, `.fini`, `.init_array`, `.fini_array` and `.preinit_array` sections, which a static image has
  without a dynamic table.

An array entry takes its `R_*_RELATIVE` addend when a relocation covers it, and otherwise the file's bytes. An
entry with a symbolic relocation is skipped, and so are 0 and -1. An entry that cannot be read makes the
analysis Partial. Each start found is seeded and marked `from_init_fini`.

On R1, the missed starts fell from 109 to 71:

- the glibc AArch64 builds now miss none;
- each glibc x86-64 build still misses `register_tm_clones`, which `frame_dummy` reaches by a tail jump;
- static musl misses 65 assembly functions.

Unstripped, 2,108 of 15,856 functions are Complete (2,107 of 15,855 before; the one function added is
Complete). The 3 extra starts of static musl are `_start`, `_init` and `_fini`. musl's assembly gives them
NOTYPE symbols, so the FUNC-only ground truth does not count them.

Tests: `InitFini.ReadsTagsSectionsAndRelocatedArrays`, `InitFini.AnotherFormatHasNone` and
`Analysis.ElfInitAndFiniFunctionsAreSeeded`.

Not covered: an image without section headers. Both the dynamic table and the arrays are found through
sections, not through `PT_DYNAMIC`.

#### G24-T0 task-level plan (written 2026-11-15, before any G24-T3 code)

**Measured on `main` at `7bba838`.** The numbers come from `python3 -I tools/audit/import_calls.py
tools/audit/results/list_final.json OUT.json` (added with this plan), run with a Release `donkey-cli` built from the
analysis code of `main` at `7bba838`, over the fixed sample of 1,986 functions (seven system binaries,
[`AUDIT.md`](AUDIT.md)). The tool checks each binary's SHA-256 against the list, as `sample_list.py` does.

Method. For each sampled function, the tool reads the pseudocode and counts direct calls printed as `sub_<hex>(`
(not comment lines, not the function header). A target is a stub when its address is inside `.plt`, `.plt.sec` or
`.plt.got` (`readelf -SW`). The stub's import name is the `objdump -d` label `<name@plt>` at that address, an oracle
independent of Donkey's own stub reader. No-return names are matched on that name.

- (a) 9,272 call sites print a stub as `sub_<hex>(`, in 1,054 of the 1,986 functions. 0 stub addresses lack an
  objdump name. Calls through a GOT slot (`*(u64 *)(0x...)`) into `.got`/`.got.plt`: 1 site (`__libc_start_main`).
- (b) Top 20 stubs by call sites (name: sites / functions):
  `BIO_printf` 1042/133, `free` 730/225, `__stack_chk_fail` 409/407, `strcmp` 383/125, `strlen` 367/174,
  `dcgettext` 356/99, `malloc` 227/113, `ERR_print_errors` 155/73, `CRYPTO_free` 152/54, `__errno_location` 142/87,
  `BIO_puts` 121/27, `__printf_chk` 112/33, `memcpy` 94/62, `strdup` 84/30, `OPENSSL_sk_num` 76/34,
  `OPENSSL_sk_value` 74/35, `BIO_free` 70/34, `BIO_ctrl` 65/28, `__fprintf_chk` 64/23, `__strcpy_chk` 59/35.
- (c) No-return imports in the sample, call sites (functions): `__stack_chk_fail` 409 (407), `__assert_fail` 25 (21),
  `exit` 16 (14), `abort` 11 (10), `_exit` 4 (2), `__longjmp_chk` 4 (3), all through stubs (no call is printed
  by a no-return name today). Total functions with a no-return call: 440.
  `error` (not counted above, argument not checked): 14 sites. The other names on the list (`err`, `verr`,
  `errx`, `verrx`, `longjmp`, `siglongjmp`, `quick_exit`, `_Exit`, `pthread_exit`, `__fortify_fail`, `__chk_fail`,
  `__cxa_throw`, `__cxa_rethrow`, `_Unwind_Resume`, `_ZSt9terminatev`, `__libc_fatal`) have 0 sites in the sample.
- (d) 288 functions are Partial with the note "the returned register is not determined by the definitions that reach
  the return" and call a no-return import (of 1,151 Partial functions with that note, 183 Complete functions overall).
- Of the 469 no-return call sites (excluding `error`), 322 are followed by a printed `return rax;`.
- *After #64 (the fs/gs soundness fix, merged as `a7364d2`), the same tool on the same sample:* (a), (b), (c), the 440
  functions and the 322 sites are unchanged. (d) becomes 295 of 1,163 Partial functions with the rax note, and 177
  functions are Complete. The fs-relative accesses that #64 makes Unsupported account for the difference. T3's
  before-values are the ones in this line.

**Example, checked by hand.** `/usr/bin/ls`, function `sub_4d7a`: `objdump -d` shows `4d7a: call 4750 <abort@plt>`,
and `4d7f` is the next function (`sub_4d7f` exists in the output). The decompiler prints `sub_4750();` then
`return rax;`. The `return` has source address `0x4d7f`, which is the next function's first byte, not an instruction
of this function. The walk ends there and the lifter emits a synthetic return (below). The note on that function is the
rax note from (d).

**Checked against:**
- `src/analysis/analysis.cpp`: `synthetic_function_name` 34-45 (`sub_` + address); seeds 469-491 (entry point 471-473,
  function symbols 475-485, call xrefs into executable code 488-491); unwind seeds 493-523; user seeds 543-556; naming
  572-584 (`naming_symbol` skips imported symbols at 567; otherwise `sub_<addr>`).
- `src/analysis/cfg.cpp`: `fallback_name` 31-34; `function_starts` 980-983; `import_stubs` from `plt_stub_imports` 986;
  the block walk: Call case 1093-1107 (a call always continues at `next` except when `next` is another function's start,
  1103-1105); Jump 1109-1127 (a jump to another function start or to an import stub is not followed; otherwise it is);
  ConditionalJump 1129-1150; Return/Interrupt 1152-1154; Unknown/Other 1155-1163; block edges 1324-1370, where a Call block
  ending at another function's start gets a `ConditionalFalse` edge (1359-1369).
- `include/donkey/analysis/cfg.h` 43-51: `CfgEdgeKind` has `Unknown, Jump, ConditionalTrue, ConditionalFalse, Indirect,
  Call, JumpTable`. There is no tail-call kind.
- `src/binary/plt.cpp`: `aarch64_plt_slot` 41; `plt_stub_imports` 73 (reads `.rela.plt` JUMP_SLOT only, 80);
  `got_import_slots` 160 (GLOB_DAT in `.rela.dyn`). `include/donkey/binary/plt.h` 20-28 (the stub and GOT
  readers, and the rule that a stub is never given a guessed name).
- `src/analysis/link_calls.cpp` 25-27 (the only callers besides cfg.cpp 986); `include/donkey/analysis/link_calls.h` 28-35
  (the link stage names a call `provided_fn@plt`).
- `src/ir/lift.cpp`: `mark_partial` 569; `KnownCallee` 1941 and `known_callee` 1946 (x86-64 only, direct target, same
  image, one level); `lift_call` 2021-2044 (a call to an unresolved target keeps only its target and marks the function
  Partial with "outgoing call arguments and return values follow no modelled ABI"); `signature_inferred` 2137; the
  rax note 2278-2280; the tail-call lowering of a jump that leaves the function 2845-2897 (note at 2897); the synthetic
  return at a block end 3028-3045 (`Return` on the return register with `source_address = block->end_address`, 3039,
  and `partial = true`); conditional tail call 3105.
- `src/ir/lift_aarch64.cpp`: Call 2187-2204, with the same Partial note at 2202.
- `src/ir/ir.cpp`: the call printer 372-395 (target is always `sub_` + the constant address, 384; the name table is not
  consulted; `signature_inferred` comment).
- `include/donkey/ir/ir.h` 18-58: the op list. `Call` is 35, `Return` 36, `Unsupported` 42. There is no halt,
  trap or unreachable op.
- `src/ir/eval.cpp` 965-975 (`Call` runs the callee's IR, depth 8, or fails); 1012 (`Unsupported` fails).
- `apps/donkey-cli/commands.cpp`: `display_name` 101; `callgraph` `name_of` 599-604 (uses `function.name`); `functions`
  650-690 (uses `function.name`); the link listing 2331 (`call.name`, from the link stage).
- `src/ui/session.cpp` 239-250 (`apply_debug_names`: DWARF names for functions without a symbol); `src/ui/panels_view.cpp`
  226 (`shown_function_name`: user renames on top).
- `src/binary/elf.cpp` 533 (undefined dynamic symbols are `imported`); `src/binary/pe.cpp` 345 (IAT entries are
  imported symbols whose address is the IAT slot); `src/binary/macho.cpp` 410 (undefined symbols are imported; their
  address is not a stub address).
- No no-return code exists: `grep -rn "noreturn\|no_return\|NoReturn" src include apps` finds nothing.

**What exists today.**
1. Every call continues the walk at the next instruction, unless that instruction starts another function (cfg.cpp
   1093-1107). A call to an import stub is therefore followed by the bytes after it.
2. Import names never name a function. A stub address becomes a seed when a call targets it (analysis.cpp 488-491) and
   is named `sub_<addr>` (naming skips imported symbols, 567).
3. The printed call target is always `sub_<hex>` from the constant address (ir.cpp 384). The function list, call graph,
   xrefs and decompiler all print `function.name`, which is `sub_<addr>` for a stub.
4. `plt_stub_imports` is used for tail-call decisions (cfg.cpp 986) and by the link stage (link_calls.cpp 25). It is
   not used for naming.
5. `got_import_slots` is used only by the link stage (link_calls.cpp 27). A `-fno-plt` GOT call is printed as
   `((void (*)(void))*(u64 *)(0x...))();`.
6. A block with no successor becomes `return <rax>;` at its end address, and the function becomes Partial
   (lift.cpp 3028-3045). This is how a no-return call is printed today (the ls example).
7. A jump to another function's start, or to an import stub, is not followed by the walk (cfg.cpp 1109-1121,
   1129-1141). The lifter lowers such a jump to a call and marks the function Partial (lift.cpp 2845-2897).
   The CFG does not record which jumps are tail calls.
8. The desktop app takes names from the same `function.name` (session.cpp 239-250, panels_view.cpp 226). A change in
   the analysis reaches the app with no UI code.
9. PE import names exist as symbols with their IAT slot address (pe.cpp 345), but no code maps a PE call through its
   slot to a name. Mach-O undefined symbols have no stub address (macho.cpp 410), and no `__stubs` reader exists.

**Tasks.** Each one writes its own tests and updates the ledger row and `docs/SUPPORT_MATRIX.md` in its PR, as rule 7
requires.

**T3. No-return functions.**

- *Known names first.* A fixed list in code, matched exactly on the import name of a stub (from `plt_stub_imports`, and
  from the GOT slot of a `-fno-plt` call). A same-image function gets no mark from its name (a local function named
  `exit` may return); it is marked only by the propagation below. The list is the one in (c) above, without
  `error`. `error` is a no-return only when its first argument is nonzero, so it stays a normal call (its argument is
  not modelled). Each mark carries provenance: `known-name:<name>`.
- *Provider binding.* A name alone does not say which library defines the import: a custom shared library may export
  its own `exit` that returns. Until owner decision 4 (below) chooses how an import is bound to its provider, an import
  whose provider is not shown to be a known runtime library keeps its fall-through and its ordinary call semantics.
  Two kinds of evidence exist. The importer's DT_NEEDED entries are already read and matched against a provider's
  DT_SONAME by `resolve_imports` (G15-T2 above). The import's ELF symbol version (`abort@GLIBC_2.2.5`, from
  `.gnu.version` and `.gnu.version_r`) is not read by any code yet; using it would add a bounded reader with a fuzz
  target. Decision 4 sets which of these counts and the list of runtime libraries. No name is marked before it is
  recorded.
- *Propagation.* A same-image function is no-return when every path from its entry reaches a no-return call (or an
  instruction that never falls through, such as `ud2` or `hlt`). It is bounded by a fixed iteration count and a
  depth limit. It uses only marks already proven, and a function whose analysis is Partial for an unrelated reason
  keeps its ordinary call semantics. Propagation is an owner decision (below).
- *CFG effect.* In the Call case (cfg.cpp 1093-1107), a call to a no-return function `break`s the walk instead of
  continuing at `next`, as the function-start case does now. The block gets no fall-through edge (1359-1369). Bytes after
  the call are decoded only if another path reaches them. That is the safe form: a wrong mark can only hide the code that
  follows that call, not code another path reaches.
- *IR form.* The IR has no halt op (ir.h 18-58). The plan adds a flag, `IrStatement::no_return`, to `Call`, not a new
  op, so the existing `Call` form and its operands stay as they are. Verifier rule: a `no_return` call is the last
  statement of its block, and its block has no successor. The lifter does not emit the synthetic `Return` (3028-3045)
  for such a block. Evaluator rule: reaching a `no_return` call fails with `ir.eval_no_return`, so a path that does not
  return is never counted as returning. The printer prints `abort();` with no `return` after it.
- *Still Partial, and why.* A no-return call is still an import call. Its arguments and its ABI effects are not
  modelled, so a function that calls one keeps the "outgoing call arguments" note (`lift.cpp` 2137 for x86-64,
  `lift_aarch64.cpp` 2202 for AArch64). T3 removes only the rax note and the synthetic return. Whether such a function
  may become Complete is owner decision 3 below; until it is decided, it stays Partial. A function is Complete only if
  the oracle executes it and compares the returning paths with the compiled code.
- *Stack-protector checks.* 407 of the 440 functions with a no-return call call `__stack_chk_fail`. Their canary load
  is `mov %fs:0x28, %rax`. At `7bba838` the decoder dropped the `fs` override and the lifter printed it as
  `rax = *(u64 *)(0x28);`, a read of address 0x28. That defect was fixed separately in #64 (merged as `a7364d2`: the
  lifter refuses an `fs`- or `gs`-relative access as Unsupported). So a canary function stays Partial after T3 until thread-local reads
  are modelled: the canary is read twice from one slot that the function does not write, and the evaluator would need
  that slot as an opaque value. That model is a later step, not part of T3.
- *Pitfalls.* A wrong no-return mark deletes real code (the bytes after the call become unreachable). Prevention: only
  exact names from the fixed list, provenance on every mark, propagation only from proven marks, and the CFG keeps bytes
  that another path reaches. Test: a function that calls `abort` on one path and returns on another.
  `error` must never be on the list.
- *Tests (names to add).*
  - `Cfg.NoReturnCallEndsTheBlock` (unit: `call abort@plt` then bytes, no fall-through edge)
  - `Cfg.BytesReachedByAnotherPathStayInTheFunction` (unit: a call to `abort` on one path, return on another; the return
    path is kept)
  - `Analysis.NoReturnNamesComeOnlyFromTheFixedList` (unit: `error` and an unknown name are not marked)
  - `Analysis.ANoReturnNameFromAnotherLibraryKeepsItsFallThrough` (ELF fixture: an import named `exit` bound to a
    committed non-runtime shared library, by version or DT_NEEDED, is not marked and its call keeps its fall-through
    edge)
  - `Analysis.ANoReturnNameExportedByTwoNeededLibrariesIsNotMarked` (ELF fixture: two DT_NEEDED libraries both export
    `exit`, the runtime one and an earlier one; the name is ambiguous, so the call keeps its fall-through edge).
    Interposition through `LD_PRELOAD` is not in any file, so no fixture can show it; the provenance records the
    assumption instead.
  - `Analysis.PropagationUsesOnlyProvenMarks` (unit: a wrapper calling `exit` is no-return; a function with a path
    that returns is not)
  - `Ir.NoReturnCallHasNoSuccessorAndNoReturnStatement` (unit, lifted from bytes)
  - `Ir.VerifierRejectsANoReturnCallWithASuccessor` (unit, hand-built IR)
  - `DecompilerCorpus.NoReturnPathsAreNotCompared` (oracle: a corpus function whose only exit is `abort` is Partial,
    and one that returns on some inputs stays Partial until owner decision 3 is recorded; after that decision it may be
    Complete when every returning input agrees with the compiled code)
  - `cli.decompile_prints_no_return_call_without_return` (CLI, a committed fixture)
- *Measurement.* Before (this plan, above, after #64): 469 no-return call sites, 322 followed by a printed `return`,
  295 functions with the rax note that call a no-return import. Target after T3: 0 no-return sites followed by a printed
  `return`, and the count in (d) falls. Functions that are still Partial are reported with the reason that remains.
  Measured with `tools/audit/import_calls.py` over the same 1,986 functions, and the numbers go in the PR.
- *Relation to G21-T5.* G21-T5 ("a call to a no-return function ends the block") is the IR-side part of this task.
  It depends on T3 and is not a separate piece of work.

**T3 report (2026-11-17).** Done, with the owner decisions of 2026-11-17 (1: propagation on; 3: Complete needs at
least one returning path and every returning path compared; 4: option (c)). What was built:
- `include/donkey/binary/elf_versions.h`, `src/binary/elf_versions.cpp`: `read_version_needs` (bounded: every chain
  offset is checked, a loop, a reserved index, a duplicate index, a name outside `.dynstr` and the entry limit are
  refused with `elf.version_needs.*`) and `read_import_versions` (import name -> file and version; an import with two
  different needs is left out). Fuzzed: `fuzz/fuzz_elf_versions.cpp`, 5.87 million runs in 60 s, clean under ASan and
  UBSan (seed corpus `tests/fuzz/corpus/elf_versions`).
- `include/donkey/analysis/no_return.h`, `src/analysis/no_return.cpp`: the fixed list (each name with the runtime
  that may provide it: C library, C++ runtime, unwinder, Windows kernel or CRT; `error`, `error_at_line`, `raise`,
  `kill` and `RaiseException` are not on it) and `bind_no_return_imports`: a versioned ELF import is bound by the
  file its version need names; an unversioned one only when every DT_NEEDED entry is a runtime library and one of
  them provides the name's kind; a PE import by its DLL (a name imported from two DLLs is ambiguous). Provenance:
  `known-name:abort version:GLIBC_2.2.5 file:libc.so.6`, `known-name:exit needed:libc.so.6`,
  `known-name:abort dll:msvcrt.dll`. The import thunks of PE (MinGW `jmp *slot`) are found before the CFG so
  they can be bound.
- CFG: a call to a no-return target (a direct target, or the slot a `call *slot` reads) ends the walk and gets no
  fall-through edge; the bytes after it stay in the function only if another path reaches them.
- Propagation: `propagate_no_return` marks a same-image function whose every block ends in a no-return call,
  `ud2` or `hlt`, or goes on inside the function; a return, a tail call or fall-through to a function that may
  return, or an unresolved indirect jump keeps it unmarked. The graph is rebuilt with the new marks, at most 8
  rounds. Marks carry `propagated:every path ends in a call that does not return`.
- IR: `IrStatement::no_return` on the Call and `IrStatement::unreachable` on a Return that follows it, the block's
  last statement. The verifier enforces the pair (`ir.no_return_call_not_last`,
  `ir.unreachable_return_without_call`); the printer prints nothing for the unreachable Return but both structurers
  tag it as the block's end, so the control-flow check sees no fall-through (without the tag the check refused every
  candidate of 91 openssl functions); the evaluator stops at the call with `ir.eval_no_return`; the signature and
  liveness passes ignore the unreachable Return. A lifted function with no returning path is Partial, with the note
  "no path returns". A tail jump to a no-return function is a call with no return after it.
- CLI: `functions` shows `no return: <evidence>`, and `--json` adds `no_return` and `no_return_reason`.
- Tests: `ElfVersions.*` (3), `Analysis.NoReturnNamesComeOnlyFromTheFixedList`,
  `Analysis.AVersionedRuntimeImportIsMarkedWithItsEvidence`,
  `Analysis.ANoReturnNameFromAnotherLibraryKeepsItsFallThrough`,
  `Analysis.ANoReturnNameExportedByTwoNeededLibrariesIsNotMarked`, `Analysis.PropagationUsesOnlyProvenMarks`,
  `Cfg.NoReturnCallEndsTheBlock`, `Cfg.BytesReachedByAnotherPathStayInTheFunction`,
  `Ir.NoReturnCallHasNoSuccessorAndNoReturnStatement`, `Ir.VerifierRejectsANoReturnCallWithASuccessor`,
  `Ir.NoReturnPathsAreNotCompared` (owner decision 3: the evaluator returns check(5) = 10 as the compiled code does,
  and stops on check(-1) at `abort`), `Ir.ANoReturnBlockIsStructured`, `Ir.AFunctionWithNoReturningPathStaysPartial`,
  `cli.decompile_prints_no_return_call_without_return`, `cli.functions_list_no_return_evidence`. Fixtures:
  `tests/fixtures/stubs/exit_consumer` and `libmyexit.so.1` (an `exit` from a non-runtime library listed before
  libc), with provenance.
- Measured over the same 1,986 functions, Release build (`tools/audit/import_calls.py` and `sample_list.py
  measure`), before (T4) and after (re-measured after the review fixes, on `main` with T4 merged):

  | | Before | After |
  |---|---|---|
  | No-return call sites followed by a printed `return` | 396 | **73** |
  | Partial with the rax note | 1,163 | 1,017 |
  | ... of which call a no-return function | 370 | 261 |
  | Gotos (structured with gotos) | 16,232 | 15,712 |
  | Functions printed as labelled blocks | 0 | 0 |
  | Candidates the control-flow check refused | 0 | 0 |
  | Complete | 177 | 177 |

  The 73 that remain are all in libc: calls to libc's own `abort`, `__libc_fatal` and `__stack_chk_fail`, which
  are same-image functions. They get no mark from their name (a same-image name is never trusted), and propagation
  cannot prove them, since their bodies call `raise` and other functions that return. Complete does not move: the
  407 canary functions stay Partial on their `fs`-relative load (#64), and the import call itself keeps the
  "outgoing call arguments" note. (The rax-note count before is the post-T4 value; the plan's 295 counted only
  `sub_` calls to stubs.)
- Not done: interposition (`LD_PRELOAD`) is assumed absent, as decision 4 records; AArch64 GOT calls are not bound
  (no AArch64 GOT reader); Mach-O imports are not bound.
- Binding proven, not assumed (2026-11-18, after the owner rejected the limitation #67 had recorded): a version need
  does not prove the provider. glibc binds a versioned reference to the first library of the load scope whose
  definition it accepts, and an unversioned global definition in an earlier library is accepted, so `exit@GLIBC_2.2.5`
  can bind to another library's `exit`. `ElfLoadScope` (`include/donkey/binary/elf_load_scope.h`) now builds the
  scope the loader would and looks each reference up by glibc's `check_match` rules (a versioned reference: no
  `.gnu.version` in the library, the same version, or, unless its version need is hidden, a non-hidden unversioned
  definition; an unversioned one: an index below 3, or the only non-hidden versioned definition). The search is
  glibc's `_dl_map_object`, under an optional sysroot whose symbolic links are followed inside it: `/etc/ld.so.preload`
  (white space or `:` between names, `#` comments), DT_NEEDED breadth first (each library once, by name, SONAME or
  file); for each, DT_RPATH of the requester and of every object that loaded it up to the executable (when the
  requester has no DT_RUNPATH), the library path (LD_LIBRARY_PATH's place), DT_RUNPATH, `/etc/ld.so.cache` (not
  `/etc/ld.so.conf`, which the loader never reads) unless DF_1_NODEFLIB, then the default directories; dynamic-string
  tokens expanded once from the original text; DT_NEEDED and the dynamic table read through PT_DYNAMIC, as the loader
  reads them. Wherever the model cannot know the loader's choice the binding is Unknown, never guessed: an empty or
  relative search entry (the loader's working directory), `$LIB` and `$PLATFORM`, `$ORIGIN` inside a path, a copy in a
  `glibc-hwcaps` or legacy capability subdirectory or a cache entry for particular hardware (chosen by the target's
  processor), a name in two default directories as two different files (their order is fixed when glibc is built), a
  file whose header the loader accepts and this reader cannot parse or that exceeds the read limit, a dynamic table or
  version section the loader reads and this reader cannot, and more libraries than the limits (256 read, 4,096
  queued). Each case has a test against a scratch sysroot (`ElfLoadScope.*`, oracle `LD_DEBUG=libs`, fixtures in
  `tests/fixtures/loadscope/PROVENANCE.md`). A library's SONAME is not evidence of what it is: the name it was
  loaded by must be a runtime library's as well (`Analysis.ALibraryThatIsTheCLibraryOnlyByItsSonameIsNotTrusted`).
  An analysis with an unverified binding is Partial. A name is marked only when every way the image imports it binds to a
  runtime library of its kind; an earlier library the walk cannot find or read leaves it unmarked, with
  `analysis.no_return_unverified` saying which. The same walk replaces the unversioned rule "every needed library is
  a runtime library". The fixture `tests/fixtures/loadscope/steal_consumer` reproduces the case with the real loader
  (`libsteal exit(1) returned`, then a crash past the call the compiler took as no-return); Donkey does not mark it,
  and marks the same program when the earlier library has no `exit`. The CLI takes `--sysroot` and `--library-path`.
  On the seven audit binaries the marks are the same as before (ls 16, openssl 6, bash 74, libsqlite3 1, libc 63,
  git 169, python3.12 57), now each with its bound library and path, the one this host's `ld.so.cache` names. Not
  modelled: the environment, which no file shows: `LD_PRELOAD` and `LD_LIBRARY_PATH` are not read, and a user who
  runs the program with them passes the same directories with `--library-path` and the preloads in the sysroot's
  `/etc/ld.so.preload`; dlopen; 32-bit ELF imports (not marked). `fuzz_load_scope` covers the cache reader and the
  library reader (384,365 runs, no failure).

**T4. Thunks and import stubs named.**

- *Name form.* One rule: a stub is named by its import, `abort@plt`, in the function list, the call graph and xrefs.
  That is the form the link stage already uses (`link_calls.h` 28-35), and it is the form `objdump` prints. The
  pseudocode prints the import name as the call target, `abort();`, because `abort@plt()` is not valid C and the
  decompiler's output should stay valid C. This is an owner decision on the pseudocode form (below).
  A `-fno-plt` GOT call is named by the import of its GOT slot, the same way.
- *Provenance.* Each stub name carries `import-stub` and the stub's address. A name from debug info or a symbol keeps
  its own provenance (`session.cpp` 239-250 and `analysis.cpp` 572-584 are the existing sources).
- *Where the names come from.* In `analysis.cpp`, when a stub is a seed, its name is set from `plt_stub_imports` or
  `got_import_slots`, not from `synthetic_function_name`. That is one source for the function list (`donkey-cli
  functions`), the call graph (`callgraph`, `name_of` 599-604), xrefs and the decompiler. The desktop app reads
  `function.name` (session.cpp, panels_view.cpp 226), so it needs no UI change. Do not plan UI code beyond this.
- *Thunks.* A same-image jump thunk (a function whose only instruction is an unconditional jump to another function's
  start) is named after its target and marked `thunk`. The cfg already does not follow that jump (1109-1116), so the
  thunk's own block is just the jump.
- *Tail call or branch.* Today a jump to another function's start, or to an import stub, is not followed (cfg.cpp
  1109-1121). Any other direct jump is followed as a branch. Neither is recorded: `CfgEdgeKind` has no tail-call value
  (cfg.h 43-51). The plan adds a `TailCall` value for the first, and keeps the `Jump` value for branches. The lifter
  note at lift.cpp 2897 and 3105 says "treated as a tail call" and stays.
- *Formats.* ELF `.plt` and `.plt.sec` (x86-64, with `plt_stub_imports`), AArch64 `.plt` and `.plt.sec`
  (`aarch64_plt_slot`, plt.cpp 41, already read). `got_import_slots` names the GOT slots that `-fno-plt` calls read.
  Neither reader maps a `.plt.got` stub address to its slot: `plt_stub_imports` reads only `.plt` and `.plt.sec`. T4
  adds that mapping: decode each `.plt.got` entry's `ff 25 disp32` jump (after an optional ENDBR64 or BND prefix),
  compute the slot address, and look it up in `got_import_slots`.
  PE: IAT symbols carry their slot address (pe.cpp 345), so a PE call through a slot can be named the same way. That is
  the second slice of this task, after the ELF slice is measured. Mach-O: no stub reader exists (macho.cpp 410), so
  Mach-O is out of this task and is a later step of G24-T2 or of G15.
- *Tests (names to add).*
  - `Analysis.PltStubIsNamedByItsImport` (ELF fixture, x86-64: a stub named `abort@plt`)
  - `Analysis.GotCallIsNamedByItsImport` (ELF fixture built with `-fno-plt`)
  - `Analysis.AArch64PltStubIsNamed` (AArch64 ELF fixture; the stub reader only reads bytes, so no AArch64 host is needed)
  - `Analysis.ThunkTakesItsTargetsName` (unit: a one-jump function)
  - `Cfg.JumpToAnotherFunctionIsATailCall` and `Cfg.JumpIntoUnknownCodeIsABranch` (unit)
  - `cli.functions_lists_import_stubs_by_name` and `cli.decompile_prints_import_calls_by_name` (CLI, committed fixture)
  The fixtures are built from a committed C source file with its provenance written down (rule 11.5). No binary is
  copied from outside the repository.
- *Measurement.* Target after T4: 0 stub call sites printed as `sub_<hex>` (the (a) count, from the same script; the
  before value is 9,272 in 1,054 functions). The top-20 table (b) is the list of names that appear.

**T4 report (2026-11-17).** Done for ELF (x86-64 and AArch64) and PE; Mach-O stays out (no `__stubs`
reader). What was built:
- `plt_stub_imports` also reads `.plt.got` (an 8-byte `jmp *slot(%rip)`, or 16 bytes after ENDBR64; the
  slot is a GLOB_DAT for an import). `plt_stub_targets` lists the same stubs and also those whose
  relocation names a function the image defines itself (an interposable export: libc's `free@plt`,
  and IRELATIVE slots whose addend is an exported IFUNC symbol: libc's `strlen`). Those are named the
  same way but are never imports: `plt_stub_imports` still leaves them out, so the link stage and
  no-return binding do not see them.
- Every named stub is a seed (a stub reached only by a conditional tail call was not, and printed as
  `sub_<hex>`). `Function::import_name` and `Function::stub_target` carry the name; the function is
  named `<name>@plt`. `AnalysisResult::import_slots` holds the GLOB_DAT slots of imports and, on PE,
  every IAT slot (from the import symbols, whose address is the slot). A function that is one
  `jmp *slot(%rip)` through such a slot is an import stub too (MinGW's msvcrt thunks), named by the
  import on PE.
- `call_target_name` gives the C name a call prints: the import, the stub target, or the function's
  symbol or thunk name when it is a C identifier; `IrFunction::call_names` holds it per target or slot,
  and the printer uses it, so `abort();`, `puts(`, `VirtualQuery(` and same-image `helper(` replace
  `sub_<hex>(` and `((void (*)(void))*(u64 *)(0x...))(`. A stub's own pseudocode is headed by the
  import's name with the note "import stub".
- Thunks: a one-block function whose only instruction (after `endbr64`) is a direct jump to another
  function start is marked `thunk`, with `thunk_target`, and named `j_<target>` unless a symbol names it;
  a chain is followed up to 8 links. `CfgEdgeKind::TailCall` records an unconditional jump to another
  function start or stub; a jump into code no function starts at stays `Jump`.
- CLI: `functions --json` adds `import` and `thunk`; `xrefs` adds `to_name`; `callgraph` and the
  function list print `abort@plt`.
- Tests: `Analysis.PltStubIsNamedByItsImport`, `Analysis.DecompilerPrintsImportCallsByName`,
  `Analysis.GotCallIsNamedByItsImport`, `Analysis.AArch64PltStubIsNamed`,
  `Analysis.PeIatCallIsNamedByItsImport`, `Analysis.PeImportThunkIsNamedByItsImport`,
  `Analysis.AStubForTheImagesOwnFunctionIsNamedButIsNotAnImport`,
  `Analysis.AnIfuncStubIsNamedByItsIfuncSymbol`, `Analysis.CallTargetNamesAreCIdentifiers`,
  `Analysis.ThunkTakesItsTargetsName`, `Analysis.ThunkChainsAndNamedThunks`,
  `PltStubs.PltGotEntryIsNamedByItsGlobDatSlot`, `Cfg.JumpToAnotherFunctionIsATailCall`,
  `Cfg.JumpIntoUnknownCodeIsABranch`, `cli.functions_lists_import_stubs_by_name`,
  `cli.decompile_prints_import_calls_by_name`, `cli.xrefs_name_import_stubs`,
  `cli.callgraph_names_import_stubs`. Fixtures in `tests/fixtures/stubs/` (provenance there): x86-64
  with IBT, `-fno-plt`, AArch64, MinGW PE, and an ifunc library, each built from committed source.
- Measured with `tools/audit/import_calls.py` (which now also counts calls printed by an import's
  name) over the same 1,986 functions, Release build: stub call sites printed as `sub_<hex>`: **0**
  (9,272 before). 8,990 sites print by an imported function's name (an undefined dynamic symbol);
  150 print by the name of a function the image defines itself behind a stub (libc's interposable
  `free@plt`), counted apart; the other 133 are libc's IRELATIVE stubs, which print by their IFUNC
  symbol (`strlen(`), which `objdump` names only `*ABS*+0x...@plt`. Functions with a call to an
  import: 979 (1,054 before, when the image's own stubs were counted as imports). Complete stays 177, and the Partial-with-rax-note count stays
  1,163: naming changes no IR. Calls printed by a no-return name: 558 sites (469 before), because
  same-image calls now print by their symbol too (libc's own `abort` and `exit`); 396 of them are
  followed by a `return`, which T3 removes.
- Not done here: Mach-O stubs; PE delay-load imports; an import by ordinal prints `ordinal_<n>`, which
  `call_target_name` accepts as a C identifier.

**T5 (plan followed 2026-12-08; PARTIAL: jump tables and literal pools done).** Data in code: jump tables in `.text`, literal pools and padding.
Files: `src/analysis/cfg.cpp` (`record_table_bytes`; the entry reads of `TableSlice` and `Aarch64TableSlice`;
`resolve_jump_table` and `resolve_aarch64_jump_table`; `LiteralPoolScan` and `collect_literal_pools`), `include/donkey/analysis/cfg.h`
(`JumpTable::table_address` and `entry_size`; `LiteralPool` and `ControlFlowGraph::literal_pools`) and `src/analysis/analysis.cpp` (`analyze_pass`: a recovered
table's or a literal pool's decoded byte range joins the data ranges of the next decoding pass, at most 4 passes; a seed inside data
is refused as for user data ranges).
First test: `Cfg.X86JumpTableInTextIsDataNotCode`, a synthetic x86-64 switch whose two-entry table is in `.text`
after the function, whose first entry makes the table bytes start with `push rbp`, with a function after the table
so the gap-start heuristic seeds a function at it; `Cfg.AArch64JumpTableInTextIsDataNotCode` is the AArch64
variant. The table's range is proved only when the dispatch read exactly one equal-sized entry per index,
contiguous, and no target lies inside it.
Measurement: functions whose blocks include bytes the table covers, on the x86-64 fixture: **1 before, 0 after**
(the gap seed at 0x1080 was the one). Padding between functions is already treated as padding by the gap
heuristic.
Literal pools (2026-12-11): a constant word embedded in code is data only with proof. The scan walks the blocks of the reached functions (only walked code can prove anything) and tracks an address in a register across one block, at most 64 instructions: `lea`/`adr`/`adrp`/`add`/`mov` set it, and any other write forgets it (a 32-bit write included). A read is an x86-64 rip-relative memory operand (not of `lea`, `nop` or `prefetch`), an AArch64 literal load (`ldr`, `ldrsw`), or a load/store through a tracked register. Its width is the access width (the operand size on x86-64, the register width of the AArch64 form, the pair sum for `ldp`/`stp`); every byte must be inside the same executable section as the reading instruction, and the word must not overlap the instruction that reads it. Anything else stays code and makes the result Partial (`analysis.literal_pool_ambiguous`). A read is dropped when the range it supports holds the reading instruction or its function's start, iterated (a function seeded inside a pool cannot prove the pool that would delete it); an unconverged chain is dropped too.
Tests: `Cfg.X86RipRelativeConstantIsDataNotCode` (the pool is not decoded, and the function the call at 0x1007 proposes at 0x1044 inside it starts nowhere), `Cfg.AArch64LiteralLoadIsDataNotCode` (`ldr x0, #0x1040`), `Cfg.AArch64AdrpRelativeConstantIsDataNotCode` (`adrp`/`ldr`), `Cfg.X86LeaTargetStaysCode` (a `lea` alone proves nothing: the function at its target keeps its code), `Cfg.X86UnboundedConstantReferenceStaysCode` (a word crossing the section end stays code), `Cfg.AMisdecodedPoolWordDoesNotDeleteCodeItReads` (a word decoded inside a pool that reads real code does not delete it).
Measurement: on the AArch64 Go fixture (`tests/fixtures/go/go-darwin-arm64-stripped`), 6 pools covering 144 bytes are excluded and the function starts are the same before and after (1,356). The R1 sample measurement was not run on this host (its Linux binaries are not on Windows).
Not done: x86-32 absolute references (only x86-64 and AArch64 are scanned), an address carried across blocks or a call, a pointer loaded from memory and then dereferenced, and SIMD structure loads whose width is not parsed (their bytes stay code, Partial). Owner: none.

**T6 (refined and implemented 2026-12-08).** The stack-pointer delta at every statement, from a
forward dataflow over the IR blocks (`include/donkey/ir/stack_delta.h`, `src/ir/stack_delta.cpp`).
It follows `rsp`/`esp` and `rbp`/`ebp` on x86 and `sp`/`x29` on AArch64 through `push`, `pop`,
`leave`, the add and subtract of a constant, a constant `lea` off either pointer, `mov` between the
stack and frame pointers, and calls.
At a join an offset is kept only when every predecessor agrees, so a branch that changes the stack
pointer on one side leaves it unknown after the join. `StackDeltas::callee_entry` gives the offset
at a call's callee (x86 pushes the return address: 8 bytes on x86-64, 4 on x86-32; AArch64 pushes
none). The table is in `donkey_ir`, not `src/analysis/` as this outline first said: its consumers
are IR-level, and `donkey_ir` links `donkey::analysis`, never the reverse (CMakeLists.txt), so the
analysis library cannot see IR statements.
`apply_debug_stack_names` uses it, with the architecture's return address size in the CFA formula
and for `rsp`- and `rbp`-based accesses alike, in place of a linear scan that added the deltas of
every block in file order. `recover_stack_variables` takes an architecture and names a slot by its
entry-relative offset, so `[rbp - 0x18]` and `[rsp + 8]` after a 0x20-byte frame are one variable
and the declaration prints once.
First tests: `StackDelta.PushPopAndCallAtEachInstruction` (a lifted push/pop/call sequence, checked
at each instruction), `StackDelta.DifferentDeltasAtAJoinAreUnknown`,
`StackDelta.AArch64SpHasNoReturnAddress`, `StackDelta.LeaOfAConstantAdjustsTheStackAndFramePointer`,
`StackDelta.LeaThroughAnIndexIsUnknown`,
`StackDelta.LeaveRestoresTheStackFromTheFramePointer`
and `Ir.StackSlotsThroughRbpAndRspShareAName`. On a MinGW -O0 locals fixture every `rsp`-based
frame access is named and none is left as `*(u32 *)(rsp - ...)`.

**T6 measurement (2026-12-12).** `StackDeltaMeasurement.Corpus`
(`tests/unit/stack_delta_measure_test.cpp`) runs when `DONKEY_R1_DIR` names a work directory with a
`binaries.json` and `out/`, and `DONKEY_STACK_DELTA_MEASURE=1`; it counts, per statement of the
lifted IR, whether `stack_deltas` proves the offset and, when it does not, why: an unreachable
block; a join of different offsets; a join with an unknown predecessor; a value propagated from an
earlier unknown; a write the transfer does not model; or a call with no model. The output of the
runs below is in `tools/audit/results/stack_delta_2026-12-12.log` (Windows x86-64, MinGW-w64 GCC
16.2.0, Release). On the fixed 1,986-function sample (`list_final.json`; the seven Ubuntu 24.04
binaries were rebuilt from their packages at the 2026-11-14 snapshot of snapshot.ubuntu.com and
each checked against the list's SHA-256, the versions in the log), all 1,986 functions are found:
**263,675 statements, 260,357 fully known (98.7%), 260,377 with a known before offset (98.7%),
3,318 unknown** - join of different offsets 13, join with an unknown predecessor 143, propagated
2,958, unmodelled write 204 (`lea rsp` 169, `assign rsp` 24, `and rsp` 11), call 0, unreachable
block 0, other 0. 1,949 of 1,986 functions have every statement known (11 at 90% or more, 5 at
75%, 8 at 50%, 13 above 0, none at 0). Of 15,294 stack-based memory operands 15,168 have a known
offset, of 27,773 frame-based ones 27,305 have a known frame pointer, and **6,884 distinct stack
slots are reached, 1,792 of them while the frame pointer is unknown** (the frame slots recovered
without one); 7,568 distinct frame-pointer slots, and 19,290 calls of which 19,092 have a known
stack pointer. On **R1** (the 13 unstripped binaries, x86-64 and AArch64 ELF): **15,885 functions,
15,865 Delta-complete, 1,642,429 statements, 1,640,491 fully known (99.9%)**, 1,938 unknown (join
different 16, join unknown 49, propagated 1,823, unmodelled 50: `and rsp <- rsp` 47 and
`assign rsp <- [rdi]` 3), 15,865 functions fully known, 72,546 stack slots of which 50,697 while
the frame pointer is unknown, and 87,606 calls of which 87,374 have a known stack pointer.
The first sample run had 2,384 unmodelled writes, 2,349 of them `lea rsp`; `transfer` now models a
constant `lea` off the stack or frame pointer (`StackDelta.LeaOfAConstantAdjustsTheStackAndFramePointer`,
`StackDelta.LeaThroughAnIndexIsUnknown`), which raised fully known statements from 258,000 and
Delta-complete functions from 1,818. The remaining `lea rsp`/`assign rsp` cases are epilogues
(`lea rsp, [rbp + N]`, `mov rsp, rbp`) whose `rbp` is not a tracked frame pointer, so their offset
cannot be known. Needed by G21-T3.

**T7 (refined and implemented in part 2026-12-08; AArch64 call form 2026-12-11).** Bounded value
propagation for indirect branch and call targets. Done: an x86/x86-64 indirect `call` through a table
(`resolve_indirect_call_targets`, `src/analysis/cfg.cpp`). The index is bounded by the same
`cmp r, N` + `ja`/`jae` shape the jump-table resolver recognises, with the dispatch on the
in-range side and nothing between the compare and the call writing the index register. The
table's base register takes its value from the nearest preceding write in the same
straight-line `run` window (64 instructions, bounded): a `lea` of a rip-relative table, an
immediate, or a load from a rip-relative GOT slot. Each of the `N + 1` entries (capped by
`kMaxJumpTableEntries`) is read from the file at `base + i * scale` and kept only when it
lands on a decoded instruction; an entry that is unreadable or not code is dropped, and the
function is then marked estimated (Partial per target, never a guessed edge). Every proven
target gets a `CfgEdgeKind::Call` edge, deduplicated.
The AArch64 form (`resolve_aarch64_indirect_call_targets`) is a `blr` of a register that an
`ldr`/`ldrsw` loads from a table indexed by the bounded register (the load's index is the
compared one, also when the signed offset is added to the base afterwards); the bounds check is
the jump-table one (`cmp` directly before a `b.cond`, the path on its in-range side, `hi`/`hs`
and `ls`/`lo` counted the same way), the base is formed by `adrp`/`add`, `adr` or `mov` in the
same window, and the entry is evaluated for each index by `Aarch64TableSlice` (so the image's
byte order and `ldr`/`ldrsw` widths apply). Nothing between the compare and the call may write
the index. An entry that is unreadable or not code is dropped and the function is then estimated;
nothing bounds the index, or the index is rewritten, gives no edge at all.
Tests: `Cfg.X86IndirectCallThroughABoundedTableGetsItsTargets` (four entries, three unique
targets), `Cfg.X86IndirectCallWithOneBadEntryKeepsTheProvenOnes` (one entry outside the
image is dropped, the others stay, the function is estimated),
`Cfg.AArch64IndirectCallThroughABoundedTableGetsItsTargets` (four entries, three unique targets,
not estimated), `Cfg.AArch64IndirectCallThroughASignedOffsetTableGetsItsTargets` (32-bit
`ldrsw` offsets added to a code base), `Cfg.AArch64IndirectCallWithOneBadEntryKeepsTheProvenOnes`
(one entry in `.rodata` is dropped, the others stay, the function is estimated),
`Cfg.AArch64IndirectCallWithoutABoundGetsNoTargets` (no bounds check; index rewritten between
the compare and the call) and `Cfg.AArch64IndirectJumpThroughANonTableStaysUnresolved` (a `br`
that is not a recovered jump table keeps its `Indirect` edge with no target).
Not done for the AArch64 call form: a table base formed before the bounds check (the resolver steps only the instructions after the compare, so the base is unknown and the function is estimated; the x86 form reads its base from anywhere in the run), and an index wider than the compared register (rejected, not guessed). Remaining: indirect jumps beyond the recognised jump tables, a general value set (a register
holding several values, ABI clobbers at calls), and the measurement, the count of indirect call
sites resolved on the 1,986-function sample (the sample has 1 call through a GOT slot in the
form the audit script matches), which was not run on Windows.
Owner: none.

**Owner decisions.**
1. Propagation of no-return marks (T3, second step): on by default, or only the fixed names. The fixed names are the
   safe part, and propagation can delete code when a mark is wrong.
2. The pseudocode name of an import call: `abort();` (valid C, the proposal above) or `abort@plt();` (matches the link
   stage and `objdump`, not valid C).
3. Whether a function that reaches a no-return call can be Complete. The proposal is yes, when every returning path
   agrees with the compiled code. The paths through the no-return call are not compared.
4. How a no-return name is bound to its provider (T3, first step). Options: (a) the ELF symbol version only
   (`GLIBC_*`, and the FreeBSD libc equivalent; musl does not version its symbols): precise, but unversioned imports
   are never marked, and it needs the new version reader; (b) DT_NEEDED matched against a fixed list of runtime SONAMEs (`libc.so.6`, `libc.musl-*.so.1`,
   `libstdc++.so.6`, `libgcc_s.so.1`, ...): covers unversioned imports, but an import whose name is defined by more
   than one needed library is ambiguous, and must then stay unmarked; (c) both, (a) when a version is present and (b)
   otherwise. Neither option proves the provider at run time: a preloaded library (`LD_PRELOAD`) or a library loaded
   earlier can define the same name, and the file shows neither. So a mark is always a static assumption, recorded in
   its provenance (`known-name:<name>` with the evidence used), and the decision includes whether that assumption is
   accepted. A name exported by more than one library the importer needs is ambiguous under every option and stays
   unmarked. Until it is decided, T3 marks nothing by name, and its measurement target is not claimed.

**Decided (owner, 2026-11-17).** The owner asked for the options that make the product the most complete without
weakening `Complete`.
1. Propagation is on by default. It starts only from proven marks (the fixed list bound by decision 4, and
   instructions that never fall through), is bounded, and skips a function that is Partial for another reason.
2. `abort();` in pseudocode; `abort@plt` in the function list, the call graph and xrefs.
3. Yes: a function that reaches a no-return call may be Complete when it has at least one returning path, and every
   returning path is executed by the oracle and agrees with the compiled code. The paths through the no-return call
   are not compared, and the evaluator fails on them with `ir.eval_no_return`, so they can never be counted as
   agreeing. A function with no returning path has no successful comparison and stays Partial.
4. Option (c): the ELF symbol version when the import has one (a bounded `.gnu.version`/`.gnu.version_r` reader with a
   fuzz target), otherwise DT_NEEDED against the fixed runtime SONAME list. The static assumption (no interposition)
   is accepted and written into each mark's provenance, `known-name:<name>` with `version:<ver>` or
   `needed:<soname>`. A name exported by two needed libraries stays unmarked.

---

### G25 Language runtimes: Go, Rust, Objective-C, Swift (P1)

**Why.** A stripped Go binary still names every function in its runtime
tables. Objective-C binaries describe every class. Both reference tools use
this; Donkey ignores it.

**Donkey today.** Go function starts, names and build information (G25-T1, partial), Rust legacy and v0 demangling (G25-T2, partial) and a Swift `$s`/`$S` demangling subset (G25-T4, partial, docs-derived pairs); no Objective-C support.**Tasks.**

- **T0.** Task-level plan.
- **T1 [ground truth].** Go: `.gopclntab` (the 1.2, 1.16, 1.18 and 1.20
  layouts) for function names and ranges, module data, build information.
  Compare with the unstripped build.
- **T2.** Rust: the legacy and v0 mangling schemes (RFC 2603). Oracle:
  `rustfilt` output on a list of names.
- **T3.** Objective-C: class lists, method lists and selector references, so
  methods are named and `objc_msgSend` calls with a constant selector get a
  cross-reference. Oracle: `llvm-objdump --objc-meta-data`.
- **T4.** Swift: demangling (oracle: `swift demangle`). Type metadata later.

**Pitfalls.** These are parsers of untrusted bytes: bounded, with fuzz
targets.

#### G25-T0 task-level plan (written 2026-12-09, before any G25 code)

Checked against: the three loaders (`src/binary/elf.cpp` `parse_elf` puts every
section of an ELF image, `.gopclntab` included, into `BinaryImage::sections` with its
name from `.shstrtab` and never interprets the name; `src/binary/macho.cpp`
`parse_thin` names sections `"<segment>,<section>"` — `__TEXT,__text`,
`__TEXT,__unwind_info` — and reads only `LC_UUID`, `LC_MAIN`, `LC_UNIXTHREAD`,
`LC_FUNCTION_STARTS` and `LC_SYMTAB`, skipping every other load command by its size,
so there is no `LC_DYLD_INFO` or `LC_DYLD_CHAINED_FIXUPS` reading and no Mach-O
relocation handling anywhere; `src/binary/pe.cpp` `parse_pe` names sections from the
8-character header name or the COFF string table, and no PE section is named for a
Go runtime table); the section-lookup readers the new ones copy
(`read_eh_frame_of_image` finds `.eh_frame` by name in `src/binary/eh_frame.cpp`,
`read_unwind_info_of_image` finds `__TEXT,__unwind_info` in
`src/binary/unwind_info.cpp`, `find_section` in `src/binary/dwarf.cpp` accepts an ELF
name, a Mach-O name, or the part after the comma); the seed block of `analyze_pass`
in `src/analysis/analysis.cpp` (entry point, exported and typed function symbols,
call-target xrefs, PLT stubs, `.eh_frame`, `LC_FUNCTION_STARTS`, `__unwind_info`,
init/fini and `.pdata` starts become seeds, each gated by `executable_contains`, a
start only a table names is marked with a `Function::from_*` flag from
`include/donkey/analysis/cfg.h` and printed by `functions --json` in
`apps/donkey-cli/commands.cpp`, and a table that cannot be read in full makes the
analysis `partial` with a diagnostic while the other seeds stand); the demanglers
(`include/donkey/binary/demangle.h` `DemangleOptions` and the `demangle.*` codes,
`src/binary/demangle.cpp` and `src/binary/demangle_msvc.cpp`, reached from
`readable_name` in `src/ui/names.cpp` and from `demangled_name` in
`apps/donkey-cli/commands.cpp`, both of which try MSVC then Itanium and nothing
else); and the fuzz pattern (`fuzz/fuzz_eh_frame.cpp`, `fuzz/fuzz_xdata.cpp`,
`fuzz/fuzz_demangle.cpp`, one explicit target each in the root `CMakeLists.txt`
fuzz block, linked against `donkey::binary`).

Rules shared by T1 to T4:

1. New readers live in `donkey_binary` (explicit source list in the root
   `CMakeLists.txt`, headers in `include/donkey/binary/`, code in `src/binary/`),
   take a `BinaryImage` plus the file bytes, and never depend on decode, analysis
   or UI (DESIGN §2.3: `binary` depends on no other Donkey module). Demanglers are
   functions of the same target, like the existing two.
2. Every read is bounds-checked with `donkey/core/checked.h` and `ByteReader`,
   every result is a `Result<T>` with a stable dotted code, and every count taken
   from the file (functions, classes, methods, name length) has a named cap in the
   `kEhFrameMaxRecords` style before it sizes anything. No allocation is sized
   from file data without a cap (ledger rule 3).
3. Two failure shapes only, copied from the readers above: a fault that makes the
   whole table untrustworthy (bad magic or version, a table that runs past its
   section, a count over the cap) refuses the read with a stable code; a fault in
   one entry (a name offset outside its table, an unmapped pointer) skips that
   entry, counts it in a `malformed` field and returns the rest. Either way the
   analysis adds a `Status::Partial` diagnostic (`analysis.gopclntab_incomplete`,
   `analysis.objc_incomplete` and the like, as `analysis.eh_frame_incomplete`
   does) and keeps every other seed. Nothing crashes, and no start outside an
   executable section is ever seeded.
4. Reader-produced names are analysis names only, seeded exactly like symbol
   names: an existing symbol name wins over a runtime-table name, a stub name
   comes next, and the synthetic `sub_<hex>` name is last. A user rename in a
   project still wins over all of them, because that rule lives above this layer.
   Names are validated printable ASCII within the length cap before they are
   kept; an invalid name loses the name, not the function start (Go), or loses
   the entry (Objective-C classes).
5. Oracles are external tools run on the generating host, with their output
   recorded as checked-in expected data and a recipe: the `itanium-pairs.txt` and
   `tests/fixtures/unwind_info/PROVENANCE.md` pattern. `.github/workflows/ci.yml`
   installs no Go, no Rust, no Swift and no `llvm-objdump` (its steps are Python,
   CMake and Ninja, plus the apt packages of the GUI and R1 jobs), and whatever a
   runner image happens to carry is unpinned, so no required test may call an
   oracle live. Each fixture directory gets a `PROVENANCE.md` in the
   `tests/fixtures/cpp/PROVENANCE.md` shape (own source, pinned toolchain, exact
   commands, oracle output, SHA-256).
6. G25 changes seeds and names only. It does not change lifting, calling
   conventions or the decompiler's `Complete`, so a Go or Objective-C function is
   `Complete` only on the same evidence as any other.

**T1 [ground truth] — Go: `.gopclntab` function names and ranges.**

- **Goal.** Read the Go PC-to-line table (the 1.2, 1.16, 1.18 and 1.20 layouts) so
  a stripped Go binary gets every function start and name the table carries,
  compared against the unstripped build of the same source. Build information is
  read when a named section carries it; the `moduledata` struct itself is not
  parsed (its layout changes per Go release and is needed only to *find* a table
  that has no section, which is the PE case below).
- **Files.**
  - `include/donkey/binary/gopclntab.h`, `src/binary/gopclntab.cpp` (new):
    `GoFunction{start, size, name}`, a read result with the layout version, the
    functions, a `malformed` count and a `truncated` flag, `read_gopclntab(span,
    section_address, endian)` in the `read_eh_frame` shape, and
    `read_gopclntab_of_image(image, file)` in the `read_eh_frame_of_image` shape.
  - Root `CMakeLists.txt`: the new source in the `donkey_binary` list; no loader
    change is needed, because `parse_elf` and `parse_thin` already enumerate
    `.gopclntab` (ELF) and `__TEXT,__gopclntab` (Mach-O), the names the reader
    looks up. PE has no such section, so a PE image yields an empty result here
    (the `read_pdata_of_image` non-PE precedent); locating a PE table — through
    `runtime.firstmoduledata` when a symbol names it, or any other route — is a
    named follow-up after the ELF/Mach-O evidence, and T1 must not scan the file
    for the magic or guess.
  - `src/analysis/analysis.cpp` (seed block of `analyze_pass`, beside the
    `.eh_frame` block), `include/donkey/analysis/cfg.h` (`Function::from_gopclntab`
    beside `from_unwind`), `apps/donkey-cli/commands.cpp` (the `from_gopclntab`
    field beside `from_function_starts` in `functions --json`).
  - `tests/unit/gopclntab_test.cpp`, `tests/CMakeLists.txt` (unit list and one
    `cli.functions_go_json` test), `tests/fixtures/go/` (source, stripped and
    unstripped binaries, expected list, `PROVENANCE.md`),
    `fuzz/fuzz_gopclntab.cpp` plus its root-`CMakeLists.txt` target.
- **Steps.**
  1. Dispatch on the 32-bit magic at offset 0, read in the image's byte order:
     `0xfffffffb` (Go 1.2), `0xfffffffa` (1.16), `0xfffffff0` (1.18),
     `0xfffffff1` (1.20). The layouts are implemented from Go's public
     `runtime/symtab.go` (`pcHeader`, `moduledata`, `_func`) at those releases, in
     our own words, one decoder per layout: a common prefix (magic, two pad
     bytes, quantum/minLC, pointer size), then per-version counts and table
     offsets, a functab whose entries are pointer-sized `(pc, funcdata)` pairs in
     1.2/1.16 and `(entryoff, funcoff)` 32-bit pairs in 1.18/1.20, and `_func`
     records whose first field and field sizes differ accordingly. The name of a
     function is the NUL-terminated string at `funcnameOffset + nameoff`.
  2. Validate before trusting: pointer size is 4 or 8 and matches the image,
     quantum is 1, 2 or 4, every table offset lies inside the section
     (`checked::in_range`), the functab of `nfunc + 1` entries fits (checked
     multiply), and `nfunc` is at most the cap (`1 << 20`, the other readers'
     cap). A function's range is its entry to the next entry (the last functab
     entry is the end sentinel, so no size is read from the file); an empty or
     decreasing range, a `_func` offset outside the pcln table, a name offset
     outside the funcname table or a name with no NUL inside the section makes
     that entry malformed, not the table.
  3. Unknown magic, a header cut short, or a functab that runs past the section
     refuses the whole read: `Status::Unsupported` and `gopclntab.unknown_version`
     for a magic outside the four, `gopclntab.bad_header` and
     `gopclntab.truncated` for the rest. The analysis then records the diagnostic
     as Partial and seeds nothing from Go; the image still opens and decompiles
     from its other seeds. Truncation and unknown versions are therefore a
     stated limitation, never a crash and never a guess at a layout.
  4. Analysis: each function whose start `executable_contains` admits becomes a
     seed marked `from_gopclntab`, and its `[start, start+size)` range joins the
     ranges the gap heuristic treats as inside a function, so G24 does not invent
     starts inside Go functions. A nonzero `malformed` count or the `truncated`
     flag makes the analysis Partial with `analysis.gopclntab_incomplete`.
  5. Build information: read only from a section the fixture is shown to carry
     (the PR records the names its ELF and Mach-O fixtures actually have:
     `.go.buildinfo` on ELF, the `__go_buildinfo` section on Mach-O). The result
     carries the parsed Go version and module path when present, an empty string
     and no diagnostic when absent; the `\xff Go buildinf:` blob is never searched
     for across the file.
- **Ground truth and CI.** One own-source Go program (a `main` package with a few
  named functions, one reached only through a function value). Fixtures are built
  with a pinned Go version, `GOOS=linux GOARCH=amd64` and `GOOS=darwin
  GOARCH=arm64`, unstripped and stripped (`-ldflags="-s -w"` and `strip`); the
  expected list is `go tool nm` on the unstripped build. The test reads the
  *stripped* fixture and compares every start and name with that list. The old
  layouts (1.2, 1.16) get synthetic byte-built tables in the test, in the builder
  style of `tests/unit/eh_frame_test.cpp`, so no historical toolchain is needed.
  CI has no Go (rule 5 above): the fixtures and expected list are checked in and
  the regeneration commands live in `tests/fixtures/go/PROVENANCE.md`.
- **Tests.** `GoPcLnTab.ReadsTheStrippedFixtureAgainstTheUnstrippedBuild` (both
  fixtures, every function), `GoPcLnTab.DispatchesTheFourLayouts` (the synthetic
  tables; one function each, hand-computed), `GoPcLnTab.UnknownVersionIsRefused`,
  `GoPcLnTab.TruncatedTableIsRefused`, `GoPcLnTab.MalformedEntriesAreSkippedAndCounted`,
  `GoPcLnTab.AnImageWithoutATableYieldsNothing` (`tiny-elf-x86_64`),
  `Analysis.GoTableSeedsAStrippedBinary` (every user function found and named,
  `from_gopclntab` set, none wrongly named), `cli.functions_go_json`. The fuzz
  harness feeds raw bytes as one section, accepts only `gopclntab.` codes, and
  asserts strictly increasing starts, nonzero sizes and the count cap; seeds are
  the synthetic tables and the fixture's own `.gopclntab` extracted into
  `tests/fuzz/corpus/gopclntab/`.
- **Done when.** The stripped fixtures yield exactly the ground-truth function
  set (before T1 a stripped Go binary is seeded only by its entry point and call
  targets, which the PR measures and reports), the four layouts pass, and the
  fuzz target runs clean locally for 60 s with the run recorded in the PR.
- **Pitfalls.** Go names (`main.main`, `runtime.main`) are not C identifiers;
  they are kept as function names and the existing `is_c_identifier` gate decides
  what pseudocode prints. The table lives in a non-executable section, so its
  bytes are never swept as code. Mach-O section lookup must use the
  `"<segment>,<section>"` string the loader built, as `read_unwind_info_of_image`
  does.

**T2 — Rust: legacy and v0 demangling.**

- **Goal.** Demangle both Rust schemes so Rust symbols print readably, and stop
  legacy names (`_ZN...E`) from taking the Itanium path, where they print with
  their hash component or not at all.
- **Files.**
  - `include/donkey/binary/demangle.h`: `is_rust_name`, `demangle_rust(name,
    options)` beside the Itanium and MSVC pair, same `DemangleOptions` limits and
    `demangle.*` codes. `src/binary/demangle_rust.cpp` (new, its own parser class
    like `MsvcParser` in `src/binary/demangle_msvc.cpp`; the Itanium tree printer
    in `src/binary/demangle.cpp` is not reused).
  - Root `CMakeLists.txt`: the new source in the `donkey_binary` list.
  - `src/ui/names.cpp` (`readable_name`) and `apps/donkey-cli/commands.cpp`
    (`demangled_name`): try Rust *before* Itanium, because a legacy name is also
    `_Z`-prefixed; both files need the same order or the two surfaces disagree.
  - `tests/unit/demangle_rust_test.cpp`, `tests/CMakeLists.txt` (unit list, one
    `cli.info_demangles_rust_exports` test), `tests/fixtures/rust/` (own source,
    legacy and v0 binaries, `rust-pairs.txt`, `PROVENANCE.md`),
    `fuzz/fuzz_demangle.cpp` (dispatch Rust names to the new entry point; no new
    target).
- **Steps.** Detection: a name is Rust when, after the one extra Mach-O
  underscore the existing spellings already strip, it starts `_R` (v0) or `_ZN`
  and ends its path with the legacy hash form (a final length-prefixed `h`
  element of 16 hex digits, optionally followed by `.llvm.<hex>`).
  Legacy: read the length-prefixed elements, decode the `$...$` escapes (`$SP$`,
  `$BP$`, `$RF$`, `$LT$`, `$GT$`, `$LP$`, `$RP$`, `$C$` and `$u<hex>$` unicode),
  drop the hash element, and join with `::`. v0 (RFC 2603): parse the path
  grammar — crate, inherent and trait impls, generic arguments with basic types,
  backreferences `B<base62>`, punycode identifiers, binders and lifetimes
  (printed or dropped exactly as the oracle spells them), `const` arguments and
  function-pointer types — and print in `rustfilt`'s spelling. Anything outside
  that grammar (an unknown basic type, a backreference past the start of the
  input, a truncated length) is `demangle.syntax` or `demangle.unsupported`,
  never a best-effort string, and the input, depth and output caps of
  `DemangleOptions` apply throughout.
- **Oracle and CI.** `rustfilt` on the generating host, over symbols from an own
  source crate (nested modules, a generic function, a trait impl, a closure)
  built twice with `rustc -C symbol-mangling-version=legacy` and `=v0` at a
  recorded rustc version; the pairs file is checked in like
  `tests/fixtures/cpp/itanium-pairs.txt`. CI installs no rustc or rustfilt, so
  the pairs are the evidence. A small checked-in cdylib fixture carries the
  `cli.info_demangles_rust_exports` test, in the shape of
  `cli.info_demangles_itanium_exports`.
- **Tests.** `RustDemangle.LegacyPairsMatchRustfilt`,
  `RustDemangle.V0PairsMatchRustfilt` (both read the pairs file through
  `DONKEY_FIXTURE_DIR` in the `Demangle.ItaniumCorpus` style: a pair the demangler
  calls unsupported is printed and counted, and the unsupported set must equal
  the residual list recorded in `PROVENANCE.md`, so a new unsupported name is a
  failure, not a silent skip), `RustDemangle.TheHashAndLlvmSuffixAreDropped`,
  `RustDemangle.MalformedNamesAreRefused` (bad length, bad punycode, backreference
  before the start, legacy name whose hash element is malformed),
  `RustDemangle.LegacyNamesAreNotItanium` (the dispatch order, through
  `is_rust_name` before `is_itanium_name`).
- **Done when.** Every legacy pair matches `rustfilt` exactly, every v0 pair
  matches or is in the recorded unsupported residual, and `fuzz_demangle` runs
  clean locally for 60 s with Rust seeds added under
  `tests/fuzz/corpus/demangle/`.
- **Status:** PARTIAL (2026-12-09). Done: `demangle_rust`
  (`src/binary/demangle_rust.cpp`) for both schemes — legacy elements with
  `$...$` escapes, `..` and the dropped hash element, and the v0 grammar
  (crate/inherent/trait/impl-paths, generic and const arguments, basic and
  composite types, function-pointer and `dyn` types with binders, lifetimes,
  associated bindings, back references and Punycode identifiers) — tried
  before Itanium in both display paths (`readable_name` in
  `src/ui/names.cpp`, `demangled_name` in `apps/donkey-cli/commands.cpp`), so
  a legacy `_ZN` name no longer takes the Itanium path. Evidence:
  `RustDemangle.LegacyPairsMatchRustfilt` and
  `RustDemangle.V0PairsMatchRustfilt` over `tests/fixtures/rust/rust-pairs.txt`
  (own crate `sample.rs` built with rustc 1.100.1 in both manglings;
  `rustfilt` 0.2.2 output recorded once, see that directory's
  `PROVENANCE.md`): 109 of 109 legacy pairs and 109 of 109 v0 pairs match
  exactly, with no recorded unsupported residual. Malformed names (bad
  length, bad Punycode, a back reference at or after itself, a malformed
  legacy hash element) are `demangle.syntax`/`demangle.unsupported` and keep
  the raw name. The CLI tests `cli.info_demangles_rust_exports` (v0) and
  `cli.info_demangles_rust_legacy_exports` (legacy) run on checked-in ELF
  objects from `exports.rs` instead of the cdylib sketched above: a cdylib
  exports only its `extern "C"` names, while the objects carry the same
  mangled globals a linked image would. Not done (refused, never guessed):
  versioned v0 names, `$` vendor suffixes, const arguments of float, unit or
  never types or of non-basic types, and legacy names without the strict
  hash form; `fuzz_demangle` dispatches Rust names to the new entry point
  with seeds under `tests/fuzz/corpus/demangle/`.

**T4 — Swift: demangling. Type metadata stays out.**

- **Goal.** Demangle the `$s`/`$S` scheme so Swift symbols print readably. No
  reflection or type-metadata section is read in T4 (the ledger's "type metadata
  later"); those sections stay ignored, as they are today.
- **Files.** Same shape as T2: the `is_swift_name`/`demangle_swift` pair in
  `include/donkey/binary/demangle.h`, `src/binary/demangle_swift.cpp`, the root
  source list, the same two display call sites (`src/ui/names.cpp`,
  `apps/donkey-cli/commands.cpp`; the Swift prefix is disjoint from `_Z` and `?`,
  so the order only has to stay consistent), `tests/unit/demangle_swift_test.cpp`,
  `tests/CMakeLists.txt`, `tests/fixtures/swift/`, and the `fuzz_demangle`
  dispatch.
- **Steps.** Accept `$s...` and `$S...`, and the Mach-O spelling with one extra
  leading underscore (`_$s...`, stripped exactly once as `itanium_spelling` does
  for `__Z`). Parse the public mangling grammar (implemented from the Swift
  ABI's Mangling document, not from any demangler's source): module, entity kind
  (function, variable, subscript, initializer, accessor), nominal types, tuple
  and function types, generic arguments and the standard substitutions
  (`s` for the Swift module, `Si` for `Swift.Int` and the rest), printed in
  `swift demangle`'s spelling. The pre-4.2 `_T` mangling is `demangle.unsupported`
  by decision, recorded as such, not guessed. Caps and codes are T2's.
- **Oracle and CI.** `swift demangle` on a host with a Swift toolchain, over
  symbols from an own source file (a struct with methods, a generic function, a
  computed property, an enum case), recorded into `swift-pairs.txt` with the
  Swift version in `PROVENANCE.md`. CI installs no Swift, so the pairs are the
  evidence; the macOS runner image's incidental Swift is unpinned and must not
  become the oracle. One small checked-in Mach-O fixture built with `swiftc` on
  the generating host carries `cli.info_demangles_swift_exports`, in the shape of
  the `tiny-macho-arm64` tests.
- **Tests.** `SwiftDemangle.PairsMatchSwiftDemangle` (the pairs discipline of
  T2, unsupported set equals the recorded residual),
  `SwiftDemangle.MachOPrefixUnderscoreIsStripped`,
  `SwiftDemangle.OldManglingIsUnsupported`, `SwiftDemangle.MalformedNamesAreRefused`.
- **Done when.** The pairs match or are recorded residuals, the Mach-O
  underscore case passes, and `fuzz_demangle` runs clean locally for 60 s.
- **Status:** PARTIAL (2026-12-10). Done: `demangle_swift`
  (`src/binary/demangle_swift.cpp`), a postfix stack demangler for the implemented
  subset of the `$s`/`$S` grammar — modules and nominal and protocol types, standard
  substitutions and known modules, bound-generic types with the Array, Dictionary and
  Optional spellings, tuples, function types (`async`, `throws` and typed throws,
  `@Sendable`, global actors, `@convention(c)`/`(block)`/`(thin)`), generic parameters
  and signatures with protocol requirements, substitutions, and the function, variable,
  subscript and allocating/non-allocating constructor entities plus the static marker. The
  Mach-O underscore case is a unit test on a synthetic name; no `swiftc`-built fixture exists
  (no Swift toolchain on the generating host), and the corpus is documentation-derived, not
  recorded from `swift demangle`.
  Not done (refused, never guessed): the `_T` mangling (by decision), type-metadata and
  thunk globals (type metadata stays out of T4), extensions, closures and other `f`
  entities, associated types, word substitutions and Punycode identifiers, operator
  identifiers, nested bound-generic levels, consecutive substitution lists, generic
  requirements other than protocol requirements, and generic indexes past `Z`;
  `fuzz_demangle` dispatches Swift names after Rust, Itanium and MSVC, with seeds under
  `tests/fuzz/corpus/demangle/`.

**T3 — Objective-C: class lists, method lists and selector references.**

- **Goal.** Name Objective-C classes and methods and seed each method's `imp` as
  a function, so a stripped Mach-O binary's methods are found and named
  (`-[Foo bar:]`, `+[Foo bar:]`) and an `objc_msgSend` call site's selector can be
  resolved. This is the only G25 task that needs a loader change, and the only
  one whose input can be unreadable in principle (below), so it goes last.
- **Files.**
  - `include/donkey/binary/objc.h`, `src/binary/objc.cpp` (new):
    `ObjcClass{name, address, methods}`, `ObjcMethod{selector, imp, types}`,
    a read result with classes, a selector-reference map (slot address to
    selector string), a `malformed` count and the chained-fixups refusal,
    `read_objc_of_image(image, file)` in the `read_unwind_info_of_image` shape
    (Mach-O only; ELF and PE yield an empty result — the GNU Objective-C runtime
    tables on ELF are out of scope for v1 and stay ignored).
  - `src/binary/macho.cpp` (`parse_thin`) and `include/donkey/binary/image.h`:
    record the presence of `LC_DYLD_CHAINED_FIXUPS` (and its file range) on
    `BinaryImage`, beside the `function_starts_offset`/`_size` fields, instead of
    skipping the command by size. No other loader change: the class list and
    selector sections are already enumerated as `__objc_classlist` (in `__DATA`
    or `__DATA_CONST`), `__objc_selrefs` and `__objc_methname` sections.
  - `src/analysis/analysis.cpp` (seed block; `AnalysisResult::selector_refs`
    beside `import_slots` in `include/donkey/analysis/analysis.h`),
    `Function::from_objc` in `include/donkey/analysis/cfg.h`, the
    `from_objc` field in `functions --json`, and the xrefs `to_name` resolution
    in `apps/donkey-cli/commands.cpp`.
  - Root `CMakeLists.txt` (source list and fuzz target), `tests/CMakeLists.txt`,
    `tests/unit/objc_test.cpp`, `tests/fixtures/objc/` (own `.m` source, stripped
    x86_64 and arm64 binaries, expected list, `PROVENANCE.md`),
    `fuzz/fuzz_objc.cpp`, which follows `fuzz/fuzz_xdata.cpp` (the input is a
    whole file: `parse_binary`, then `read_objc_of_image`).
- **Steps.**
  1. Gate on pointer encoding first. `parse_thin` today reads no dyld fixup
     information, so a pointer read from the file is a plain virtual address only
     in an image with no chained fixups. When the recorded fields say chained
     fixups are present, the reader refuses with `objc.chained_fixups` and the
     analysis is Partial with that diagnostic: encoded pointers are never
     interpreted as addresses. Decoding chained fixups is separate work and not
     smuggled into T3. (An `MH_OBJECT` with relocations is likewise out of
     scope: nothing applies its relocations today.)
  2. Walk the class list: each entry is one pointer-sized address of a `class_t`;
     the `data` pointer (with the documented `FAST_DATA_MASK` bits stripped from
     the public Objective-C runtime headers) leads to `class_rw_t`, then to the
     read-only `class_ro_t` holding the class name and the base method list. A
     metaclass (`isa` chain) is walked the same way for class methods. Every
     chased pointer is turned into a file offset with
     `BinaryImage::va_to_file_offset` and checked before it is read; an unmapped
     or misaligned pointer makes that class malformed and skipped, and the count
     is reported.
  3. Walk each method list: `entsizeAndFlags` and `count` first (both capped:
     classes, methods per class and total methods have named limits, and the
     count is cross-checked against the bytes remaining in the section the list
     lies in), then entries in either form the flag selects — three pointers
     (selector, types, imp), or the relative form (three 32-bit offsets from the
     entry) when the `0x80000000` flag is set. Selector and types are bounded
     C strings at their addresses; an `imp` of 0 or outside every executable
     section is kept in the result with its selector but seeds nothing (the
     analysis gate decides, as for every seed).
  4. Selector references: each `__objc_selrefs` slot holds a pointer to a
     selector string; the reader returns slot address to string for the slots it
     could read. Analysis exposes the map as `AnalysisResult::selector_refs` and
     the CLI resolves an xref whose target is a slot through it. Associating a
     selector with the preceding `objc_msgSend` call instruction needs
     block-local dataflow over the instructions that load the slot; that is a
     recorded follow-up (`fold_aarch64_data_references` in
     `src/analysis/analysis.cpp` is the precedent), not part of T3, and T3 must
     not guess the association from proximity in the byte stream.
  5. Analysis: every `imp` an executable section admits becomes a seed marked
     `from_objc`, named `-[Class selector]` or `+[Class selector]`, with symbol
     names still winning (rule 4 above) and the first class in class-list order
     winning a shared `imp`. Method `types` strings are kept in the reader
     result and not parsed into prototypes in T3. A nonzero malformed count makes
     the analysis Partial with `analysis.objc_incomplete`.
- **Oracle and CI.** `llvm-objdump --objc-meta-data` on the unstripped builds of
  an own `.m` source (two classes, a subclass, a category, class and instance
  methods, one method reached only through the class list, one selector used
  only at a send site), built in the `tests/fixtures/unwind_info` style (clang
  and `ld64.lld` with `--target=...-apple-macos13`, then `llvm-strip`), for
  x86_64 and arm64. Classes, selectors and `imp` addresses from the oracle are
  recorded in `PROVENANCE.md` and as the expected list. CI installs no
  `llvm-objdump`, so the recorded list is the evidence. A chained-fixups image
  is covered by construction in the test (a `BinaryImage` with the recorded
  fields set), not by a fixture, unless the generating host's linker can emit
  one; if it cannot, the PR says so rather than claiming the case.
- **Tests.** `Objc.ReadsClassesAndMethodsOfTheFixtures` (both architectures,
  equal to the recorded oracle list),
  `Analysis.ObjcMethodsSeedAStrippedBinary` (every oracle `imp` found, named and
  marked `from_objc` in the stripped fixtures),
  `Objc.SelectorRefsResolveToStrings`, `Objc.ChainedFixupsAreRefusedNotGuessed`,
  `Objc.MalformedClassPointerIsSkippedAndCounted` (a fixture copy with one class
  pointer overwritten, built in the test from the fixture bytes),
  `Objc.NonMachOYieldsNothing`, `cli.functions_objc_json`.
- **Done when.** On both stripped fixtures every oracle method is seeded and
  named, selector slots resolve, the chained-fixups gate is tested, and the
  fuzz target runs clean locally for 60 s over the fixtures with its run
  recorded in the PR.
- **Status:** PARTIAL (2026-12-10). Done: `read_objc_of_image` (`src/binary/objc.cpp`) walks
  `__objc_classlist` to each `class_t`'s `class_ro_t` (name, base methods), the metaclass
  through `isa` for class methods, both method-list forms (absolute pointers, and relative
  per-field offsets whose selector reaches a selref slot unless the direct flag is set), and
  the `__objc_selrefs` slot-to-selector map. `parse_thin` records `LC_DYLD_CHAINED_FIXUPS`
  (`BinaryImage::chained_fixups_offset/_size`, next to the function-starts fields) and the
  header filetype; an image with Objective-C sections and chained fixups is refused whole
  (`objc.chained_fixups`, never decoded as plain pointers), as is an MH_OBJECT
  (`objc.object_file`). Every chase is bounds-checked against the image (`va_to_file_offset`
  plus a checked read), counts are capped (classes, methods per list and in total, selrefs,
  name length), a counted fault skips one class/list/entry and makes the analysis Partial
  (`analysis.objc_incomplete`) while the rest stands, and selector slots resolve in
  `AnalysisResult::selector_refs` and the CLI xrefs `to_name` ΓÇö with, as step 4 records, no
  guessed association to an `objc_msgSend` call site. Analysis seeds each executable `imp`
  marked `Function::from_objc`, named `-[Class selector]`/`+[Class selector]` below symbol
  and stub names, the first class in class-list order winning a shared imp (method `types`
  kept in the reader result, unparsed). Evidence: `Objc.ReadsClassesAndMethodsOfTheFixtures`,
  `Objc.SelectorRefsResolveToStrings`, `Objc.ChainedFixupsAreRefusedNotGuessed`,
  `Objc.MalformedClassPointerIsSkippedAndCounted`, `Objc.CorruptMetadataIsSkippedAndCounted`,
  `Objc.MethodWithImpOutsideCodeIsKeptButSeedsNothing`, `Objc.TruncatedInputIsDiagnosed`,
  `Objc.LimitsAreEnforced`, `Objc.NonMachOYieldsNothing`, `Objc.ObjectFileIsRefused`,
  `Analysis.ObjcMethodsSeedAStrippedBinary`, `Analysis.ObjcNameLosesToASymbolName`,
  `cli.functions_objc_json` and `cli.xrefs_objc_selref_json` over
  `tests/fixtures/objc/` ΓÇö **synthetic hand-built fixtures, not oracle-verified**: the
  generating host has no `llvm-objdump` (checked 2026-12-10), so `make_sample_objc.py`
  builds the x86_64 (absolute lists) and arm64 (relative lists) images by hand (2 classes,
  5 methods, 6 selrefs, one shared imp, one chained-fixups variant; see that directory's
  `PROVENANCE.md` for the exact tables, hashes and the unrun `llvm-objdump` recipe).
  `fuzz_objc` follows `fuzz_xdata` (whole file: `parse_binary`, then the reader; seeds
  under `tests/fuzz/corpus/objc/` from the same generator). Two plan wordings are corrected
  against the oracle's printed layout, recorded here rather than followed literally: on
  disk `class_t.data` names the `class_ro_t` directly (the `class_rw_t` is the
  runtime-realized in-memory form, as `llvm-objdump`'s printer shows), and a relative
  method's offsets are per-field with the selector indirect through a selref slot. Not
  done: decoding chained fixups (modern arm64e images read nothing),
  protocols and `__objc_nlclslist`, and any 32-bit
  fixture (the 32-bit offsets are implemented, unexercised).
  **Follow-up (2026-12-10, stacked on this task): the selector-to-send association.**
  Analysis now emits a data xref from a direct call (or tail jump, through a provable
  one-jump thunk) to a function named `objc_msgSend` ΓÇö by import name, stub target, or
  symbol name, normalised for a Mach-O leading underscore and an `@plt` suffix ΓÇö to the
  selref slot when the selector register (`rsi` on x86-64 System V, `x1` on AAPCS64, the
  second argument in `src/ir/abi.cpp`) provably holds that slot's contents in the same
  basic block: a 64-bit load from the slot (RIP-relative on x86-64; `adrp`/`adr`/`add`
  address tracking plus `ldr`/`ldur` on AArch64), or a register copy of a register that
  holds it, with no intervening write to the register, call, control flow, or store that
  could overwrite the slot (a store to the slot, or through an untracked register,
  taints later loads in the sweep). The xref target is the slot, so the CLI's existing
  `to_name` resolution prints the constant selector. Anything unprovable ΓÇö wrong
  register, clobbered register, non-selref load, `lea` of the slot, a 32-bit load, a
  stack-spilled or cross-block load, an indirect call ΓÇö gets no xref. No receiver is
  followed and no method `imp` is named (the reader exposes no class-reference slots).
  The plan names only `objc_msgSend`, so the `objc_msgSendSuper` family is excluded; a
  Mach-O `__stubs` entry is unnamed today (no `__stubs` reader, G15), so the association
  fires on Mach-O only where a stub carries a name. Evidence:
  `Analysis.ObjcMsgSendCallsGetSelectorXrefs` (proven and copied loads xref; wrong-register,
  clobbered and non-selref loads do not, on both synthetic fixtures),
  `Analysis.ObjcMsgSendAssociationNeedsObjcMetadata` and `cli.xrefs_objc_msgsend_json`; the
  two `objc_msgsend_*` fixtures' sender cases, stub and LC_SYMTAB symbol are in
  `tests/fixtures/objc/PROVENANCE.md`. Still PARTIAL overall for the residuals above.
  **Follow-up (2026-12-11, stacked on this task): categories.** `read_objc_of_image` now
  walks `__objc_catlist`: each entry is a `category_t` {name, cls, instanceMethods,
  classMethods, protocols} (the public runtime header's field order), its `cls` resolved
  against the classes read from `__objc_classlist`, and both method lists read in the
  absolute and relative forms through the same code path as a class's (the protocol
  pointer is not walked). A category on a listed class becomes
  `ObjcMetadata::categories`, and analysis names and seeds its executable `imp`s
  `-[Class(Category) selector]` / `+[Class(Category) selector]`; classes are processed
  first, so a class still wins a shared `imp`. A category whose class is not listed is an
  orphan: skipped, counted in `malformed`, and the analysis Partial with
  `analysis.objc_incomplete` -- never attached to a guessed class. The catlist is capped
  (`kObjcMaxCategories`, `objc.too_many_categories`) and gated like the classlist
  (chained fixups and MH_OBJECT refused whole; a catlist outside the file refused).
  Evidence, over the regenerated synthetic fixtures (two categories: `Foo(Extras)` on the
  listed Foo, and `Ghost(Orphan)` orphaned on the deliberately unlisted Ghost):
  `Objc.ReadsClassesAndMethodsOfTheFixtures`,
  `Analysis.ObjcCategoryMethodsSeedAStrippedBinary` (the three Extras methods named and
  `from_objc`, the ghost imp never seeded, the Partial diagnostic present),
  `Objc.TruncatedCatlistIsSkippedAndCounted` (a catlist size cut to one and a half
  entries) and `Objc.LimitsAreEnforced`; `fuzz_objc` checks the category caps. Still no
  oracle run (`llvm-objdump` remains absent on the generating host).
- **Pitfalls.** On arm64e the pointers in the class struct are authenticated or
  obscured beyond the mask in step 2; a class whose fields do not validate as
  mapped addresses is malformed and skipped, never repaired by clearing bits
  until something maps. `superclass` and `isa` chains can cycle in a crafted
  file: the walk is bounded by the class cap and a visited set, not by trust in
  the file. Class and selector strings are untrusted bytes and go through the
  same printable/length validation as every other name (rule 4).

**Order: T1 (Go), then T2 (Rust), then T4 (Swift), then T3 (Objective-C).**

1. **Go first** because it is the only task that adds function *discovery* on
   stripped binaries — the measured win the rest of G25 does not have — and the
   cheapest parse of the four: everything it needs is offsets inside one
   section, with no pointer chasing, no relocations and no loader change, seeded
   through the exact path `.eh_frame` and `LC_FUNCTION_STARTS` already proved.
   Its ground truth is also the strongest available here (the unstripped build's
   own symbol list).
2. **Rust second** because it is self-contained in `donkey_binary`, reuses the
   pairs-file and `fuzz_demangle` harness whole, and fixes a wrong answer users
   can already see (legacy Rust names through the Itanium demangler).
3. **Swift third**, as a demangler of the same shape done while T2's harness is
   fresh; its metadata is explicitly deferred, so nothing here can regress.
4. **Objective-C last** because it needs a loader change, chases pointers
   through four section kinds, has two method-entry encodings, and on modern
   arm64e images may be unreadable until chained fixups are decoded — a
   limitation that then belongs to one gated task instead of to all of G25.

### G26 Processor strategy (P1) [owner decision]

**Why.** G13 decodes four more instruction sets but lifts none of them. A
hand-written, verified lifter per instruction set is the bottleneck between
three architectures and the dozens the reference tools cover.

**Options.**

- **A. Hand-written lifters**, each checked by the differential oracle under
  `qemu-user`. Consistent with today's design. Slow.
- **B. SLEIGH specifications.** Ghidra's processor descriptions are
  Apache-2.0. A C++ SLEIGH engine turns bytes into p-code, and a translator
  turns p-code into Donkey IR, checked by the same oracle. This is the
  fastest route to breadth. It adds a large third-party component and a
  second IR to keep honest.
- **C. Both.** Hand-written for the instruction sets that matter most
  (x86-64, AArch64, then ARM and RISC-V), SLEIGH for the rest.

**Tasks.**

- **T0.** A spike on one instruction set that Donkey decodes but does not
  lift (RV64 or A32): corpus functions to p-code, to Donkey IR, through the
  oracle. Report coverage, binary size, build time, the licence inventory,
  and whether the engine builds without a JVM. No product code is merged.
- The decision is recorded in `AGENTS.md` under "Settled decisions". The
  tasks after T0 are written then.

**Until the decision.** G13 continues by hand: Thumb decoding, then A32 and
RV64 lifting.

**Pitfalls.** "Verified IR" does not bend. Whatever produces the IR, a
Complete result is one that the oracle executed.

### G27 Emulation (P2)

**Why.** Ghidra has a p-code emulator, and IDA Pro has Appcall and emulator
plug-ins. Users decrypt strings and unpack code with them.

**Donkey today.** The IR interpreter (`include/donkey/ir/eval.h`) runs in the
tests only.

**Tasks.**

- **T0.** Task-level plan.
- **T1.** Emulate one function from the CLI with given register and memory
  inputs over the image's bytes. Bounded steps and memory. An unmodelled
  operation stops the run with a diagnostic.
- **T2.** A memory model (sections copy-on-write, a stack, a stub heap) and
  hooks for imported functions. **PARTIAL (library + CLI subset)
  2026-12-10:** the opt-in writable image copy (`IrEvalMemory`'s
  `writable_image` argument; the file span is copied and never written, the
  read-only default is unchanged), a zero-filled free-less stub heap
  (deterministic lowest-fit placement at or after the highest mapped region,
  CLI default 1 MiB, at most 64 MiB counted in `emulation_memory_bounds`;
  allocation past its end stops with `emulation.heap_exhausted`), and
  `IrEvalOptions::import_hook` (tried after no-return, library models and
  callee IR; the hook sees target, `call_names` name, argument values,
  registers, the run's memory and `allocate`, and its return value, register
  writes and charged steps flow back; a declined or absent hook stops with
  `ir.eval_call` as before). The CLI exposes `--writable-image`,
  `--heap-size N` and repeatable `--import-return NAME_OR_ADDRESS=VALUE`
  (matched against `call_names`/unresolved calls and the analysis's import
  names and addresses, unmatched specs refused before running; the heap base
  and size are echoed in `inputs`). Evidence:
  `Emulation.WritableImageWritesStayInTheCopy`,
  `Emulation.ImportHookSuppliesResultAndMemory`,
  `Emulation.DeclinedHookStopsAsIrEvalCall`,
  `Emulation.HeapAllocatesInsideItsRegionAndStopsPastIt`,
  `Emulation.HookStepsAreChargedToTheBudget`, and `cli.emulate_*` (the
  writable-image check script hashes the raw fixture before and after).
  Partial because the CLI hook answers a fixed return value only and the
  heap has no free (both as planned); T3/T4 remain TODO.
  The library-level `make_standard_import_stubs` (`EmuStubs.*`) answers twelve
  common imports within string, allocation and step limits; the CLI does not install
  it and it reads no 32-bit stack argument.
- **T3.** In the desktop app: emulate a selection and keep the result as a
  comment or a data definition.
- **T4.** Start from a debugger stop (registers and memory of the live
  target).

**Pitfalls.** Emulation never runs native code. Opening a file still never
executes it.

#### G27-T0 task-level plan (written 2026-12-09, before any G27 code)

Checked against: `include/donkey/ir/eval.h` and `src/ir/eval.cpp` (the whole
interpreter), `include/donkey/ir/ir.h` (`IrFunction`, `IrStatement`,
`IrParameter`), `include/donkey/ir/lift.h` and `src/ir/lift.cpp`,
`include/donkey/ir/libc_models.h`, `include/donkey/binary/image.h`,
`include/donkey/debug/debug.h` and `include/donkey/debug/controller.h`,
`apps/donkey-cli/main.cpp`, `apps/donkey-cli/commands.h`,
`apps/donkey-cli/commands.cpp` and `apps/donkey-cli/json.h`,
`tests/unit/decompiler_corpus_test.cpp` and `tests/unit/ir_test.cpp` (how the
tests drive the interpreter today), `src/ui/decompiler_view.cpp`,
`src/ui/workspace.h`, `src/ui/session.h` and `src/ui/debugger_view.cpp`, and the
source lists in `CMakeLists.txt` and `tests/CMakeLists.txt`.

**The honesty rule, restated for every task below.** Emulation interprets the
*lifted and verified* IR (`lift_function` then `verify_ir`) over a copy of the
image's bytes. It never executes the file's native code, never launches the
debugger, and opening a file still never executes it (`load_binary` is
parse-only; the CLI usage footer says so). Anything the interpreter cannot model
stops the run with a diagnostic; no register or memory value is invented to keep
going. The JSON-RPC server (`serve`, `batch`) is out of scope: API coverage is
G31's.

**What exists today (`eval.h`/`eval.cpp`), exactly.** One entry point:

- `IrEvalMemory(const BinaryImage&, std::span<const std::byte> file)` maps each
  section with `virtual_size` in 1..256 MiB as a *read-only* flat copy (file
  bytes zero-extended to `virtual_size`); a section over 256 MiB is *silently
  skipped*. `add_region(base, std::vector<std::uint8_t>, writable = true)` adds
  a caller-owned flat region (whole bytes copied in; overlap refused). `read`/
  `write(address, size, value)` assemble little-endian integers of at most 8
  bytes that must lie inside one region. `region(base)` returns the bytes of the
  region starting *exactly* at `base`. There is no region enumeration, no dirty
  tracking and no fault callback.
- `IrEvalOptions`: `architecture`, `convention` (`SysV64`/`Win64`/`Aapcs64`/
  `Cdecl32`), optional `thread_canary`, `max_steps` (default 1,000,000),
  `stack_top` (default `0x7fff'f000'0000`), `stack_size` (default 64 KiB), the
  callee resolver `callees` (a pointer to `std::function<const IrFunction*(uint64_t)>`),
  and the internal `call_depth`/`call_stack_pointer`.
- `evaluate_ir(const IrFunction&, std::span<const std::uint64_t> arguments,
  IrEvalMemory&, const IrEvalOptions&)` returns `IrEvalResult{return_value,
  steps}`. Arguments are positional integers placed by ABI (named FP register
  parameters first, `evaluate_ir` in `eval.cpp`); the stack pointer is forced
  to `stack_top - 1024`, a fake return address `0xdead0000` is written, and at
  depth 0 a fresh `0xCC`-filled stack region is added to the caller's memory.
- The machine (`Machine` in `src/ir/eval.cpp`) keeps registers in a private
  `std::unordered_map<std::string, std::uint64_t>` keyed by *canonical* name
  (alias tables for x86-64 and AArch64: `eax`->`rax`, `w8`->`x8`, `fp`->`x29`,
  `lr`->`x30`, `sp` for `wsp`; `xzr`/`wzr` read 0). Flags are not a register:
  they are `flags_a_/flags_b_/flags_width_/flags_test_`, an explicit NZCV, or an
  FP-comparison triple, set only by executing `Compare`/`Test`/`CondCompare`/
  `FCompare`. Execution walks `IrFunction::blocks` by index from block 0, counts
  one step per statement, and stops with a `Result` error whose code the corpus
  already pins: `ir.eval_unsupported` (an `IrOp::Unsupported` statement, or a
  canary read with none given), `ir.eval_memory` (outside mapped/writable
  memory), `ir.eval_step_limit`, `ir.eval_fault` (division), `ir.eval_fell_off`,
  `ir.eval_call` (no callee IR, no modelled signature, or a model-less C call),
  `ir.eval_no_return`, `ir.eval_stack`, `ir.eval_operand`. A `Call` runs a C
  library model (`IrStatement::call_model`, `libc_models.h`: ten exact models
  plus three sign-only x86-64 ones, charged to the same step budget), or same-image
  callee IR through `callees` (depth at most 8, `signature_inferred` required).
  On error the steps and all register state are discarded; only the caller's
  `IrEvalMemory` (mutated in place) survives.

**How the tests drive it today.** `decompiler_corpus_test.cpp` builds memory with
`vector_memory(image, file, in)` (the image plus writable copies of the pointer
arguments), lifts with `lift_function`, checks `verify_ir`, runs `evaluate_ir`
with a `CalleeResolver` in `IrEvalOptions::callees`, and compares the return
value and the output regions against the *compiled* corpus function (loaded with
`dlopen`). `ir_test.cpp` drives it with synthetic instruction bytes and a
hand-added region; `libc_models_test.cpp` and `no_return_test.cpp` likewise.
That is a test oracle, not a user feature: there is no register preset, no
register read-back, no mid-function start, and no CLI.

**Missing pieces, named once and referenced by task.**

- **M1 (T1): register preset, register read-back, and an outcome on stop.**
  `evaluate_ir` can only set ABI argument registers (and then forces `sp`);
  `Machine::registers_` never leaves `eval.cpp`. T1 adds (in `eval.h`, so the
  corpus oracle and the new API share one machine): `IrRegisterValue{name,
  value, width}` (deliberately not `debug::RegisterValue` — `donkey_ir` must
  not depend on `donkey_debug`), `IrEmulationOptions` wrapping today's
  `IrEvalOptions` plus `initial_registers` and a `caller_provided_stack` flag,
  `IrEmulationOutcome{stop, code, message, return_value, steps, registers,
  source_address, block, statement}` with `IrEmulationStop` (`Returned`,
  `StepLimit`, `Unsupported`, `Memory`, `Fault`, `Call`, `NoReturn`, `FellOff`),
  and `Result<IrEmulationOutcome> emulate_ir(function, arguments, memory,
  options)`. Precondition failures (unknown or duplicate-canonical register —
  `rax` and `eax` together — a width outside 1/2/4/8, a preset of
  `__stack_chk_guard`, arguments past the registers with a caller stack) are
  `Result` errors before anything runs; a stop during the run is an *outcome
  value*, so the CLI can print the registers and memory of a stopped run.
  `evaluate_ir` is reimplemented over the same core and maps every stop other
  than `Returned` back to the existing `make_error` codes, byte-identical, so
  the corpus oracle cannot drift. The snapshot holds canonical names, sorted,
  excluding `var_*` temporaries; registers never preset and never written read
  0 as today, and the snapshot says which are present rather than pretending a
  full file was supplied. With `caller_provided_stack`, no stack region is
  created, no fake return address is written and ABI stack arguments are not
  placed (T4's live stack); otherwise today's behaviour is kept exactly.
- **M2 (T1): listing what memory changed.** `IrEvalMemory` gains a const
  region enumeration (`regions()`: base, bytes, writable) and `mapped_bytes()`;
  the emulation layer diffs writable regions before/after within the output
  cap below. The read-only image default is *not* changed (T2 opts in).
- **M3 (T4): a start position and flag state.** `Machine::run` starts at block
  0; `IrBlock::address` and `IrStatement::source_address` exist but the
  evaluator ignores them for entry. T4 adds `start_block` /
  `start_source_address` (accepted only at a statement boundary of verified IR;
  an address shared by several statements is refused as ambiguous) and an
  initial flag-bits state (`IrFlagBits{cf, zf, sf, of, pf, nzcv}`) that
  `condition_holds` consults until the first flag-setting statement executes,
  because a debugger stop's `rflags`/`pstate` cannot be reconstructed from the
  compare-operand model. The outcome also exports the live flag bits.
- **M4 (T2): writable image memory and a heap.** The image constructor copies
  sections read-only by design (the oracle reports a store to `.data` instead
  of diverging), so T2 adds an opt-in writable-image mode on the same flat
  copies (the file bytes are a const span and are never written; "copy-on-write"
  here means the in-memory copy, page tracking would buy nothing at these
  sizes), plus an explicit heap region the layer adds before the run. There is
  no lazy paging and no memory callback in T1/T2: memory is flat regions,
  created up front under the caps below, which keeps every access check in the
  existing `find()`.
- **M5 (T2): a generic import hook.** Today only two call mechanisms exist
  (library models and `callees`, the latter requiring `signature_inferred`);
  an unresolved import call has empty `call_arguments` and stops with
  `ir.eval_call`. T2 adds `IrEvalOptions::import_hook`, a pointer to a
  function taking an `IrImportHookContext{target, name, arguments, registers,
  memory, steps, max_steps, allocate}` and returning an optional result
  (`return_value` plus register writes). The `Call` case order becomes:
  no-return, library model, callee IR, import hook, else `ir.eval_call` as
  today. `name` comes from `IrFunction::call_names`; `allocate(size, align)`
  is a bump allocator over the T2 heap region owned by the run (a `free`-less
  heap, stated as such; exhaustion is an outcome stop `emulation.heap_exhausted`,
  never a wrap into the image). A hook that declines (`nullopt`) changes
  nothing. Hook memory and step use is charged to the same budget.
- **M6 (T4): two address spaces.** The lifter folds RIP-relative operands to
  *static* addresses at lift time (`memory_operand` in `src/ir/lift.cpp`:
  `instruction.address + length + displacement`), and a live stop gives
  registers holding *runtime* pointers. T4 therefore starts with a probe (a
  PIE fixture with a global access, emulated from a mock stop at a non-zero
  ASLR delta) and a conservative default, recorded before T4 code: a run whose
  translator delta is non-zero and whose lifted IR contains an absolute
  in-image operand is refused with `emulation.address_space`; register/stack
  code under a delta runs in the runtime address space (memory built at
  runtime bases). Widening that is a lifter change (rebasing at lift time),
  not something emulation may guess around.

**Bounds (all tasks).** Steps: default 1,000,000 statements (today's
`IrEvalOptions` default; nested calls and library models already charge the
same budget), CLI `--max-steps` accepted in 1..100,000,000, refused above.
Memory: an image section over 256 MiB (today silently skipped by
`IrEvalMemory`) is a refusal in the emulation layer
(`emulation.section_too_large`, listing the section), and the mapped total —
image copies + stack (default 64 KiB, `--stack-size` 4 KiB..16 MiB) + `--map`
inputs (at most 16 MiB in total, 1 MiB per region) + heap (T2, default 1 MiB,
at most 64 MiB) — must stay within 512 MiB, computed *before* copying, never
truncated into existence. Stop output is capped too: memory changes are
reported up to 64 KiB in total (with a truncated flag), registers to the
preset/canonical set. An unmodelled operation, a step-limit overrun, a memory
access outside the regions, a declined/absent hook and a no-return call are
all *stops with the existing `ir.eval_*` code* (plus the two new
`emulation.*` refusals above), never a silent zero. There is no wall-clock
bound in the core (the machine has no `CancellationToken`); the step cap is
the bound, and the desktop (T3) can discard a superseded result but cannot
cancel a run in flight — stated there, not hidden.

**T1 — emulate one function from the CLI.** (depends: none)

- **Files:** `include/donkey/ir/eval.h`, `src/ir/eval.cpp` (M1, M2; no new
  core file, `donkey_ir`'s source list in `CMakeLists.txt` unchanged),
  `apps/donkey-cli/commands.h` (`command_emulate` declaration),
  `apps/donkey-cli/main.cpp` (one dispatch line beside `decompile`),
  `apps/donkey-cli/commands.cpp` (option parsing in the `take_value`/
  `parse_u64`/`try_parse_load_flag` style of `command_decompile`, the JSON and
  human printers, one `print_usage` line and the footer sentence naming
  `emulate` as interpreting lifted IR over a copy of the bytes),
  `tests/unit/emulation_test.cpp` (new, added to the `donkey_unit_tests` list
  in `tests/CMakeLists.txt`), `tests/unit/decompiler_corpus_test.cpp`
  (differential addition, below), `tests/CMakeLists.txt` (`cli.emulate_*`
  tests), and per ledger rule 7 `docs/SUPPORT_MATRIX.md`, `docs/DESIGN.md`
  §17.2, the G27 row and `docs/PARITY.md` row 14 in the same PR.
- **Flow** (mirrors `command_decompile`): `load` the binary, `analyze`, find
  the one `Function` at `--function` (`cli.unknown_function` when absent,
  exactly as `decompile` does), `lift_function` with a shared
  `CallSummaryCache` and `file_bytes`, refuse unverified IR
  (`verify_ir` must pass; the refusal wraps its diagnostic as
  `emulation.invalid_ir`), build `IrEvalMemory` from the image and file bytes,
  add each `--map` region (overlap is a usage error, never a partial map),
  place `--arg` values through the existing ABI placement in `evaluate_ir`'s
  path (so `--arg` and a positional `evaluate_ir` call mean the same thing),
  apply `--register` presets after argument placement (an explicit register
  wins, and the effective inputs are echoed in the output), then `emulate_ir`
  with `architecture`/`convention` derived from the image as the lifter
  derives it (`src/ir/lift.cpp`: AArch64 is `Aapcs64`, a PE x86-64 image is
  `Win64`, x86-32 is `Cdecl32`, otherwise `SysV64`) — not the corpus tests'
  `host_convention()`, which is host-based because it compares against native
  execution on that host.
- **CLI syntax (proposed, consistent with the existing commands):**

  ```
  donkey-cli emulate <binary> --function A [--arg N]... [--register NAME=VALUE]...
      [--map ADDRESS=HEXBYTES]... [--max-steps N] [--stack-size N]
      [--max-instructions N] [--json] [load flags: --isolate --raw --arch --base --entry --bits --endian]
  ```

  `--function` is required and single (no whole-binary mode). Values are
  `parse_u64` (decimal or `0x`). `--map` bytes are bare even-length hex.
- **JSON output** (the existing envelope: `schema_version` from
  `kJsonSchemaVersion` in `donkey/core/version.h`, `tool`, `tool_version`,
  `quote`/`hex` from `json.h`, as in `json_info`/`command_decompile`):

  ```json
  {"schema_version": 1, "tool": "donkey-cli", "tool_version": "...",
   "lift": "Complete"|"Partial",
   "function": {"address": "0x..", "name": "..."},
   "outcome": "returned"|"stopped",
   "stop": null|{"code": "ir.eval_unsupported", "message": "...",
                 "source_address": "0x..", "block": 0, "statement": 0},
   "return_value": "0x.."|null, "steps": 12, "max_steps": 1000000,
   "registers": [{"name": "rax", "value": "0x.."}],
   "memory_writes": [{"address": "0x..", "bytes": "ab12"}],
   "memory_writes_truncated": false,
   "inputs": {"arguments": ["0x.."], "registers": ["rax=0x.."],
              "maps": [{"address": "0x..", "size": 4}],
              "stack_size": 65536}}
  ```

  Exit status: `returned` is 0; a run that started and stopped prints its
  outcome document (stdout in JSON mode) and exits 1 (`kExitFailure`);
  usage errors exit 2; load/analysis/lift/verify failures exit 1 through the
  existing `fail()` on stderr with no outcome. Human output prints the same
  fields as lines. `lift` is the lifted function's own state
  (`IrFunction::partial`): a Partial function may be emulated, it is labelled
  Partial, and if the run reaches the unmodelled part it stops — the word
  Complete is never used for the emulation result itself.
- **Tests:** `Emulation.ReturnsTheSameValueAndMemoryAsEvaluateIr` (synthetic
  x86-64 and AArch64 bytes as in `ir_test.cpp`: preset registers, check the
  return value, the final registers and a written region);
  `Emulation.StoppedRunReportsItsRegistersAndStop` (an unsupported statement
  and a step-limit loop: outcome fields, exact codes, no invented values);
  `Emulation.RefusesBadPresetsBeforeRunning` (unknown register, `rax`+`eax`
  together, width 3, `__stack_chk_guard` preset, section over the cap);
  `Emulation.CallerStackIsNotOverwritten` (preset `sp` onto a caller region,
  no fake return address); a **differential** test in
  `decompiler_corpus_test.cpp` (`DecompilerCorpus.EmulationMatchesTheOracle`:
  for the corpus vectors, preset the argument registers `evaluate_ir` would
  place and assert `emulate_ir`'s return value, steps and output regions
  equal the oracle's `evaluate_ir` run — the compiled-code comparison itself
  stays with `CompleteResultsAgreeWithTheCompiledCode`); CLI tests
  `cli.emulate_tiny_elf_json` (the `tiny-elf-x86_64` fixture's entry function:
  `return_value`/`registers`/`steps` keys by regex), `cli.emulate_unknown_function`
  (`WILL_FAIL`), `cli.emulate_step_limit_json` (a `--max-steps 1` run reports
  `ir.eval_step_limit` in the document) and `cli.emulate_help` (usage lists the
  command).
- **Done when:** the tests above pass, `evaluate_ir`'s existing tests and the
  corpus pass unchanged (the refactor is behaviour-preserving), the file on
  disk is byte-identical after a run (image memory is a copy), and the
  rule-7 docs say only what the evidence shows.

**T2 — memory model and import hooks.** (depends: T1)

- **Files:** `include/donkey/ir/eval.h`, `src/ir/eval.cpp` (M4, M5; the
  opt-in writable-image constructor argument defaulting to today's read-only
  behaviour, heap-region placement by lowest-fit gap reported through
  `regions()`, the `Call` case order, the bump allocator), the CLI flag
  additions in `apps/donkey-cli/commands.cpp` (`--writable-image`,
  `--heap-size N`, `--import-return NAME_OR_ADDRESS=VALUE` repeatable —
  matched against `call_names` and the analysis's import names; an unmatched
  spec is a usage error, listed before running), `tests/unit/emulation_test.cpp`,
  `tests/CMakeLists.txt` (`cli.emulate_writable_image_json`,
  `cli.emulate_import_return_json`), rule-7 docs.
- **Heap placement:** deterministic lowest fit at or after the end of the
  highest image region (checked for overflow), else a refusal
  (`emulation.no_heap_space`); zero-filled, bump-only. In the CLI the heap
  base and size are echoed in `inputs`.
- **Tests:** `Emulation.WritableImageWritesStayInTheCopy`
  (a store into the image copy lands, the `LoadedBinary` bytes are unchanged,
  and with the option off the same store stops `ir.eval_memory` — the oracle
  default pinned); `Emulation.ImportHookSuppliesResultAndMemory`
  (the hook writes through `memory`, returns a value, register writes apply);
  `Emulation.DeclinedHookStopsAsIrEvalCall`;
  `Emulation.HeapAllocatesInsideItsRegionAndStopsPastIt`;
  `Emulation.HookStepsAreChargedToTheBudget` (a hook burning steps stops the
  run at the cap); CLI: a `--writable-image` run on a fixture whose function
  transforms a data buffer shows the changed bytes in `memory_writes` and a
  hash of the fixture file is unchanged, and `--import-return` makes a
  function with an unresolved import return instead of stopping.
- **Done when:** the above pass, the libc-model and callee paths are
  regression-free (corpus green), and no hook can write outside the regions
  the run was given (hooks receive the same `IrEvalMemory`, nothing wider).

**T3 — desktop: emulate the selected function, keep the result.** (depends:
T1, T2)

- **Files:** `src/ui/workspace.h` (an `AsyncEmulateState` mirroring
  `AsyncSearchState`: one `JobScheduler` thread, mutex, generation, running/
  error/status/outcome snapshot; `UiState` gains the state pointer and the
  input buffers), `src/ui/workspace.cpp` (menu and command-palette entries
  through `draw_menu_bar`/`palette_entries` — enabled only with a document
  and a selected function; the store-as-comment/data actions forward to the
  session, as the annotation modals do), `src/ui/decompiler_view.cpp` (the
  Emulate panel under the pseudocode: register inputs as `name=value` lines,
  max-steps field, writable-image/heap controls from T2, Run, the result
  registers and memory writes, and the two store buttons),
  `src/ui/session.h`/`.cpp` only if a thin wrapper proves necessary — the
  existing `Session::set_annotation` already stores a Comment or a DataRange
  (text `<element>:<count>`, parsed by `parse_data_extent` in
  `src/project/project.cpp`) as one undoable step, and changing a data range
  re-runs analysis through the existing path; no schema change, no new
  `.cpp` (the `donkey_ui` list in `CMakeLists.txt` is unchanged), rule-7 docs.
- **Rules:** the selected function is `selected_function(document,
  state.selected_address)` (the same resolution the pseudocode uses; a
  selection inside a function emulates from its entry — a mid-function start
  is T4, not this panel). Lifting and emulation run on the scheduler, never
  on the render thread (the `lift_and_format` pattern); a newer run replaces
  the generation and a stale result is discarded (a run in flight is not
  cancellable — stated in the panel's status line). Store-as-comment writes
  one comment at the function address (outcome, return value, steps and stop
  code); define-data is offered only when the reported writes form one range
  inside file-backed bytes, and writes `1:<count>` there. Both are ordinary
  annotations: undoable, persisted by the project, and reanalysis follows
  the existing data-range rules.
- **Tests:** a scripted UI test `tests/ui/emulate.donkeyui` registered in
  `docs/UI_TESTING.md` (open the rename fixture, select its function, run an
  emulation with one preset register, store the comment, assert the
  annotation — using the script vocabulary the existing scripts use), and
  `Session` coverage is the existing annotation tests (no new session API is
  expected; if the wrapper is added, its test rides with
  `tests/unit/session_test.cpp`).
- **Done when:** the scripted test passes under the UI smoke preset, a stored
  comment survives save/reopen through the project tests' existing path, and
  no emulation runs on the render thread (the scheduler state is the only
  caller).

**T4 — start from a debugger stop.** (depends: T1; the address-space probe
is M6 and comes first inside the task. Split as T4a core+CLI and T4b desktop,
two PRs, T4 stays open until both land.)

- **Files (T4a):** `include/donkey/ir/eval.h`, `src/ir/eval.cpp` (M3:
  start block/source address, `IrFlagBits` preset and export, outcome flag
  bits); `include/donkey/debug/emulate_start.h` and
  `src/debug/emulate_start.cpp` (new, added to the `donkey_debug` list in
  `CMakeLists.txt`, which gains a private `donkey::ir` link — no cycle: `ir`
  links `analysis` only): converts a stop into emulation inputs — canonical
  register names through the evaluator's own tables, `rip`/`pc` to the start
  address, `rflags` (size 4) / `pstate` to `IrFlagBits`, segment and unknown
  registers refused by name, runtime addresses through
  `AddressTranslator::runtime_to_static`, and a bounded live-memory copy
  (the stack range around `sp`, capped with the T2 memory caps, read through
  `DebugAdapter::read_memory` — the target is never written);
  `apps/donkey-cli/commands.cpp` (`command_debug` gains `--emulate-at-stop`:
  at the entry stop and at each recorded breakpoint stop the registers are
  read *while stopped* — today they are read only at entry — and the first
  stop whose static PC is a statement boundary of a lifted function is
  emulated, its outcome nested in the existing debug JSON; the target is
  terminated exactly as today, emulation never resumes it),
  `tests/unit/emulation_test.cpp`, `tests/CMakeLists.txt`
  (`cli.debug_launch_emulate_mock_json` against `--mock`, whose registers are
  deterministic: `src/debug/mock_adapter.cpp`), rule-7 docs.
  **Files (T4b):** `src/ui/debugger_view.cpp` (an "Emulate from stop" action
  enabled only while `DebugSnapshot::state` is `Stopped`, using the
  snapshot's already-published registers and a `DebugController::read_memory`
  request for the stack range; the run itself goes through the T3 scheduler
  state), `src/ui/workspace.cpp` (the action's plumbing, mirroring the
  existing debug testing hooks).
- **Tests:** `Emulation.StartsAtAStatementBoundaryWithPresetFlags`
  (synthetic IR: a conditional branch consumed before any compare follows the
  preset ZF/CF bits; the same bits exported in the outcome);
  `Emulation.RefusesAmbiguousAndNonBoundaryStarts` (a PC between statements,
  a PC shared by synthesized statements, a PC in no function);
  `Emulation.FlagBitsAgreeWithConditionHolds` (for random compare operands,
  the exported bits and each `IrCondition` agree with `condition_holds`);
  `Emulation.FromMockStop` (the mock adapter's registers and stack memory,
  through `emulate_start`, produce the hand-computed result; the M6 probe:
  a non-zero delta with an absolute in-image operand refuses
  `emulation.address_space`, a register-only function under the same delta
  runs); `cli.debug_launch_emulate_mock_json`; a native test only behind the
  existing host gating in `tests/unit/native_debug_test.cpp` (not a claim on
  hosts without a debugger).
- **Done when:** the mock CLI run starts from a real stop's registers and
  memory and returns the expected outcome with the target untouched, the
  native run passes where a native adapter exists, and every refusal above
  (non-boundary PC, live flags with no preset support on that architecture,
  non-zero delta with absolute operands) is a named diagnostic, not a guess.

**Owner decisions.** None block T1–T3. Checked against `docs/PARITY.md`
section 5: no emulation decision is listed there; the caps above are resource
bounds proposed in this plan (revisable in review), not parity thresholds.
Two points are flagged rather than decided here, per the ledger's rules:
(1) T4's address-space scope (M6) — the plan's default is the conservative
refusal; if the probe shows the lifter must rebase absolute operands, that is
a lifter change to plan in its own task, and the choice is recorded in this
ledger before T4 code. (2) T3 stores results through the existing annotation
kinds (comment, data range), so no project schema decision is needed; if a
reviewer wants emulation results as a first-class persisted record instead,
that *is* an owner decision and T3 stops for it.

**Order.** T1, then T2, then T3; T4a needs only T1 and may go before T3, but
the ledger order (T3, then T4) is kept unless a PR description says why not.
Each task updates its row in the summary table and in this section in its own
PR; T0 changes no capability claim, so `docs/PARITY.md` row 14 and
`docs/SUPPORT_MATRIX.md` are untouched by this plan.

### G28 Diffing and version tracking (P2)

**Why.** Ghidra has Version Tracking, Program Diff and BSim. IDA Pro users
have Lumina, BinDiff and Diaphora. Analysts carry their work from one build
of a program to the next.

**Donkey today.** None.

**Tasks.**

- **T0.** Task-level plan.
- **T1 [ground truth]. PARTIAL (2026-12-10).** Match the functions of two images: masked byte
  hashes first (the masking G09 defines), then call-graph and CFG structure.
  Report matched, changed, added and removed, as JSON from the CLI. The
  oracle is two builds of one source with known changes. Implemented as
  `diff_images` (`src/analysis/diff.cpp`) behind `donkey-cli diff <old> <new> [--json]`;
  on the Windows/MinGW corpus pair every designed outcome is found (40 identical,
  4 matched, 1 changed, twins ambiguous, 1 added, 1 removed; see the G28 row). Two
  plan readings were resolved toward never guessing: a trailing `mov` immediate is masked
  (a `push` of a mapped-range constant is not, and differing constants do not pair), and a
  zero-operand instruction (`ret`) counts as having structured detail (its operand list is
  genuinely empty). Branch immediate widths are proven from the encoded bytes, since
  Capstone reports a branch operand's size as 8 on x86-64. Hostile-review fixes
  (2026-12-12): a one-to-one Stage A group is verified by full masked-byte equality plus
  in-extent target offsets before it pairs (a CRC-32 tail collision cannot pair different
  functions); external targets stay masked, so functions differing only in an external
  callee still report `identical` by `masked_hash`, while internal targets are normalized
  to offsets from the function start; Stage C runs on a dirty-group worklist under a total
  candidate-evaluation budget (exhaustion leaves candidates unpaired and marks the result
  partial) instead of rebuilding every group each round.
- **T2 [ground truth]. PARTIAL (2026-12-10).** Carry names, comments and types from a project to
  a new build, with provenance and a list for review. Implemented as `carry_annotations`
  (`src/project/carry.cpp`) behind `donkey-cli project carry <db> <old-image-id> <new-image-id>
  [--apply] [--json]`: dry run by default, one `write_transaction` on apply, conflicts never
  overwrite existing user work on the new image, function/code/data annotations never carry,
  interior addresses/local names/DataSlot applications carry only for identical pairs, and the
  JSON review report (carried/skipped/conflicts per kind with keys, match status and evidence)
  is the provenance record — no schema change (schema stays v9; a v10 provenance column is a named
  future task). Measured over the corpus pair on Windows x86-64 (MinGW GCC): `DiffCarry.*` (7 tests)
  and `cli.project_carry_*` (3 tests) pass, including dry-run-writes-nothing, a failed apply
  rolling back every write, and a re-apply leaving the project unchanged.
- **T3.** A side-by-side view in the desktop app.

**Depends on.** G09.

#### G28-T0 task-level plan (written 2026-12-09, before any G28 code)

Checked against: the G09 masking definitions (`docs/SIGNATURES.md` lines 15-72, "the format" and "how
a function matches"; `include/donkey/analysis/signatures.h` lines 26-55;
`src/analysis/signatures.cpp` lines 33-69 (`wildcard_at`, `tail_crc`, `matches`) and 187-216
(`make_signature`)); the G09 mask *generator*
(`src/analysis/signature_gen.cpp` lines 84-185 (relocation widths) and 238-274 (`function_wildcards`));
the CFG and call graph (`include/donkey/analysis/cfg.h` lines 16-130;
`include/donkey/analysis/analysis.h` lines 39-60 and 115-138); decoded instructions
(`include/donkey/decode/decode.h` lines 38-87); the IR (`include/donkey/ir/ir.h` lines 175-236 and
313-339; `lift_function` at `include/donkey/ir/lift.h` lines 74-81); how two images load today
(`donkey-cli link`, `apps/donkey-cli/commands.cpp` lines 3070-3223; `project link`, lines 3307-3344);
project storage (`src/project/project.cpp` lines 169-371, schema `PRAGMA user_version` 9;
`include/donkey/project/project.h` lines 20-100); and the corpus build
(`tests/CMakeLists.txt` lines 88-145 and 245-255; `tests/corpus/corpus.c` lines 1-18).

Findings that shape T1 to T3:

1. **G09 masks come from relocations, and two linked images have none to read.** A signature's
   wildcards are the byte ranges a relocation patches in a relocatable object or shared object
   (`docs/SIGNATURES.md` lines 106-109; `function_wildcards`, `src/analysis/signature_gen.cpp`
   lines 238-274). A linked executable or library keeps no relocation list to derive them from:
   `BinaryImage` carries segments, sections and symbols only (`include/donkey/binary/image.h`
   lines 100-140). So T1 reuses G09's *comparison* (zero the wildcard bytes in a prefix of
   `min(32, length)` bytes and in the CRC-32 of the tail, `make_signature`,
   `src/analysis/signatures.cpp` lines 187-216, and its 16 MiB function cap at line 20), but derives
   its masks from the decoded instructions of each function, and only for forms whose address-field
   bytes are provable (stage A below). A function containing an address-valued operand in a form
   that is not provable is skipped in stage A entirely, never partially masked by guessing.
2. **On AArch64 no address field is byte-aligned.** Branch, `adr`/`adrp` and literal-load immediates
   share instruction bytes with the opcode (for example `b` and `bl` differ in bit 31 of the same
   word), and `movz`/`movk` immediates occupy bits 20:5. `SignatureWildcard` is byte-granular
   (`signatures.h` lines 28-31), so masking a whole word would equate instructions that differ.
   Stage A on AArch64 therefore uses an empty mask (exact bytes); a function that moved but did not
   change pairs at stage B instead. This is stated, not worked around.
3. **Two files in one CLI invocation already work; two images in the desktop app do not.**
   `donkey-cli link <executable> <library>...` loads every input with `load_binary` and analyses
   each independently (`commands.cpp` lines 3206-3222 and 3080-3099), so T1 needs no project and
   no multi-image support. The project database does store several images (the `images` table,
   keyed by SHA-256, `project.cpp` lines 170-182; annotations, local names and type applications
   are per image, below), and `project link` refuses fewer than two (`commands.cpp` lines
   3320-3322). The desktop workspace shows one image at a time and rejects a project whose image
   count is not exactly one (`src/ui/session.h` lines 118-121; `src/ui/session.cpp` lines 490-499
   and 840-845, diagnosed `project.multi_image_unsupported`). `docs/DESIGN.md` §17.2 makes no
   diffing claim (its introduction, line 1092, lists cross-image import resolution among the v1.0
   non-claims), `AGENTS.md` line 7 and `README.md` line 14 ("One image per project in the desktop
   app") list several-images-in-one-desktop-project and binary diffing as not implemented, and
   `docs/PARITY.md` row 19 (line 104) records diffing as level None. T2 therefore targets the
   project-database and CLI path, which already holds two images; T3 needs a companion-image
   design in the session, not a general multi-image workspace (see T3).
4. **Function extents are estimates.** `Function::end_address` is "only meaningful when
   `has_extent`", and extents are lower bounds when the analysis is partial
   (`cfg.h` lines 13-24 and 120-129). Every stage that compares bytes or instruction streams
   inside an extent inherits that estimate, so the JSON reports it (below) instead of hiding it.

**T1 [ground truth] — match the functions of two images.** Report identical, matched, changed,
ambiguous, added and removed functions. Depends on G09's format definitions only (its CLI match
command is not done, `docs/SIGNATURES.md` line 11; T1 calls the library directly).

- **Files:**
  - `include/donkey/analysis/diff.h`, `src/analysis/diff.cpp` (new; added to the explicit
    `donkey_analysis` source list, `CMakeLists.txt` lines 137-146).
  - `apps/donkey-cli/commands.cpp` (`command_diff` beside `command_link`, line 3185;
    `report_diff` beside `report_link`, line 3070), declared in `apps/donkey-cli/commands.h`
    (line 26) and dispatched in `apps/donkey-cli/main.cpp` (line 85).
  - `tests/unit/diff_test.cpp` (new, in `donkey_unit_tests`), `tests/corpus/diff_v1.c` and
    `tests/corpus/diff_v2.c` (new), `tests/CMakeLists.txt` (the two libraries, built as in lines
    88-120, with `DONKEY_DIFF_V1_PATH`/`DONKEY_DIFF_V2_PATH` defines as in lines 245-255).
- **Steps:**
  1. *Prepare.* Load both files with `load_binary` and analyse each with `analyze`
     (`analysis.h` lines 172-177), as `report_link` does for its inputs. Refuse when the
     architectures differ (`architecture_name` inequality, the `sig.architecture` precedent,
     `signatures.cpp` lines 349-354) or the bit widths or endianness differ, with diagnostic
     `diff.architecture`. Record each image's `partial` flag. No project is opened and nothing
     is written.
  2. *Exclude, and say so.* Import stubs are never paired: their bytes are the same for every
     import (`Function::import_name`, `cfg.h` lines 39-46; the G09 generator likewise reports
     stubs instead of signing them, `docs/SIGNATURES.md` lines 113-116). They are counted as
     `excluded_stubs`. Functions without an extent, with unreadable bytes, or over the 16 MiB
     signature cap (`signatures.cpp` line 20) are counted as `excluded_no_extent` and take no
     part. One-jump thunks (`cfg.h` lines 50-53) are deferred to step 6.
  3. *Stage A, masked byte hash (x86 and x86-64 forms).* For each remaining function, derive
     wildcards from its decoded instructions (`AnalysisResult::instructions`, restricted to
     `[address, end_address)`), masking address fields only in these provable forms:
     a direct branch, call or conditional jump (`Instruction::direct_target`, `decode.h` line 81)
     masks its trailing immediate bytes (immediate operand width 1 or 4, else unmaskable);
     a RIP-relative memory operand (a `Memory` operand whose base is `rip`, the form the decoder
     turns into a `data_references` entry at `src/decode/decode.cpp` lines 438-444) masks the
     trailing 4 displacement bytes, provided the instruction has no immediate operand after it;
     an immediate operand that is the last operand, of width 4 or 8, and whose value lies in a
     mapped section of its own image (`BinaryImage::section_for_va`, `image.h` line 134) masks
     its trailing bytes. A segment-overridden (TLS) operand is not an address and is never masked.
     Any other address-valued form (an absolute memory operand, an AArch64 address immediate per
     finding 2, an immediate in mapped-range in a non-trailing position) makes the whole function
     ineligible for stage A. On AArch64 the mask is empty. Build the masked signature with
     `make_signature` (`signatures.h` lines 52-55; a constant synthetic name such as `"diff"`,
     which the grouping does not print) and group by `(length, wildcards, prefix, crc32)`: the
     wildcard list must be identical too, since equal zeroed bytes under different masks do not
     prove equal code. A group with exactly one old and one new function pairs them as
     `identical`. Any other non-empty group is `ambiguous` at stage `masked_hash`, with both
     candidate lists, and is terminal: later stages never pair its members (the byte-identical
     alias rule of `docs/SIGNATURES.md` lines 66-67, applied to pairing instead of naming).
  4. *Stage B, canonical instruction fingerprint.* For each still-unpaired function with
     structured operands on every instruction (`decode.h` lines 85-86; a function with any
     instruction lacking them is skipped here and counted), build the token stream: mnemonic,
     instruction class, and per operand its kind, register, size, shift/extend
     (`decode.h` lines 60-72) and, for memory operands, base, index, scale, size, segment and a
     displacement reduced to the token `addr` when the operand is RIP-relative or its
     displacement is a mapped address of its own image, else its exact value; immediates keep
     their exact value except address-carrying positions (the direct target of a branch or call,
     a trailing `mov`/`movabs` immediate in mapped range), which become `addr`. Group by the
     token stream itself (hashed for indexing with `gnu_crc32`, `separate_debug.h` line 27, and
     compared exactly on a hash hit, so a collision cannot pair functions). A one-to-one group
     pairs as `matched` (evidence `instruction_fingerprint`): this is where a relocated AArch64
     function and an x86 function whose mask derived no bytes pair, with `masked_equal: false`.
     Groups that are not one-to-one are ambiguous at stage `instruction_fingerprint`, terminal
     as in stage A. The IR is deliberately not used here: only x86 and AArch64 lift
     (`lift.h` lines 74-77), so an IR fingerprint would make decode-only instruction sets
     second-class and would double the cost by lifting every function. If a later task needs it,
     the defined extension point is the `IrFunction`/`IrBlock`/`IrStatement` sequence
     (`ir.h` lines 175-236, 313-339) with address operands tokenised the same way.
  5. *Stage C, call-graph and CFG structure.* For each still-unpaired function compute, from the
     existing structures only: `block_count`; the counts of `CfgEdgeKind`s of edges starting
     inside the function (`cfg.h` lines 62-97); counts by `InstructionClass`; the mnemonic
     multiset; and its caller and callee sets from `CallGraph::callers_of`/`callees_of`
     (`analysis.h` lines 40-60). Then iterate to a fixpoint (at most one round per function):
     an unpaired old `f` and new `g` are candidates when their CFG features and mnemonic
     multisets are equal, their caller and callee sets are equal *after translation through the
     pairs already made*, and at least one corroboration holds — a non-empty translated
     neighbour set, or equal `from_symbol` names (`cfg.h` line 26) that are each unique in their
     own image. A candidate pair that is mutual and unique on both sides is paired as `changed`
     (evidence `call_graph_cfg`) and joins the translation map for the next round. A name alone
     never pairs: name agreement without a structural feature match is recorded in the ambiguous
     list, not acted on. Functions left with candidates are `ambiguous` at stage
     `call_graph_cfg`; the rest are `removed` (old) and `added` (new).
  6. *Thunks.* A thunk (`cfg.h` lines 50-53) pairs with a thunk of the other image when their
     `thunk_target`s are paired with each other; exactly one on each side pairs as `matched`
     (evidence `thunk_target`), anything else is ambiguous or added/removed as in step 5.
  7. *CLI.* `donkey-cli diff <old> <new> [--json]`, modelled on `link` (`command_link`,
     lines 3185-3223). The JSON envelope follows every other command (`schema_version` from
     `kJsonSchemaVersion`, `tool`, `tool_version`, as at `commands.cpp` lines 3113-3115;
     addresses as quoted hex, absent values `null`, as in the link report). Shape:
     `old`/`new` objects `{path, sha256, format, architecture, bits, entry_point, functions,
     partial}`; `partial` (either analysis partial, as at line 3134); `summary` counts
     `{old_functions, new_functions, identical, matched, changed, ambiguous, added, removed,
     excluded_stubs, excluded_no_extent}`; `matches` entries `{old_address, new_address, status
     (identical|matched|changed), evidence, old_name, new_name, old_size, new_size,
     masked_equal, extent_estimated}` sorted by old then new address; `ambiguous` entries
     `{stage, old_candidates[], new_candidates[]}`; and `added`/`removed` entries
     `{address, name, size}`. The human form prints the counts and one line per pair, as the
     link report does (lines 3151-3178). A partial analysis still produces the report, with
     `partial: true` and a note.
- **Ground truth (the oracle).** `tests/corpus/diff_v1.c` and `diff_v2.c` are two small programs
  (own source, MIT as a Donkey test file), built in `tests/CMakeLists.txt` exactly as the corpus
  libraries are (lines 88-97): the host C compiler, `-O0` required and `-O2` added only if it
  passes under GCC and Clang in CI, every function exported and `noinline` by the `CORPUS` macro
  pattern (`corpus.c` lines 9-18) so no function is cloned or merged away, in separate files so
  the decompiler corpus counts do not change (the `jump_table.c` precedent, lines 121-135). CI
  needs no second compiler and no committed binaries: both libraries are built by the same
  compiler in the same configure, differing only in source, and no fetched or built artefact is
  committed (the R1 rule, `tools/r1/README.md` lines 3-10). v2 differs from v1 by design, by
  function name: one body changed, one function added (placed first, so unchanged functions move
  address), one removed, the rest unchanged, plus two byte-identical exported bodies under
  different names (the designed ambiguous pair; its corpus assertion is skipped under MSVC,
  whose linker folds identical bodies, and is covered portably by the unit test below). The test
  derives ground truth from each library's own symbol table (`BinaryImage::symbols`,
  `image.h` line 121): expected pairs are the same-name exported functions, and it asserts, by
  name, the identical/matched set, the changed pair, the added and removed names, the ambiguous
  twins naming no pair, and zero pairings that contradict the symbols. Which of `identical` or
  `matched` an unchanged function gets is architecture-dependent (finding 2), so the corpus
  assertion accepts either and asserts the pairing, not the label.
- **Tests:**
  - `Diff.MaskedHashPairsARelocatedX86Function`: stage A pairs a function whose call displacement
    and RIP-relative load moved, built from hand-encoded instruction bytes decoded through
    `Decoder`, in the byte-vector style of `tests/unit/signatures_test.cpp` (lines 54, 92-119).
    Mutations checked: not masking fails it; masking a non-address immediate (a `push` of a
    mapped-range constant that differs) must not pair as identical.
  - `Diff.UnmaskableFormSkipsStageAButFingerprints`: an absolute memory operand excludes the
    function from stage A and stage B still pairs it.
  - `Diff.IdenticalTwinsAreAmbiguousNeverPaired` and `Diff.StubsAreExcludedNotPaired`.
  - `Diff.NameAloneNeverPairs`: synthetic results with equal unique symbol names but different
    CFG features end ambiguous/added/removed, never paired.
  - `Diff.ThunksFollowTheirTargets`, `Diff.DifferentArchitecturesAreRefused` (`diff.architecture`).
  - `Diff.CorpusPairMatchesTheKnownChanges`: the ground-truth test above, over both libraries.
  - `cli.diff_corpus_pair_json` and `cli.diff_refuses_an_architecture_mismatch`, in the
    `cli.link_*` / `cli.project_link_*` style (`tests/CMakeLists.txt` lines 789-814).
  - No fuzz target: T1 adds no file-format reader; both inputs pass through the existing,
    already-fuzzed `load_binary` and `analyze`.
- **Done when:** the tests pass on the claimed hosts; the PR reports the measured counts on the
  corpus pair against the designed ground truth (every designed pair found, zero wrong pairings);
  and `docs/SUPPORT_MATRIX.md`, `docs/DESIGN.md` §17.2, `docs/PARITY.md` row 19 and this ledger's
  row are updated in the same PR (ledger rule 7), with the level moved only on that evidence.
- **Pitfalls:** extents are estimates (finding 4), so a truncated extent can split a true pair
  into added plus removed; the corpus oracle is what exposes it. An immediate that happens to lie
  in a mapped section but is a magic constant is address-tokenised only in the enumerated
  positions of step 4, and the mutation test guards it. Identical bodies can be folded by the
  linker (MSVC `/OPT:ICF`), which is why the twins assertion is a unit test. Two full analyses
  run in one process, as `link` already does; files at or over 64 MiB are memory-mapped
  (`image.h` lines 169-173), so no new memory bound is introduced.

**T2 — carry names, comments and types to a new build, with provenance and a review list.**

- **Files:**
  - `include/donkey/project/carry.h`, `src/project/carry.cpp` (new; added to the explicit
    `donkey_project` list, `CMakeLists.txt` lines 184-202, which already links `donkey_analysis`).
  - `apps/donkey-cli/commands.cpp`: `project carry <database> <old-image-id> <new-image-id>
    [--apply] [--json]` in the `project` dispatch beside `project link` (lines 3307-3344).
  - `tests/unit/diff_carry_test.cpp` (new); CLI tests in `tests/CMakeLists.txt` beside
    `cli.project_link_*` (lines 789-814), including a refusals script modelled on
    `tests/cli/project_link_refusals.cmake`.
- **Steps:**
  1. *Open and check.* Open the project, read `images()`, and require both ids to exist and to
     differ (`diff.same_image` otherwise). Re-load each recorded file and require its SHA-256 to
     still match the project's, refusing with `project.image_changed` exactly as `project link`
     does (`commands.cpp` lines 3328-3342): ids in the database must not be trusted against files
     that changed since import. Analyse both files and run the T1 matcher.
  2. *Dry run by default.* Without `--apply` nothing is written; the command prints the review
     list only. With `--apply`, all writes happen in one `write_transaction`
     (`project.h` lines 219-223), so a refusal or a crash leaves the project unchanged, and the
     same report is printed with `applied: true`. Undo stays the existing per-annotation edits.
  3. *What carries, per kind.* Annotations are `(image_id, kind, address, text)` rows
     (`project.cpp` lines 300-314; kinds at `project.h` lines 30-37) and survive re-import
     because they are stored separately from derived rows (`project.h` lines 22-23).
     A `rename` at a paired function's start carries to the new start for `identical`, `matched`
     and `changed` pairs. A `comment` or `bookmark` carries at a paired function's start for any
     pair, and at an interior address only for `identical` pairs, translated by the offset inside
     the function; interior addresses of `matched`/`changed` pairs are listed as not carried.
     `function`, `code` and `data` annotations are never carried (they assert analysis facts
     about the old build) and are listed as skipped by rule. Local names (`project.h` lines
     76-85, the v7 `local_names` table, `project.cpp` lines 316-327) carry only for `identical`
     pairs, key verbatim. Type applications (`project.h` lines 90-100) carry by `type_id`:
     types are a project-wide store, not per-image (`project.cpp` lines 258-294), so no type
     rows are copied; a `FunctionPrototype` application at a paired start follows the pairing,
     a `DataSlot` application follows only `identical` pairs by offset.
  4. *Conflicts are never overwritten.* If the new image already has a user rename or comment at
     the target, or a non-library type application there, the existing work is kept and the item
     is listed under `conflicts` (the G09 user-name rule, `docs/SIGNATURES.md` lines 68-69;
     `set_type_application` already encodes the library-source precedence, `project.h` lines
     234-242). Ambiguous and removed functions carry nothing and are listed. Carried applications
     are written with source `User` (`TypeProvenance::User`, `types.h` lines 32-37), the only
     source that fits what they are; no schema change is made (see Done when).
  5. *Provenance is the review report.* The JSON report records, per carried, conflicted or
     skipped item: kind, old and new addresses, the match status and evidence from T1, and both
     images' ids, paths and SHA-256s at the top level, plus summary counts. It is the durable
     record (`{schema_version, tool, tool_version}` envelope as in T1). The annotations table has
     no provenance column and the type-application `source` CHECK spans 0-4 (`project.cpp` lines
     367-371), so durable in-database provenance would be a schema v10 migration with a
     previous-version-open test (ledger rule 6, lines 66-69); that is a separate, later task if
     the report-as-record proves insufficient, and T2 does not smuggle it in. Carrying into a
     *different* project (which would need a type-table merge) is out of scope: both images must
     already be imported in the one project, by `project save` (`commands.cpp` line 3259).
- **Tests:**
  - `DiffCarry.RenamesCommentsTypesAndLocalNamesReachTheNewImage`: over a two-image project built
    from the corpus pair, assert `annotations(new_id)` and `type_applications(new_id)` after
    `--apply`, including a changed function's rename carried and its interior comment not carried.
  - `DiffCarry.DryRunWritesNothing`, `DiffCarry.ExistingUserWorkOnTheNewImageIsKept`,
    `DiffCarry.AmbiguousAndRemovedFunctionsCarryNothing` (listed, with reasons),
    `DiffCarry.SameImageIsRefused`.
  - `cli.project_carry_dry_run_json`, `cli.project_carry_applies_and_reports` (verified through
    the existing `project annotations --json` path, `tests/CMakeLists.txt` line 934), and
    `cli.project_carry_refuses_a_changed_file` (a mutated copy of the new binary, as in
    `project_link_refusals.cmake`).
- **Done when:** the tests pass; the refusal, conflict and dry-run behaviours above are each
  covered by a named test; no schema version changes. `docs/SUPPORT_MATRIX.md` and this ledger's
  row are updated in the same PR.
- **Pitfalls:** a rename carried onto a `changed` function is the user's name for a function that
  still exists under changed code — carried deliberately, and flagged `changed` in the review
  list so it is the first thing reviewed. Interior offsets are only meaningful under
  `identical` (masked-equal) pairing; under `matched` the bytes moved, so an offset would point
  into different code.

**T3 — a side-by-side view in the desktop app.**

- **Files:** `src/ui/session.h` and `src/ui/session.cpp` (a read-only companion image, loaded
  and analysed on the existing worker thread beside the open document; the session still holds
  exactly one editable document and still writes no SQL itself); `src/ui/diff_view.cpp` (new,
  beside `xref_graph_view.cpp`), declared in `src/ui/views.h` and registered in
  `src/ui/workspace.cpp`, with a menu entry through the command palette path. The diff
  computation itself is the T1 core (`donkey::diff_images` in `donkey_analysis`); if the preview
  needs the match before the companion analysis finishes, the view shows the session's busy
  state, never partial pairs.
- **Steps:** 1. The user picks a second file; the session loads and analyses it off the render
  thread like `open` (`session.h` line 116) and runs the T1 matcher there. 2. The view lists the
  T1 outcomes (identical, matched, changed, ambiguous, added, removed) with both addresses;
  selecting a pair navigates the main disassembly to the current image's address and offers the
  companion's address for copy/inspection. 3. The companion is read-only: no annotation editing
  against it, and opening a project still rejects multi-image projects
  (`project.multi_image_unsupported`). Lifting that rejection generally is G15-T2's desktop part,
  not this task; if the companion design starts to grow into a general multi-image session, stop
  and report it as G15-T2 work instead.
- **Tests:** a scripted UI test (`ui.script_diff`, in the style of `ui.script_xref_graph`),
  opening the corpus-pair files, asserting the view lists the designed pairs and that selection
  moves the main view to the current-side address; the pairing logic itself is already covered
  by T1, so the UI test asserts presentation and navigation only.
- **Done when:** the scripted test passes under the UI smoke configuration; no analysis or diff
  work runs on the render thread; `docs/SUPPORT_MATRIX.md` states the companion is read-only and
  that multi-image editing remains G15-T2.
- **Pitfalls:** the session's one-document invariant is load-bearing for save/undo; the companion
  must not enter `save_project`'s annotation snapshot. Pseudocode for the companion, if shown,
  goes through the same verified-IR path as the main document, never a second renderer.

Depends on, restated: G09 defines the masking comparison T1 reuses (its generator's
relocation-derived wildcards do not transfer to linked images, finding 1); G15-T2's project
database already holds two images for T2 (`project link` needs at least two), while its desktop
part is what T3 must not become. No owner decision is needed for T0 to T3 as scoped here; a
durable provenance column (T2 step 5) and a general multi-image desktop session (T3) are the two
named future decisions if they are wanted.

### G29 Assembling for patches (P2) [owner decision]

**Why.** Both reference tools let the user type an instruction to patch.

**Donkey today.** Byte patches only. Keystone is GPL-2 and forbidden.

**Tasks.**

- **T0.** Task-level plan.
- **T1.** Patch helpers that need no assembler: invert a conditional branch,
  replace an instruction with no-ops, force a jump, change an immediate. Each
  result is decoded again and compared before it is staged.
- **T2 [owner decision].** A text assembler: LLVM MC (Apache-2.0 with the
  LLVM exception, large), a small own encoder for the common forms, or the
  SLEIGH assembler if G26 chooses SLEIGH.

### G30 More containers and managed code (P2)

**Tasks.**

- **T0.** Task-level plan.
- **T1.** COFF objects and import libraries (extends G15-T1).
- **T2.** The dyld shared cache and Mach-O kernel collections: open one image
  out of the container, bounded and memory-mapped. (PARTIAL: the bounded cache
  index reader, `donkey-cli dyld list` and one-image open via `--dyld-image`
  are implemented over the mapped cache, with segments validated against the
  mappings and refused when they disagree; slide info, the code signature and
  local symbols are recorded, not interpreted or applied, so an image with
  slide info present is partial; sibling subcache files are listed but never
  opened; a kernel collection opens as one Mach-O image, with no per-kext
  prelink extraction. Tested on a hand-built synthetic cache only.)
- **T3.** Firmware: a raw loader with a user memory map and a vector table
  for Cortex-M, and peripheral names from a user-supplied CMSIS-SVD file.
  (PARTIAL: the `fwmap.` memory-map reader (`region`/`file`/`vector-table`/
  `entry` plus `arch`/`bits`/`endian` singletons, line-numbered errors, caps
  of 256 regions / 1,024 slices / 4,096 lines / 256 MiB mapped), the
  multi-segment raw loader beside the records branch, strict Cortex-M
  vector-table validation (word 0 stack pointer 8-byte aligned inside a
  writable region, word 1 odd in-image reset becomes the entry, later odd
  in-image words become handler symbols, unused slots are not errors) and
  the bounded hand-scanned CMSIS-SVD subset (peripherals, `derivedFrom`
  chains capped at 8, registers, fields, interrupts; no bundled vendor file)
  are implemented, with SVD names attached as register/handler labels only.
  Thumb lifting remains G13 and is not done, so firmware code does
  not thereby decompile; `enumeratedValues`, `dim` array expansion, clusters
  and `alternateRegister` are not read. Tested on hand-written synthetic
  fixtures only (`FirmwareMap.*`, `VectorTable.*`, `Svd.*`, `Firmware.*`,
  `cli.firmware_*`, `cli.svd_*`).)
- **T4 [owner decision].** WebAssembly.
- **T5 [owner decision].** DEX, Java class files and .NET metadata. These are
  not native code and need their own IR. Decide the scope first.

#### G30-T0 task-level plan (written 2026-12-09, before any G30 code)

Checked against `main` at `3692ec3`:

- `src/binary/image.cpp`: `detect_format` recognises only ELF, PE (`MZ`) and
  Mach-O magics and otherwise returns `Raw`; `parse_binary` dispatches on that
  to `parse_elf`/`parse_pe`/`parse_macho`/`parse_raw`; `parse_raw` makes one
  segment and one section at `LoadOptions::raw_base_address`; `load_binary`
  maps files at least `map_threshold_bytes` (default 64 MiB) read-only through
  `ByteBuffer::map_file` (`include/donkey/binary/byte_buffer.h`, which records
  the same truncation/SIGBUS caveat), refuses files over `max_file_bytes`
  (default 2 GiB) before mapping, and already special-cases two container
  kinds before `parse_binary`: Intel HEX/S-records (decoded to one flat raw
  image) and relocatable ELF (laid out and patched, buffer replaced).
- `src/binary/macho.cpp`: `parse_thin(reader, image, base, is_64, is_fat)`
  reads a thin header at offset 0 of the reader it is given, walks
  `LC_SEGMENT`/`LC_SEGMENT_64`, `LC_UUID`, `LC_MAIN`, `LC_SYMTAB` and
  `LC_FUNCTION_STARTS`, and adds `base` to every segment and section file
  offset (fat slices pass their slice offset, and the thin reader is the
  slice). Segment ranges are checked against that reader; section ranges
  against `image.file_size`. `include/donkey/binary/image.h` exposes
  `segments`, `sections`, `symbols`, `fat_architectures`, `uuid` and the
  function-starts range on `BinaryImage`, and `va_to_file_offset` /
  `file_offset_to_va` work in absolute file offsets, so a container-wide
  buffer with container-absolute offsets fits them unchanged.
- `include/donkey/binary/archive.h` / `src/binary/archive.cpp` (`read_archive`
  on a span, capped `ArchiveIndex` kept with a `partial`/`note` at the first
  malformed header) and `include/donkey/binary/records.h` /
  `src/binary/records.cpp` (`decode_records` to one flat image at its lowest
  address, 0xFF gaps) are the two container precedents, and
  `apps/donkey-cli/commands.cpp` has their shapes: `command_archive` (`list`,
  `--json`, whole-file read under a 1 GiB cap) and `try_parse_load_flag`
  (`--raw`, `--arch`, `--base`, `--entry`, `--bits`, `--endian` into
  `LoadOptions`). There is no user memory-map format, no SVD reader and no
  XML parser in the binary layer today (the only hand-written XML scanner is
  the GDB target-description one in `src/debug/gdb_remote_protocol.cpp`, not
  reusable from `donkey_binary`); the explicit source list for `donkey_binary`
  and the per-target fuzz blocks are in `CMakeLists.txt`, and
  `src/binary/isolation.cpp` serialises `LoadOptions` field by field for the
  isolated loader, so any new option must be added there or refused under
  `isolate` (fail closed, never silently dropped).

**T1 — COFF objects and import libraries: already read where #145 put it; no
new G30 work planned here, and the residual is named.** Verified 2026-12-09:
PR #145 (merged, `d72cdfb`) is G09-T2, not a loader task.
`src/analysis/signature_gen.cpp` reads x86-64 PE COFF objects, static archives
of them and PE import-library stubs for signature generation (stubs are
reported, not signed; other machines are `sig.machine`), with fixtures in
`tests/fixtures/sig/gen_coff/` and `tests/fixtures/sig/import/`, tests
`SignatureGen.*COFF*` and `cli.sig_make_writes_a_set_from_a_coff_archive`, and
the `fuzz_sig_object` seed. That is the COFF/import-library reading that
exists on `main`, and it is done in that sense only: it is **not** a
`BinaryImage` loader (`detect_format` has no COFF case, so a `.obj` through
`load_binary` falls through to `Raw`), and the G15 summary row still marks
G15-T1 PARTIAL (archives listed; members not yet opened as binaries). So
T1 is not replanned below. If the owner wants COFF objects loadable and
analysable as images, that is a new scoped task written after this T0 (its
own section-layout/base/relocation plan, like ELF relocatable objects in
`src/binary/relocate.cpp`); #145 must not be silently counted as it.

**T2 — dyld shared cache, and Mach-O kernel collections: list a cache, open
one image from it.** Format facts below are public format knowledge, cited
as such: the `dyld_cache_header` / mapping / image-info layouts as published
in Apple's open-source dyld headers (`CacheFileHeader.h`, `DyldSharedCache.h`)
and as read by LLVM's Mach-O dyld-cache reader. Implement from those
definitions in Donkey's own words, bounds-check every field with
`donkey/core/checked.h`, and vendor nothing from them. No real dyld cache is
fetched, committed or needed.

1. *Index reader (new `include/donkey/binary/dyld_cache.h`,
   `src/binary/dyld_cache.cpp`, following `read_archive`'s shape).*
   `read_dyld_cache_index(span, DyldCacheOptions{}) -> Result<DyldCacheIndex>`
   with `DyldCacheImageInfo {path, address, file_offset}` per image and
   `DyldCacheIndex {images, subcaches, slide_info_present, dyld_base_address,
   partial, note}`. Checks, in order: 16-byte magic is a known public
   `dyld_v1` variant (`dyld_cache.bad_magic`); header is at least the classic
   header size and the mapping array (`mappingOffset`/`mappingCount`), image
   array (`imagesOffset`/`imagesCount`) and path string pool behind each
   `pathFileOffset` lie inside the span (a truncated header or array is
   `InvalidInput` with no partial index — nothing is trustworthy; a malformed
   entry after valid ones keeps the valid prefix with `partial` and `note`,
   like `read_archive`); counts are capped (proposed: 1,024 mappings, 200,000
   images, 4,096-byte paths and 64 MiB of retained path bytes in total,
   names sanitised as everywhere else); each
   mapping's `address + size` and `fileOffset + size` do not wrap and lie in
   range, mappings are sorted and non-overlapping, and `initProt` bits beyond
   `maxProt` are refused; each image `address` lies inside exactly one
   mapping. Optional tables the index does not need (`slideInfoOffset/Size`,
   code-signature, local-symbols, branch-pool offsets) are recorded as
   present/absent only: nonzero but out of range makes the index Partial with
   a note, never a fatal error, and none of them is interpreted in T2.
   *Subcache structure:* when the header advertises a subcache array (offset
   and count fields in the public header generations that have them), the
   array range, entry count (cap 64) and each entry's extension string
   (printable, one path component, no `/`) are validated and listed in
   `subcaches`. Images that live only in a named subcache file are not
   listed from this file alone (their index entries are in that sibling);
   selecting one without the sibling supplied by the user is
   `dyld_cache.subcache_unavailable`. Resolving
   and opening sibling subcache files is explicitly **not** in T2's
   done-when; it is recorded as the follow-up, not guessed at.
2. *Open one image (the Mach-O plug-in).* API: `parse_dyld_cache_image(span,
   cache_path, selector, options) -> Result<BinaryImage>` for tests and
   fuzzing, and the buffering twin used by `load_binary` below. `selector`
   is an exact stored image path or `#<index>`; an unknown selector is
   `dyld_cache.image_not_found`, and there is no default-to-first image.
   The refactor is in `src/binary/macho.cpp` / `src/binary/parsers.h`:
   generalise `parse_thin`'s `base` into a container context (the header's
   offset in the reader, plus, for a cache, the validated mapping table and
   a single translate step from (segment vmaddr, segment fileoff) to an
   absolute file offset). Thin and fat behaviour must stay byte-identical —
   the existing Mach-O tests are the regression proof — and in the cache
   case the reader is the whole cache span, `image.file_size` is the cache
   size, and every segment, section, `LC_SYMTAB` and `LC_FUNCTION_STARTS`
   offset is stored cache-absolute through that one step. The convention is
   decided by validation, not assumed: the image-info `address` (the Mach-O
   header's virtual address) must lie inside the `__TEXT` segment the header
   declares, and the mapping-translated file offset of that address must
   equal the header's actual file offset; a segment whose fileoff convention
   disagrees is `dyld_cache.image_inconsistent`, never a silently shifted
   image. (Cache-declared offsets are cache-absolute — a real cache builder
   rewrites segment/section/linkedit offsets to cache file offsets, so
   `__TEXT` fileoff is the header's cache offset, not 0; image-relative
   declarations are the disagreement case. No file-backed segment of the
   opened image may cover another listed image's header, in virtual or file
   space: `dyld_cache_image_info` carries modTime/inode after `address`, no
   size, so the other headers bound the attribution.) Slide information is **not** applied: when present the image is
   `partial` with diagnostic `dyld_cache.slide_not_applied` saying addresses
   are the stored cache addresses, and `format_detail` names the cache, the
   image path inside it and the cache's dyld base. `BinaryImage::path` stays
   the cache path (project identity and SHA-256 are the cache's); the
   selector is in `format_detail` only.
   *Routing:* `LoadOptions` gains `std::optional<std::string> dyld_image`
   (`include/donkey/binary/image.h`), carried by `try_parse_load_flag` as
   `--dyld-image <path|#index>` and serialised in `src/binary/isolation.cpp`
   (or refused under `isolate`). In `load_binary`, when the selector is set
   the dyld-cache magic is checked next to the records branch and the cache
   is parsed over the (possibly mapped) whole-cache `ByteBuffer`, so
   `LoadedBinary::data` shares that mapping and no second copy of a
   multi-gigabyte cache is made; when the selector is not set, a cache file
   is `InvalidInput` `dyld_cache.needs_image` naming `--dyld-image` — never
   `Raw`, never the first image. `parse_binary` refuses the same way.
3. *Kernel collections.* A kernelcache/kernel collection is already a Mach-O
   the current loader opens; T2 adds a synthetic fixture proving the
   collection's own segments and entry load through that path, and records
   the boundary: per-kext extraction from the prelink text is **not** done
   (it needs the prelink-info dictionary read and validated first), so a
   collection is one kernel image in T2, listed as such.
4. *CLI and fixtures.* `donkey-cli dyld list <cache> [--json]` modelled on
   `command_archive` (human and JSON forms, `partial`/`note` shown), plus
   `--dyld-image` on the existing load-flag commands. Fixture:
   `tests/fixtures/dyld_cache/make_sample_dyld_cache.py`, a hand-built
   generator **written for this repository** (precedent:
   `tests/fixtures/minidump/make_sample_minidump.py`) that writes two minimal
   Mach-O 64-bit images (x86_64 and arm64 CPU types, `__TEXT`/`__DATA`/
   `__LINKEDIT` segments, `LC_UUID`, one `LC_SYMTAB` symbol) inside a cache
   with two mappings, an image array, a path pool, a dummy slide-info range
   and one subcache entry, and also writes each Mach-O standalone.
   `tests/fixtures/dyld_cache/PROVENANCE.md` states that no Apple cache,
   toolchain output or vendor file is used and names the public header
   definitions the layouts follow. Ground truth: an image opened from the
   cache has the same segments, sections and symbols as the standalone file
   (compared in the test, allowing only `file_size`, `path` and
   `format_detail` to differ).

   *Tests:* `DyldCache.ListsBothImagesWithPathsAndAddresses`,
   `DyldCache.OpensOneImageIdenticalToTheStandaloneOne`,
   `DyldCache.OpensTheSecondImageByIndexSelector`,
   `DyldCache.UnknownSelectorIsRefused`,
   `DyldCache.ACacheWithoutASelectorIsNeverRaw`,
   `DyldCache.TruncatedHeaderIsRefused`,
   `DyldCache.MappingPastEndOfFileIsRefused`,
   `DyldCache.UnterminatedImagePathIsRefused`,
   `DyldCache.WrappingMappingAddressIsRefused`,
   `DyldCache.ImageOutsideEveryMappingIsRefused`,
   `DyldCache.InconsistentSegmentConventionIsRefused`,
   `DyldCache.SegmentCoveringAnotherImageHeaderIsRefused`,
   `DyldCache.DuplicateImageAddressStopsTheList`,
   `DyldCache.TotalPathBytesAreCapped`,
   `DyldCache.SubcacheEntriesAreListedAndTheirImagesUnavailable`,
   `DyldCache.SlideInfoIsReportedNotApplied`,
   `DyldCache.KernelCollectionOpensAsOneMachOImage`,
   `cli.dyld_list` and `cli.dyld_list_json`.
   *Fuzz:* `fuzz/fuzz_dyld_cache.cpp` — index a span, then open image 0 and
   the last image when valid; assert every returned segment and section lies
   inside the input and counts stay within the caps (the `fuzz_archive`
   assertion shape). Corpus seeds are the generated fixture and truncations
   of it under `tests/fuzz/corpus/dyld_cache/`; CMake source and fuzz-block
   entries are added beside `archive.cpp` and `fuzz_archive`.
   *Done when:* the tests above pass on the headless presets; `dyld list`
   and `--dyld-image` work from the CLI; `fuzz_dyld_cache` runs 60 s under
   ASan/UBSan with no finding; the implementing PR updates
   `docs/SUPPORT_MATRIX.md` and `docs/DESIGN.md` §17.2 in the same change.
   *Pitfalls:* the default `max_file_bytes` (2 GiB) refuses many real caches
   before mapping — T2 does not raise it silently and does not bypass it for
   mapped files; a cache truncated by another process while mapped is the
   existing `ByteBuffer` SIGBUS caveat, inherited unchanged.

**T3 — Firmware: user memory map, Cortex-M vector table, CMSIS-SVD names.**
Steps in this order; each is separately testable, and if the implementing
work is split, the split (map reader, vector table, SVD) is recorded in the
ledger rows rather than merged into one oversized PR. No memory-map format
exists today: the raw path is the single-segment `parse_raw` above (CLI
`--raw --base --entry --arch --bits --endian`), and `records.cpp` flattens
HEX/S-records to one image at the lowest written address with 0xFF gaps.

1. *Memory-map reader (new `include/donkey/binary/firmware.h`,
   `src/binary/firmware.cpp`, following `records.h`'s span-in/`Result` shape).*
   Proposed grammar — one directive per line, `#` comments and blank lines
   ignored, numbers decimal or `0x`-hex, every error `InvalidInput` under
   `fwmap.` naming its 1-based line:

   ```
   arch arm
   bits 32
   endian little
   region <name> <address> <size> <perms>   # perms: subset of rwx, e.g. r-x
   file <file-offset> <address> <size>      # a slice of the firmware file
   vector-table <address>                   # optional, at most one
   entry <address>                          # optional, at most one
   ```

   Validation: at most 256 regions and 1,024 file slices and 4,096 lines;
   names sanitised and unique; `address + size` never wraps and `size > 0`;
   regions non-overlapping; each file slice lies inside the file span and
   inside exactly one region, slices do not overlap; singleton directives
   (`arch`, `bits`, `endian`, `vector-table`, `entry`) appear at most once
   and an unknown directive is an error, never skipped; the total mapped
   span is capped by a `max_mapped_bytes` parameter (proposed default
   256 MiB) so no allocation is sized from the map alone. The loader builds
   one `Segment`+`Section` per file slice (permissions from its region,
   name from the region), plus a zero-file-size segment per region with no
   slice (so RAM the file does not cover is still known, e.g. for the stack
   check below), sorted by address; `format` stays `Raw` with
   `format_detail` "firmware (user memory map)"; entry is the `entry`
   directive, else the vector-table reset handler (step 2), else the lowest
   file-slice address. Integration: `LoadOptions` gains
   `std::optional<MemoryMap> memory_map`; `load_binary` takes a branch beside
   the records branch (original bytes kept, file offsets absolute — no
   decoded copy), `parse_binary` handles the in-memory/fuzz path, and
   `parse_raw`'s single-segment behaviour is unchanged when no map is set.
   CLI: `--memory-map <file>` in `try_parse_load_flag`; the CLI reads the
   map file whole (proposed cap 1 MiB, like the archive-list read) and parses
   it before loading, so the library API stays span-based.
2. *Cortex-M vector table (in `firmware.cpp`, declared in `firmware.h` for
   tests).* Public basis: the ARMv7-M/ARMv8-M architecture references for the
   exception vector table (word 0: initial main stack pointer; word 1:
   reset handler; words 2-15: NMI, HardFault, MemManage, BusFault,
   UsageFault, reserved, SVCall, DebugMon, reserved, PendSV, SysTick;
   word 16+n: IRQ *n*), implemented in own words. Opt-in only: validation
   runs when the map declares `vector-table`, never guessed on arbitrary raw
   bytes. Strict checks (failure is `fw.bad_vector_table`, naming the word):
   the table's first 16 words lie inside one file-backed slice; word 0 is
   nonzero, 8-byte aligned and inside a writable region; word 1 is odd
   (Thumb bit set) and, bit 0 cleared, inside an executable file-backed
   region. Beyond that, each later odd word in an executable region is a
   handler: recorded as a Function symbol with the bit cleared (named in
   step 3 when an SVD names it, else `handler_<index>`); even, zero or
   out-of-range words are unused slots, not errors. `entry_point` becomes
   the reset handler. Honest limit, stated in the implementing PR's docs:
   Thumb decoding/lifting is G13 and not done, so this step makes a firmware
   image loadable, validated and entry-correct — it does not make its code
   decompile.
3. *CMSIS-SVD subset (new `include/donkey/binary/svd.h`,
   `src/binary/svd.cpp`).* User-supplied file only: read by the caller/CLI
   (`--svd <file>`, whole-file read under a proposed 16 MiB cap) and parsed
   from a span as `read_svd(span, options) -> Result<SvdIndex>`, so the
   library never opens vendor paths itself. Hand-written bounded scanner in
   the `gdb_remote_protocol.cpp` style — there is no XML library in the
   build and T3 adds none; unknown elements are skipped by subtree, depth
   capped (32), the five predefined entities decoded, CDATA and any other
   entity refused with `svd.` codes rather than half-parsed. Subset read:
   `peripheral` (`name`, `baseAddress`, `addressBlock/size` recorded,
   `derivedFrom` resolved to an earlier peripheral with a chain cap of 8
   and cycle refusal), its `register`s (`name`, `addressOffset`, optional
   `description` dropped) and `interrupt`s (`name`, `value`), and register
   `field`s (`name`, `bitOffset`/`bitWidth` or `bitRange`) recorded but not
   yet printed. Not read: `enumeratedValues`, `dim`/`dimIndex` array
   expansion, clusters, `alternateRegister`, access/read/write enums —
   each named as not done when the implementing PR lands. Caps (proposed):
   4,096 peripherals, 65,536 registers, 128-byte names; duplicate peripheral
   names and a `derivedFrom` naming nothing are errors. Use: register names
   become Object symbols at `baseAddress + addressOffset` with the
   peripheral in `Symbol::module`, and SVD interrupt names label the step-2
   handler symbols (vector index = 16 + IRQ value); `format_detail` records
   that names came from the user-supplied SVD file. No SVD file is bundled:
   the test fixture is hand-written with invented peripheral names.

   *Fixtures* (`tests/fixtures/firmware/`, with `PROVENANCE.md`): a
   hand-written memory map (flash `0x08000000`, RAM `0x20000000`), a small
   Python generator for the firmware bytes (vector table words plus filler;
   bytes are never asserted decoded, per the Thumb limit), and a tiny
   hand-written SVD (one base peripheral, one `derivedFrom`, registers,
   fields, two interrupts). No vendor file, header or register manual is
   copied; SVD element names follow the public CMSIS-SVD schema documents
   (Arm) in own words.
   *Tests:* `FirmwareMap.ParsesRegionsSlicesAndSingletons`,
   `FirmwareMap.RefusesOverlappingRegions`,
   `FirmwareMap.RefusesASliceOutsideAnyRegion`,
   `FirmwareMap.RefusesASlicePastEndOfFile`,
   `FirmwareMap.RefusesDuplicatesUnknownDirectivesAndWrappingSizes`,
   `FirmwareMap.RamWithoutFileBytesIsStillASegment`,
   `FirmwareMap.EntryComesFromVectorTableThenLowestSlice`,
   `VectorTable.ResetHandlerBecomesTheEntryPoint`,
   `VectorTable.RefusesAMisalignedOrNonRamStackPointer`,
   `VectorTable.RefusesANonThumbOrOutOfImageResetHandler`,
   `VectorTable.HandlersBecomeSymbolsAndUnusedSlotsDoNot`,
   `Svd.ReadsPeripheralsRegistersFieldsAndInterrupts`,
   `Svd.ResolvesDerivedFromAndRefusesCycles`,
   `Svd.RefusesTruncatedUnboundedAndDuplicateInput`,
   `Firmware.SvdNamesRegistersAndInterruptHandlers`,
   `cli.firmware_memory_map_loads`, `cli.svd_marks_register_symbols`.
   *Fuzz:* `fuzz/fuzz_memory_map.cpp` (map text over a fixed tiny image;
   asserts segments never wrap or overlap and stay within the caps) and
   `fuzz/fuzz_svd.cpp` (asserts accepted peripherals/registers stay within
   caps and derived-from names resolve), corpora seeded from the fixtures.
   *Done when:* the tests above pass; a HEX/S-record file and a mapped raw
   file still load exactly as before (existing `Records.*` and raw tests
   green); `fuzz_memory_map` and `fuzz_svd` each run 60 s clean; the
   implementing PR updates `docs/SUPPORT_MATRIX.md` and `docs/DESIGN.md`
   §17.2, including the Thumb limit in the same sentence as the loader.

**T4 [owner decision] — WebAssembly: scope question only, not planned.**
Nothing is promised beyond the question. For the owner to decide before any
T4 plan is written: binary modules only, or also the text format; validation
and listing only, or translation into Donkey's IR (which is modelled on
native integer code and has no linear-memory/call-indirect story yet); the
MVP core only, or also SIMD, threads and the component model; and whether
Wasm is in scope at all beside the native formats. No files, tests or
fixtures are planned for T4 here.

**T5 [owner decision] — DEX, Java class files and .NET metadata: scope
question only, not planned.** These are managed formats with their own
verification and runtime semantics (the ledger's original wording stands:
they need their own IR story before decompilation can be claimed). For the
owner to decide: which of the three first, if any; metadata listing only
(sources, types, methods) as a first step vs. bytecode translation; how
much of each runtime (Android framework for DEX, JVM class libraries,
the .NET base library) is in scope; and the licence/attribution basis for
any public format documentation used. No files, tests or fixtures are
planned for T5 here.

**Order and status.** T0 (this plan) first. T1 is closed as verified-existing
in the G09-T2 sense above, with the loader residual named for the owner.
Then T2 (index API modelled on `read_archive`, reusing the Mach-O loader),
then T3 (map reader, vector table, SVD subset). T4 and T5 stop at the owner
decisions recorded above; per sections 1-3, do not start them on an
assumption.

### G31 Scripting inside the app and full API coverage (P1)

**Why.** IDAPython and Ghidra scripts reach everything the user interface
can do, from inside the tool.

**Donkey today.** A JSON-RPC server with read methods, decompile, rename,
comment and type application; a batch mode; an optional Python client; C ABI
plugins. Scripts run out of process only, and the API covers part of what the
desktop app does.

**Tasks.**

- **T0.** Task-level plan.
- **T1.** An API coverage table in `docs/RPC.md`: every user action (make
  code and data, patch, bookmark, navigate, cross-references, types, debugger
  control) against its RPC method, with a test per method. Missing methods
  become tasks.
- **T2.** A script runner and console in the desktop app that talks to the
  live session through the same RPC, never on the render thread.
- **T3.** Read access to the verified IR for scripts, as versioned JSON.
- **T4.** Batch analysis of a directory with a script before and after each
  file.

**Pitfalls.** Python stays optional (`AGENTS.md`, "Settled decisions").

#### G31-T0 task-level plan (written 2026-12-09, before any G31 code)

**Read at `3692ec3` (this plan changes no code).** PARITY row 15 (`docs/PARITY.md` line 100, "Basic")
does not move: a plan is not a capability.

**What the server registers today.** `apps/donkey-cli/serve.cpp` is the whole JSON-RPC server (there is
no `src/server` or `src/rpc`): `dispatch` (726-767) routes 13 names, the same list `hello` advertises
(298-307): `hello`, `open`, `info`, `functions`, `strings`, `xrefs`, `disasm`, `callgraph`, `decompile`,
`annotations.list`, `rename`, `comment`, `type.apply`. Unknown names get `rpc.method_not_found` (766).
`docs/RPC.md` lines 53-67 matches this list exactly. What differs from the desktop is the session
behind it: the server `Session` (serve.cpp 84-93) owns its own `LoadedBinary`, one cached
`AnalysisResult` built once with default `AnalysisOptions{}` (284-296, line 289) and an optional
on-demand `Project`. Writes go straight to SQLite (`set_annotation` 675, `set_type_application` 716),
gated by `--project` + `--allow-write` (647-653); they are never seen by the desktop's in-memory
snapshot, and the cached analysis never takes the project's code starts, data ranges or function
edits into account, so a method added naively would write rows that change no later answer in the
same serve session. Two more facts the table below relies on: `command_batch` (945-1001) and
`serve_text` (1007-1036) construct a project-less `Session` (985, 1008), so batch writes are
impossible today; and `decompile` (563-624) lifts, applies DWARF parameter/stack names (594-600) and
project string literals (603-610), then prints pseudocode text and discards the `IrFunction`.

**What the desktop does instead.** `src/ui/session.h`: `Document` is immutable once published
(25-39); `Annotations` holds renames, comments, bookmarks, function edits, code starts, data ranges
and local names (41-89); `Session` loads, analyses and persists on a worker thread (102-104), edits
mark the project dirty and persist only on the next explicit save (170-172), and boundary edits
re-run analysis through `analysis_options_for` (`src/ui/session.cpp` 171-194; deferred while busy,
1228-1294). Navigation, patch staging and the debugger controller are render-side `UiState`
(`src/ui/workspace.h` 150-151, 240-282, 309-331). The `.donkeyui` runner (`src/ui/ui_test.cpp`,
driven from `src/ui/application.cpp` 370-375) is a test harness, not a user scripting surface.

**What the Python client wraps.** `bindings/python/donkey/client.py` starts `serve` with no
`--project`/`--allow-write` arguments (56-64), so no Python caller can use a write method. Typed
wrappers exist for 8 of the 13 methods (`hello` 113, `open` 116, `info` 119, `functions` 122,
`strings` 125, `xrefs` 128, `disasm` 134, `callgraph` 139); `decompile`, `annotations.list`, `rename`,
`comment` and `type.apply` are reachable only through generic `call` (82-104), which is how
`bindings/python/tests/test_client.py` 97-109 exercises them. Tests today: `cli.serve_session`,
`cli.serve_project`, `cli.batch_script` (`tests/CMakeLists.txt` 289-309), conditional
`python.rpc_client` (328-333), and `fuzz_rpc` over `serve_text` (root `CMakeLists.txt` 359).

**(a) Coverage table for T1, filled at T0 accuracy.** Verdicts: *Covered* = an RPC method performs
the action; *Partial* = a method exists but a named part of the action is missing; *Missing* = no
method. Counts: **4 Covered, 3 Partial, 10 Missing** of 17 rows. One cross-cutting caveat:
`annotations.list` (627-644) returns every persisted kind, so desktop edits saved to the same project
are *readable* over RPC; none of the Missing rows is *writable* there, and unsaved desktop edits are
invisible to a separate `serve` process.

| # | User action | Today | Evidence (code read at `3692ec3`) | T1/T2 method and test |
|---|---|---|---|---|
| 1 | Open a binary; image info | Partial | `open`/`info` work (serve.cpp 309, 334), but no runtime project attach/close; batch has no project (985); desktop open is async on its worker (`session.h` 112-116) | T1: none new; test the `hello.writes` matrix. T2: live `open` returns when the worker publishes |
| 2 | List functions, strings; disassemble; call graph | Covered | `functions` 380, `strings` 411, `disasm` 473, `callgraph` 511; `cli.serve_session` | T1: keep; extend limit/error tests |
| 3 | Cross-references to an address | Covered | `xrefs` 437 (optional `address` filter); `cli.serve_session` | T1: keep |
| 4 | Decompile a function | Partial | `decompile` 563 returns pseudocode text only: no line/source map, no user renames or local names applied, IR discarded (611) | T1: overlay project renames; T3: `ir` method for the IR itself |
| 5 | Rename at an address | Covered | `annotation_write_method(..., Rename, ...)` 656-682, dispatch 757-759; gated (647-653) | T1: keep; Python typed wrapper |
| 6 | Comment at an address | Covered | Same helper, dispatch 760-762 | T1: keep; Python typed wrapper |
| 7 | Make code (`C`) | Missing | UI: `src/ui/workspace.cpp` 122-124 → `AnnotationKind::CodeStart` (`include/donkey/project/project.h` 35); analysis seed (`include/donkey/analysis/analysis.h` 95). No RPC write | T1: `make_code {address}`; test: write, then `functions`/`disasm` change in the same session |
| 8 | Make data, array, string (`D`, `Shift+D`, `A`, `W`) and undefine (`U`) | Missing | UI workspace.cpp 125-145; `Session::define_string`/`undefine` (session.cpp 1164-1208) over `DataRange` (project.h 36, forms at 56-68) | T1: `make_data {address, text}` (same text forms, validated by `parse_data_extent`, project.h 63-64), `define_string`, `define_string16` (bounded 4096-byte scan, session.cpp 94-133), `undefine`; tests mirror `tests/ui/data.donkeyui` outcomes over RPC |
| 9 | Define/remove a function start | Missing | `Session::set_function_edit` (`session.h` 174-176; workspace.cpp 52-55) over `FunctionStart` (project.h 34) | T1: `function_edit {address, action}` (`define`/`remove`/clear); test re-analysis in `cli.serve_project` |
| 10 | Rename a local (parameter/frame slot) | Missing | `Session::set_local_name` (session.cpp 1142-1154), `Project::set_local_name` (project.h 199-200); no serve method (cf. `docs/SUPPORT_MATRIX.md`, G12-T3 "no serve methods") | T1: `local_rename {function, variable, name}`; test refused keyword/bad key, then decompile shows the name |
| 11 | Bookmark set/clear (`Ctrl+B`) | Missing | `Session::toggle_bookmark` (session.cpp 1296-1300), `AnnotationKind::Bookmark` (project.h 33); only incidentally readable via `annotations.list` | T1: `bookmark {address, text}` through the existing `annotation_write_method` helper (explicit set/clear, no toggle); test round-trip and clear |
| 12 | Patch bytes; read bytes; export | Missing | `PatchManager` stage/apply/revert/preview/export (`include/donkey/patch/patch.h` 47-88); CLI `patch apply` (commands.cpp 4289-4385); UI stages in `UiState` (workspace.h 309-326). `disasm` returns bytes only at decoded instructions (serve.cpp 500) | T1: `bytes {address, count}`, `patch.stage`, `patch.list`, `patch.export {path}` on a per-session `PatchManager`; tests: original-byte mismatch refused, export writes only the new file, `--force` semantics kept |
| 13 | Navigate (go-to, back/forward) | Missing | `UiState::navigate_to`/`nav_back`/`nav_forward` (workspace.h 240-282), `Workspace::go_to` (363-364), `resolve_location` (410) — render-thread state (150-151) | T2 (live only): `ui.navigate`, `ui.back`, `ui.forward`; CLI `serve` keeps `rpc.method_not_found` and must not list them in `hello` |
| 14 | Search bytes / immediate / regex | Missing | Core `search_bytes`/`search_immediate`/`search_text` (`include/donkey/analysis/search.h` 38-60); UI off-thread `AsyncSearchState` (search_view.cpp 144-173), 10,000-hit cap (line 22) | T1: `search.bytes`, `search.immediate`, `search.text` with `limit` ≤ 10,000; tests mirror `search.*` unit outcomes |
| 15 | Types: list, add, apply, read back, clear | Partial | Only `type.apply` (serve.cpp 685-724) exists, for an existing `type_id`; no `types.list`, no read-back of applications, clearing via `type_id` 0 (project.h 234) undocumented. Project API has `types()`/`type_applications()` (212, 232); CLI has `project type add\|list\|apply` | T1: `types.list`, `type.applications`; document + test `type_id` 0 clearing |
| 16 | Debugger: launch, continue, step, breakpoints, registers/memory | Missing | `DebugController` enqueue-only API (`include/donkey/debug/controller.h` 45-71), snapshot (21-43); UI controls and consent modal (debugger_view.cpp 56-141, 143-196). Serve `Session` has no controller | T2 (live only): `debug.*` over the existing `UiState.debug_controller`; CLI `serve` has no debuggee and lists none |
| 17 | Analysis control: re-run with user edits, cancel, options | Missing | Serve caches one default analysis per `open` and never re-runs (284-296). Desktop: `Session::reanalyze`/`cancel` (session.cpp 1228-1294, 1044), options from annotations (171-194); `AnalysisOptions.cancellation_token` (analysis.h 86) | T1: writes to code/data/function annotations invalidate the cache and the next read re-analyses with annotation-derived options (same construction as `analysis_options_for`); `analyze {}` forces a re-run and reports status. Cancel is a live-session host action (T2), not a CLI method: the sequential serve loop (924-941) cannot cancel its own in-flight request |

**(c) The T2 decision and what it implies for threading.** Taken from the ledger, not invented here:
the in-app runner talks to the **live** session through the **same RPC** (G31-T2 above). Consequences
the plan must honour:

- One protocol, two backends. CLI `serve` and the desktop must run the same `dispatch`/`handle_request`
  code over different session backends (the serve `Session` at serve.cpp 84-93 vs. `ui::Session`).
  `hello.methods` therefore differs by backend: `ui.*`/`debug.*` exist only live, and the table above
  records that rather than pretending CLI parity. Extracting the dispatch into a small core library
  (new `donkey_rpc`: `include/donkey/rpc/rpc.h`, `src/rpc/rpc.cpp`, explicit sources in the root
  `CMakeLists.txt`) behind a backend interface of core types only keeps `deps.core_has_no_ui_links`
  true: `donkey_session` (`CMakeLists.txt` 256-268, built headless) implements the live backend over
  its snapshots, `donkey-cli` keeps its stdin/stdout transport, and `donkey_ui` adds only the
  render-thread sinks. `apps/donkey-cli/serve.cpp` shrinks to the CLI backend + transport;
  `fuzz_rpc` (root `CMakeLists.txt` 359) follows the moved sources.
- Writes go through `ui::Session`, never `Project` directly. Live rename/comment/bookmark/make-*
  must land in the in-memory `Annotations` snapshot with undo (`Session::set_annotation`,
  session.cpp 1156-1162; `set_local_name` 1142-1154; `toggle_bookmark` 1296-1300), mark the project
  dirty (session.h 170-172) and defer re-analysis while the worker is busy (session.cpp 1233-1238) —
  exactly the desktop's own semantics. A direct-SQLite write from a script would be invisible to the
  UI, un-undoable and a second writer racing the session's save.
- Nothing runs on the render thread. The render loop draws via `Workspace::draw`
  (`src/ui/application.cpp` 446) and `UiState` is render-only (workspace.h 150-151). So: the script
  runs on its own thread, one request at a time (the same sequential contract `docs/RPC.md` 35-36
  gives the CLI); reads take immutable `shared_ptr<const Document>`/`Annotations` snapshots
  (session.h 25-39, 41-89) and need no lock held across analysis; decompile/search go through
  `JobScheduler` jobs with cancellation tokens and generation checks, as `AsyncDecompileState`
  (workspace.h 44-90) and `AsyncSearchState` (123-148) already do — a result for a superseded document
  or a cancelled script is dropped, never published; navigation/selection requests are queued as
  pending `UiState` actions and applied at the top of the next frame (the existing patterns are
  `function_edit_requested`, workspace.cpp 52-55, and `pending_command_`, workspace.h 464).
- Debugger calls are already enqueue-and-return (`include/donkey/debug/controller.h` 45-48): the
  script thread may call them, responses report the snapshot `revision`/state (21-43), and only a
  test/script may block in `wait_until` (76-78) — the render thread never does. Launch is the
  exception that stays a UI act: the consent modal (debugger_view.cpp 56-85) cannot be bypassed by a
  script; a live `debug.launch` request raises the same pending-launch modal and completes from the
  script's point of view only when the user confirms or cancels.
- Lifetime and cancellation. The runner holds pointers to `Session`/`Workspace` owned by `AppState`
  (application.cpp 27-32): it is stopped and joined before the session is destroyed (declare it after
  the session, or an explicit `stop()` before the loop exits — pick one in T2 and test it). Stop
  cancels the in-flight request's token (analysis/search already poll theirs: analysis.h 86,
  search.h 38-60); a script that ignores its token is bounded by the generation check on publish, and
  the console says so. `open` in live mode maps to `Session::open` (session.h 112-116): the handler
  returns after the worker publishes (or a timeout/cancel), which is the one place live timing
  legitimately differs from the CLI's synchronous load.

**(b) Task plans.**

**G31-T1 — Coverage table in `docs/RPC.md` + the missing CLI methods.** Depends: T0.

- Files: `docs/RPC.md` (table from (a) above, new methods, new/raised error codes if any);
  `apps/donkey-cli/serve.cpp` (annotation-derived `AnalysisOptions` built from the project's
  persisted annotations — reuse `parse_data_extent` and the `kMaxDataRangeBytes` cap, project.h 43,
  63-64, do not re-parse strings by hand; cache invalidation on `CodeStart`/`DataRange`/
  `FunctionStart` writes, mirroring session.cpp 1214-1221; rename overlay in `functions`/`decompile`
  names; new `*_method` functions beside their existing neighbours; `dispatch` 726-767; `hello` list
  303-305); `bindings/python/donkey/client.py` (typed wrappers for `decompile`, `annotations.list`,
  `rename`, `comment`, `type.apply` and every new method; `Client` gains optional
  project-path/write arguments passed to `serve`, lines 53-64); `bindings/python/tests/test_client.py`;
  `cmake/checks/check_serve.cmake`, `cmake/checks/check_serve_project.cmake` (extend, or add
  `check_serve_coverage.cmake` if the files grow unwieldy); `tests/CMakeLists.txt` (289-333 region);
  `docs/SUPPORT_MATRIX.md` and the G31 row (ledger rule 7). `fuzz/fuzz_rpc.cpp` needs no change —
  it drives `serve_text` over the same dispatch — but must still build and run.
- Steps: (1) read-backs first — `types.list`/`type.applications` (row 15, over `Project::types()`/
  `type_applications()`, project.h 212, 232) and local names read back through `decompile` (row 10);
  (2) the write/read methods of rows 7-12 and 14-15, plus row 17's forcing `analyze`, through the
  existing `write_refused` gate (647-653)
  so an unprivileged server refuses identically; (3) cache invalidation + rename overlay so writes are
  observable in the same session; (4) Python wrappers + project-capable `Client`; (5) docs.
- Tests (exact names to add/extend): `cli.serve_project` gains: make-code then `functions` shows the
  new start, make-data string then `strings`/`disasm` exclusion, `bookmark` round-trip through
  `donkey-cli project annotations`, `local_rename` refused for a keyword and visible in `decompile`,
  `patch.stage` original-byte mismatch refused (new `rpc.patch_failed` code, added to `docs/RPC.md`) and
  `patch.export` refusing to overwrite the source, `search.bytes` finds the fixture string,
  `type.apply` with `type_id` 0 clears. `python.rpc_client` gains
  `test_typed_wrappers_and_writes` against a `--project --allow-write` server.
- Done when: every row of the table is Covered in CLI `serve` or explicitly live-only (rows 13, 16,
  and the cancel half of 17); `hello.methods` equals the table; `ui.*`/`debug.*` return
  `rpc.method_not_found` from the CLI; full headless suite green.

**G31-T2 — Script runner and console in the desktop app, over the same RPC.** Depends: T1 (shared
dispatch) — may land its extraction first as its own step.

- Files: new `include/donkey/rpc/rpc.h` + `src/rpc/rpc.cpp` (`donkey_rpc` in root `CMakeLists.txt`,
  explicit source list); `apps/donkey-cli/serve.cpp` (CLI backend/transport only) and
  `apps/donkey-cli/CMakeLists.txt` (link `donkey_rpc`); `src/ui/session.h`/`src/ui/session.cpp` or a
  new `src/ui/rpc_live_session.cpp` in the headless `donkey_session` sources (root `CMakeLists.txt`
  256-259) implementing the backend over `Session`; new `src/ui/script_runner.h/.cpp` and
  `src/ui/script_console_view.cpp` in `donkey_ui` (295-310) with the window declared in
  `src/ui/views.h`; `src/ui/workspace.h/.cpp` (pending-action queue drained in `draw`, console
  toggle, palette entry beside G17-T1's); `src/ui/application.cpp` (runner lifetime, 27-32);
  `src/ui/components.h/.cpp` only if a shared component is genuinely missing (AGENTS "shared UI
  components first" — reuse `search_field`/`toolbar_button`); `tests/ui/script_console.donkeyui`
  (new) + `tests/CMakeLists.txt` UI-script registration; `docs/RPC.md` (live-only method namespace,
  backend-dependent `hello`).
- Design (per (c) above): the console sends one JSON-RPC request per line to the script thread; the
  runner executes a script file's requests sequentially against the live backend and streams results
  to the console pane under a mutex; Stop cancels the token. **No interpreter is embedded by T2:**
  "Python stays optional" (AGENTS "Settled decisions"; `bindings/python/donkey/__init__.py` 3-4) rules
  out a mandatory CPython in the core, so the first script surface is the console + request files —
  the same wire protocol an external Python script already uses — and embedding any interpreter is a
  separate later decision this plan does not take.
- Tests: `Session.*` unit tests for the live backend (snapshot reads while a load is in flight;
  write visible in `annotations()` and undoable; stale-generation result dropped);
  `ui.script_console` (.donkeyui): open fixture, run `decompile` + `rename` from the console, assert
  the pseudocode and the snapshot, run a `ui.navigate` and assert the selection moved, Stop during a
  search leaves the app responsive (extend the `ui.script_responsiveness` pattern).
- Done when: a script run inside the app renames, navigates and decompiles through the identical
  dispatch the CLI tests cover; no frame waits on a script (responsiveness script green with a
  deliberately slow request outstanding); `deps.core_has_no_ui_links` still passes.

**G31-T3 — Verified IR as versioned JSON.** Depends: T1 (`decompile` method shape); independent of T2.

- Files: new `include/donkey/ir/ir_json.h` + `src/ir/ir_json.cpp` (add to `donkey_ir`, root
  `CMakeLists.txt` 156-173); `apps/donkey-cli/serve.cpp` (new `ir` method reusing the lift at
  587-600: unknown function → `rpc.unknown_function`, verifier failure → `rpc.analysis_failed`,
  never a partial emission); `tests/unit/ir_json_test.cpp` (new, registered in
  `tests/CMakeLists.txt`); `docs/RPC.md` (schema).
- Schema sketch (`donkey.ir.v1`, addresses and 64-bit constants as hex strings per RPC.md 48-49 — a
  JSON number would lose bits past 2^53, serve.cpp 234-240; `op`/`condition` as the stable names
  from `ir_op_name`/`ir_condition_name` (`include/donkey/ir/ir.h` 90, 118) and `kind` from a new
  `ir_operand_kind_name` beside them — never enum ordinals, which new ops would silently renumber):

  ```json
  {"schema": "donkey.ir.v1", "tool_version": "<version>",
   "address": "0x400100", "name": "_start", "partial": false, "notes": [],
   "parameters": [{"name": "a0", "width": 8, "abi_register": "rdi",
                   "floating_point": false, "pointee_struct": ""}],
   "return_width": 0, "return_floating_point": false, "signature_inferred": true,
   "locals": [{"name": "v0", "width": 4, "offset": -4, "base_reg": "rbp", "is_parameter": false}],
   "pointer_structs": [{"parameter": "a0", "base_register": "rdi", "type_name": "a0_fields",
                         "applied": false,
                         "fields": [{"offset": 0, "width": 4, "name": ""}]}],
   "call_names": {"0x400109": "_start"},
   "unresolved_calls": [{"address": "0x0", "target": "0x0", "kind": "indirect", "name": ""}],
   "blocks": [{"address": "0x400100", "statements": [
     {"op": "Assign", "dest": {"kind": "register", "reg": "rax", "width": 8},
      "a": {"kind": "constant", "constant": "0x1", "width": 8},
      "b": {"kind": "none"}, "c": {"kind": "none"},
      "condition": "None", "width": 8, "source_address": "0x400100"}]}]}
  ```
  Field rules, from the structs at ir.h 130-226 and 313-339: operand = union by `kind` (`constant`
  → `constant` hex + `width`; `register` → `reg` + `width`; `memory` → `reg`/`index`/`scale` +
  signed decimal `displacement` recovered by reinterpreting the stored bits (ir.h 132, 159) +
  `width`, plus `name` only when non-empty; `block` → `block` index). Statement emission is
  conditional: `text` only for `Unsupported`; `switch_cases[]` only for `Switch`; `float_model`
  only for the FP ops; `call_arguments[]`, `signature_inferred`, `no_return`, `call_model`,
  `signature_source`, `call_writes[]` only for `Call`; `merged_width` only when non-zero;
  `writes_flags`/`unreachable` only when false/true. Every `IrFunction` field (313-339) appears;
  `partial` and `notes` are never dropped, so a Partial function still yields honest IR.
- Tests: `IrJson.GoldenForTinyFunction` (fixture `_start` at `0x400100`, golden compared field by
  field, not as one brittle string); `IrJson.EveryOpHasAStableName` (iterate the `IrOp` and
  `IrOperandKind` ranges, assert non-empty and unique names — a new op without a name fails); `IrJson.PartialKeepsNotes`;
  `IrJson.VerifierFailureEmitsNothing`; RPC-level: `ir` on an unknown address is
  `rpc.unknown_function`, on a Partial function returns `"partial": true`.
- Done when: golden + name tests pass, the schema is in `docs/RPC.md` with the version constant
  named, and `decompile` output is unchanged (the method shares the lift, not the formatter).

**G31-T4 — Batch analysis of a directory, script before and after each file.** Depends: T1.

- Files: `apps/donkey-cli/serve.cpp` (`command_batch` 945-1001: shared `--project`/`--allow-write`
  parsing with `command_serve` 891-923 instead of a fresh project-less `Session` at 985);
  `apps/donkey-cli/main.cpp` (99-100) + `apps/donkey-cli/commands.h` (31) only if flags move;
  `cmake/checks/check_batch.cmake`; `tests/CMakeLists.txt` (`cli.batch_script`, 303-309);
  `docs/RPC.md` Batch mode section (81-85).
- Shape: `donkey-cli batch <directory> --before <requests.json> --after <requests.json>
  [--project <db>] [--allow-write]`. Files are visited in sorted path order (deterministic output);
  per file: fresh session, `open`, run the before requests, force/await analysis, run the after
  requests, emit one JSON object `{path, sha256, before: [...], after: [...], error: null|{...}}`
  into a single JSON array on stdout. A file that fails (unreadable, bad script element) is recorded
  and the run continues; exit 0 only if every file ran clean, 1 if any file errored, 2 on usage —
  the existing batch exit contract (RPC.md 83-85) extended per file, stated in the docs update.
  The 16 MiB script cap applies per script file; request/response handling is the existing
  `handle_request` (802-845), so notifications stay silent.
- Tests: `cli.batch_script` gains a two-fixture directory case — before-script `open`-independent
  (`hello` only), after-script `functions`/`decompile` per file — asserting both result objects,
  order, and exit status; a write in the after-script refused without `--allow-write`
  (`rpc.write_disabled` recorded per file) and persisted with it into the `--project` database,
  read back with `donkey-cli project annotations`.
- Done when: the directory form runs before/after scripts per file with the exit contract above,
  the single-file form (`cli.batch_script` as today) is unchanged, and headless CI is green.

**Status:** T0 DONE by this plan (2026-12-09). T1-T4 TODO, in ledger order, T2 after T1's extraction.

**G31-T1 status (2026-12-09): PARTIAL, the CLI half done.** `docs/RPC.md` carries the finalized
coverage table (11 Covered, 4 Partial, 2 Missing-live-only of 17 rows; see its Coverage section).
`apps/donkey-cli/serve.cpp` registers 18 new methods beside the original 13 (31 in `hello`):
`make_code`, `make_data`, `define_string`, `define_string16`, `undefine`, `function_edit`,
`local_rename`, `bookmark`, `bytes`, `patch.stage`, `patch.list`, `patch.export`, `search.bytes`,
`search.immediate`, `search.text`, `types.list`, `type.applications`, `analyze`. Writes go through
`Project::set_annotation`/`set_local_name`/`set_type_application` behind the same
`write_refused` gate; boundary writes drop the cached analysis and the next read re-analyses with
options derived from the project's annotations (the `analysis_options_for` construction), and
project renames overlay `functions`/`decompile` while local names apply in `decompile`. A new
error code, `-32011 rpc.patch_failed`, covers patch stage/export refusals. Tests:
`cli.serve_project` (make-code then `functions` shows the new start, undefine-as-data then
`disasm` refuses, the same cycle restored, string/bookmark/function-edit rounds, searches, type
read-back and `type_id` 0 clearing, patch mismatch refused and export writing only the new file,
`local_rename` keyword/bad-key refusals and visibility in `decompile` on `add_three`,
`define_string16` on the utf16 fixture, `ui.*`/`debug.*` as `rpc.method_not_found`) and
`python.rpc_client` (`test_typed_wrappers_and_writes` against a `--project --allow-write` server;
the client gained `project`/`allow_write` and a wrapper per method). Remaining for T1 to close:
rows 13 and 16 are Missing in CLI `serve` by design (live-only, T2), row 1 has no runtime project
attach (batch projects are T4), row 4's IR/line map is T3, row 15 has no RPC type-add, and row 17's
cancel half is live-only. T2 (in-app runner, shared dispatch extraction) untouched, as planned.

**G31-T2 status (2026-12-10): PARTIAL, the runner slice done.** The dispatch moved out of
`apps/donkey-cli/serve.cpp` into a new core library, `donkey_rpc` (`include/donkey/rpc/rpc.h`,
`src/rpc/rpc.cpp`), behind a backend interface that speaks in core types only: immutable
snapshots for reads (with a generation the backend can declare superseded), store operations
for writes, the project type store, and the patch state both transports share. `serve.cpp`
is now the CLI backend (`CliBackend`: project-backed, analysis cached and rebuilt from the
project's annotations after boundary writes, exactly as T1 left it) plus the stdin/stdout
transport and batch; `serve_text` and every CLI message are unchanged (`cli.serve_*`,
`cli.batch_script`, `cli.local_names` green). The live backend
(`src/ui/rpc_live_session.cpp`, in the headless `donkey_session`) implements the same
interface over `ui::Session`: reads take its immutable document/annotation snapshots, writes
go through `Session::set_annotation`/`set_local_name` (undoable, dirty until Save Project,
boundary edits re-analyse on the session worker; the backend runs the deferred-reanalysis
retry itself, which in the app the workspace frame loop also does), and `open` returns once
the worker publishes. The Script Console (`src/ui/script_runner.*` on a `JobScheduler`
worker, `src/ui/script_console_view.cpp` in `donkey_ui`, a View-menu/palette window) runs
one JSON-RPC request per line — typed or from a file — sequentially off the render thread and
streams the responses; Stop cancels the run token and bumps the runner generation, and a
superseded or cancelled slow result (the `decompile` lift, the searches, which take the
token) is dropped (`rpc.superseded`, new `-32012`) instead of published. Live-only methods
exist only in the app's `hello`: `ui.navigate`/`ui.back`/`ui.forward` queue pending actions
that `Workspace::draw` applies at the top of the next frame, and `debug.*`
(`debug.status`, `debug.launch`, continue/step/pause/terminate/detach, `debug.breakpoint`,
`debug.memory`) are enqueue-only through the same pending queue — `debug.launch` only ever
raises the existing consent modal (the `DebugController` itself is shared with the runner
for snapshot reads under `UiState`'s own lock; launching stays a render-thread UI act). No
interpreter is embedded: scripts are request lines, and Python remains the external client.
Tests: `RpcBackend.ServeAndLiveBackendsAgreeOnReadMethods` (the same read requests over both
backends give the same result keys and values), `RpcBackend.LiveWritesGoThroughSessionAndUndo`,
`RpcBackend.LiveBoundaryWriteReanalysesInSameSession`,
`RpcBackend.LiveOnlyMethodsQueueAndCliRefuses`, `ScriptRunner.RunsFileAgainstLiveSession`,
`ScriptRunner.StopDropsSupersededResult`, and `ui.script_script_console` (hello, rename,
decompile, navigate and launch-consent queue against the live session in the running app).
Remaining for T2 to close: the type-store methods refuse `rpc.no_project` live (the session
holds no in-memory type store); script-staged patches live in the script session's patch
manager, not the Hex editor's; a `debug.launch` reply completes at queue time (consent
required) rather than waiting for the modal outcome; and the runner core sits in
`donkey_session` rather than `donkey_ui` so it is unit-testable headless (the console view
is in `donkey_ui`, as planned). T3 (the IR JSON method) and T4 (directory batch) untouched.

**G31-T3 status (2026-12-10): PARTIAL, the IR JSON method done.** A new `ir` RPC method returns
the verified IR as versioned JSON (`donkey.ir.v1`, the `kIrJsonSchema` constant in
`include/donkey/ir/ir_json.h`): `ir_to_json` (new `src/ir/ir_json.cpp` in `donkey_ir`) verifies
the function first and emits nothing on a verifier failure, then serializes every `IrFunction`
field — parameters, locals, pointer structs, call names, unresolved calls and blocks — with
stable snake-case op/condition/kind names (`ir_op_name`/`ir_condition_name` plus the new
`ir_operand_kind_name` and `ir_float_model_name` beside them in `ir.h`/`ir.cpp`, the one source
of truth; never enum ordinals), addresses and 64-bit constants as hex strings, a memory
displacement as signed decimal recovered from the stored bits, and conditional per-op fields
(`text` only for `Unsupported`, `switch_cases` only for `Switch`, `float_model` only for the
float ops, the call fields only for `Call`, `merged_width` only when non-zero, `writes_flags`/
`unreachable` only when false/true; there is no lane field — the IR models a wide register's
lanes as separate register operands, so only the modelled width is emitted). The method lives
in the shared `donkey_rpc` dispatch (src/rpc/rpc.cpp), so both backends answer it: `decompile`
and `ir` now share one lift helper (debug names, project rename and local names apply to both;
string literals stay a pseudocode-formatter option, so `decompile` output is unchanged), an
unknown function is `rpc.unknown_function`, a verifier failure is `rpc.analysis_failed`, and a
Partial function still yields its IR with `partial`/`notes` verbatim. The UTF-8 JSON quoter the
RPC already used moved to the core (`json_quote_utf8` in `donkey/core/json.h`) so the IR
serializer shares it instead of copying it. The Python client gained an `ir` wrapper. Tests:
`IrJson.GoldenForTinyFunction` (field-by-field golden at `0x400100`: a constant past 2^63 as an
exact hex string, register operands, a named memory slot with displacement -8, a call with
arguments), `IrJson.EveryOpHasAStableName` (every op/kind/condition name non-empty and unique),
`IrJson.PartialKeepsNotes`, `IrJson.VerifierFailureEmitsNothing`, `IrJson.InvalidUtf8NameIsReplaced`,
`IrJson.ConditionalFieldsFollowTheOp` (switch/unsupported), `IrJson.FloatAndCallConditionals`
(float model, merged width, writes-flags, no-return/unreachable),
`RpcBackend.ServeAndLiveBackendsAgreeOnReadMethods` (now including `ir`),
`RpcBackend.IrMethodShapeAndUnknownFunction` (schema shape, the Partial `_start` with notes,
`rpc.unknown_function`, missing address), and `ScriptRunner.RunsFileAgainstLiveSession` (an
in-app script file fetching `ir`). Remaining for T3 to close: coverage row 4 stays Partial for
want of a pseudocode line/source map (the plan assigns no CLI `ir` subcommand; the surface is
the library function and the RPC method), and T4 (directory batch) is untouched.

**G31-T4 status (2026-12-10): PARTIAL, the directory batch done.** As planned, the surface is
`donkey-cli batch <directory> --before <requests.json> --after <requests.json>
[--project <db>] [--allow-write]` in `apps/donkey-cli/serve.cpp` (no new RPC method, no desktop
surface): files are walked recursively (directory symlinks not followed, the scripts themselves
excluded wherever they sit), capped at 10,000, visited in sorted path order, and a file over the
loader's 2 GiB limit or not a regular file is skipped with a per-file diagnostic. Per file a fresh
`CliBackend` session `open`s the file, runs the before script through the shared `donkey_rpc`
dispatch, forces the analysis, then runs the after script; stdout is one JSON array of
`{path, sha256, before, after, error}` objects, `error` being the first failure (`batch.*` for a
skipped file, `rpc.open_failed`, `rpc.analysis_failed`, or the first script error's
`donkey_code`). A bad file or a script error is recorded and the batch continues; exit is 0 only
if every file ran clean, 1 if any errored, 2 on usage. The single-file form is unchanged (plus
the shared, optional `--project`/`--allow-write`) and still exits 0 when requests fail. Writes
follow the `serve` gate per fresh session: refused `rpc.write_disabled` without the project and
flag, persisted to the project with them. Tests: `cli.batch_script` gains the directory cases —
three fixture copies in sorted order with `hello`/`info` before and `functions`/`decompile`
after (and a silent notification), an empty bad file recorded-and-continued with exit 1, a
refused rename recorded per file with the following request and file still running, the same
rename persisted with `--project --allow-write` and read back through `project annotations`,
and the usage/empty-directory exits. Remaining for T4 to close: no per-file timeout (the
sequential dispatch runs to completion; the bounds are the file count, the loader size limit
and the 16 MiB script cap), and no in-app directory surface (the plan assigns the CLI batch form;
the desktop Script Console is T2's).

### G32 Collaboration (P3) [owner decision]

**Why.** IDA Teams and Ghidra Server let several analysts share one project.

**Donkey today.** Single-user projects.

**Tasks.**

- **T0.** A written design: a deterministic text export of names, comments,
  types and bookmarks that merges three ways and reports conflicts (so it
  works with any version control), against a server. The owner chooses.

---

## 6. PR description template

```
Task: G0X-TY <title>

What changed:
- ...

Tested (commands and results):
- ctest --preset headless-linux: N/N passed
- clang-headless: N/N passed
- dev-linux UI under Xvfb: N/N passed
- corpus summary: O0 a/39, O2 b/39, O3 c/39 (before: ...)
- [aarch64 under qemu, if relevant]: ...

Not tested / not done:
- platforms not run locally (CI covers ...)
- parts of the task left Partial and why

Docs updated: SUPPORT_MATRIX.md, DESIGN.md §17.2, IDA_GAP_LEDGER.md row G0X
```

## 7. Verifying AArch64 code on an x86-64 machine

You can cross-build the headless suite for aarch64 and run it under
qemu-user, so the corpus oracle runs on real AArch64 code. This is how the
AArch64 lifter was verified on 2026-10-31.

1. Install the tools:

   ```bash
   sudo apt-get install -y qemu-user gcc-aarch64-linux-gnu g++-aarch64-linux-gnu
   ```

2. Save this toolchain file as `/tmp/a64.cmake`:

   ```cmake
   set(CMAKE_SYSTEM_NAME Linux)
   set(CMAKE_SYSTEM_PROCESSOR aarch64)
   set(CMAKE_C_COMPILER aarch64-linux-gnu-gcc)   # or clang with CMAKE_C_COMPILER_TARGET
   set(CMAKE_CXX_COMPILER aarch64-linux-gnu-g++)
   set(CMAKE_CROSSCOMPILING_EMULATOR qemu-aarch64;-L;/usr/aarch64-linux-gnu)
   set(CMAKE_FIND_ROOT_PATH /usr/aarch64-linux-gnu)
   set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
   set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
   set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
   ```

3. Configure, build and run:

   ```bash
   cmake -S . -B build/cross-a64 -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE=/tmp/a64.cmake -DDONKEY_BUILD_UI=OFF
   cmake --build build/cross-a64 --parallel
   cd build/cross-a64/tests && qemu-aarch64 -L /usr/aarch64-linux-gnu ./donkey_unit_tests --gtest_filter='DecompilerCorpus.*:Ir.*'
   ```

   If a dependency download is blocked, point
   `FETCHCONTENT_SOURCE_DIR_CAPSTONE`, `_GOOGLETEST` and
   `_SQLITE_AMALGAMATION` at sources fetched by another build.

The ptrace debugger tests cannot run under qemu-user. They run natively on
the `ubuntu-24.04-arm` CI runner.

## 8. Suggested order for an unattended run

The tasks the oracle checks come first, because a wrong result fails CI
instead of slipping through:

1. G04-T0
2. G02-T1, G02-T2, G02-T3
3. G03-T2, G03-T1
4. G01-T1, G01-T2, G01-T3
5. G04-T1, G04-T2
6. G03-T3
7. G05-T1, G05-T2
8. G07-T1
9. G10-T1
10. G11-T1
11. Everything else

Do the tasks one at a time, each with its own PR and green CI, before the
next starts on top of it.

### Order from 2026-11-13

Most of the list above is done (see the table in section 4). From here the
order is the waves in `docs/PARITY.md` section 4:

1. **Wave 1.** G20-T0 to T3 first, because it measures what the rest is
   ordered by. Then G21, G24, G23-T1 to T3, and the open tasks of G04, G05
   and G01.
2. **Wave 2.** G09, G22, the open tasks of G10 and G06, G23-T4 and T5, G25.
3. **Wave 3.** G26-T0 (a spike, then an owner decision), G13, G08, G15-T2,
   G30.
4. **Wave 4.** G14, G27.
5. **Wave 5.** G12, G17, G31, G29, G28, G32.

Inside a wave, the dependency-ready task that moves the measured numbers most
comes first, and ledger order decides between equals (section 2, step 1).
Inside one gap, take its **[oracle]** and **[ground truth]** tasks before its
tasks without a machine check, and T0 of a G20 to G32 gap before any other task
of that gap.

Branch hygiene, so that `main` stays the one place where work lives:

- At most six task branches are open at once, and each has an open PR.
- Do not stack a branch on an unmerged branch unless the task depends on it.
  If you do, say so in both PRs.
- When a PR merges, delete its branch in the same session. When work is
  superseded, close its PR with a link to what replaced it, check that every
  commit on the branch is in `main` or in the replacement (`git cherry
  origin/main <branch>`), and then delete the branch.
- Never leave pushed work without an open PR. A branch with neither a PR nor
  a line in an open PR's description is lost work waiting to happen.