System.Object[]
System.Object[]
System.Object[]
System.Object[]
| M3 Analysis graphs | VERIFIED | CFG with conditional/fallthrough/call/indirect and recovered jump-table edges (x86 and AArch64 in the GCC and Clang forms, evaluated from the bounds check and table bytes; `DecompilerCorpus.JumpTableIsRecoveredWithEvidence`, `DecompilerCorpus.JumpTableFixtureAgreesWithTheCompiledCode`, `Cfg.AArch64*JumpTable*`); unresolved indirect branches stay Partial; a recovered table's bytes in executable code are data: not decoded, and no function starts inside them (`Cfg.X86JumpTableInTextIsDataNotCode`, `Cfg.AArch64JumpTableInTextIsDataNotCode`, G24-T5); so are the words a PC-relative read of reached code proves (`Cfg.X86RipRelativeConstantIsDataNotCode`, `Cfg.AArch64LiteralLoadIsDataNotCode`, `Cfg.AArch64AdrpRelativeConstantIsDataNotCode`, G24-T5), while a `lea` alone proves nothing (`Cfg.X86LeaTargetStaysCode`); a jump to another function's start is a tail-call edge (`Cfg.JumpToAnotherFunctionIsATailCall`); import stubs are named by their import (`abort@plt`: ELF `.plt`, `.plt.sec` on x86-64 and AArch64, `.plt.got` on x86-64, PE IAT slots and MinGW `jmp *slot` thunks) and printed by the import's name in pseudocode, and one-jump functions are thunks, named `j_<target>` when the thunk has only a synthetic name and its chain of one-jump forwards (at most 8 links, without a cycle) reaches a function with a name (otherwise it keeps its name); function starts in gaps of x86 and x86-64 `.text` for ELF and PE images with no table or symbol naming them (`Function::from_gap`, a heuristic: after a return, trap or padding, opening with `endbr64`, `push` or `sub rsp`, outside every unwind range, no jump target; measured on R1 in `docs/IDA_GAP_LEDGER.md` G24-T2; `GapStarts.*`; a computed-goto interpreter gets handler blocks wrongly marked when no unwind table exists); a call to a no-return import bound to its runtime (or to a function propagated from one; for a shared library, bound in the scope of the program that loads it, named with `--program`; without it, a library's bindings are Unknown and none of its imports is marked no-return) ends its path, with no fall-through edge and no `return` printed after it (G24-T3: `Cfg.NoReturnCallEndsTheBlock`, `Analysis.PropagationUsesOnlyProvenMarks`, `Ir.NoReturnCallHasNoSuccessorAndNoReturnStatement`, `cli.decompile_prints_no_return_call_without_return`) (G24-T4: `Analysis.*Stub*`, `Analysis.*Thunk*`, `cli.functions_lists_import_stubs_by_name`, `cli.decompile_prints_import_calls_by_name`); Go pclntab starts and names for ELF and Mach-O images (G25-T1, Partial: the 1.2/1.16/1.18/1.20 layouts only, no PE table location or build information; `GoPcLnTab.*`, `Analysis.Go*`, `cli.functions_go_json`); call graph (`CallGraph.*`, `cli.callgraph_json`); rename/comment/bookmark/function-boundary edits survive save/reopen and undo/redo and re-run analysis (`Session.FunctionBoundaryEditsReanalyseUndoAndPersist`, schema v4); local names of parameters and frame slots (schema v7, `local_names`) survive save/reopen and undo/redo and are renamed in the Decompiler with F2 (`Session.LocalNamesSaveAndReopenWithTheProject`, `ui.script_rename`); local types for the same locals (schema v10, `local_types`: declaration templates resolved from a type-store name or a parser-checked snippet, print-only in the signature and declaration lines, set from the CLI, RPC and the desktop palette and undoable, `cli.local_types`, `Session.LocalTypesSaveAndReopenWithTheProject`, `ui.script_localtype`; register locals and the definition address in the key are not done); 10,005-node layout in 26 ms with search; cancellation and restart (`Session.*Cancel*`); JobScheduler priorities and worker bound (`JobScheduler.*`) drive the decompiler (visible function first, callees prefetched).; Rust symbols demangle in the legacy and v0 schemes (G25-T2: `demangle_rust`, tried before Itanium in `readable_name` and the CLI `demangled_name` so a legacy `_ZN` name no longer takes the Itanium path; 218 of 218 recorded `rustfilt` pairs match, `RustDemangle.*`, `cli.info_demangles_rust_exports`, `cli.info_demangles_rust_legacy_exports`).; Swift symbols demangle in a subset of the `$s`/`$S` scheme (G25-T4: `demangle_swift`, tried after Rust, Itanium and MSVC in both display paths; 50 of 50 docs-derived corpus pairs match — 18 transcribed from swiftlang/swift's `manglings.txt` and 32 constructed from the ABI Mangling document, with no local `swift demangle` verification because the generating host has no Swift toolchain — `SwiftDemangle.*`, `cli.info_demangles_swift_exports`).; Objective-C metadata in Mach-O images (G25-T3: `read_objc_of_image` walks the class list to each `class_ro_t` and its metaclass, reads instance and class method lists in absolute and relative forms, the category list (a `category_t`'s class resolved against the class list; an orphan category skipped and counted) and the selref slots, and analysis seeds each executable `imp` as `-[Class selector]`/`+[Class selector]`/`-[Class(Category) selector]` below symbol names, `Function::from_objc`, `AnalysisResult::selector_refs`, `Objc.*`, `cli.functions_objc_json`, `cli.xrefs_objc_selref_json`; a direct call to a function named `objc_msgSend` whose selector register (`rsi`/`x1`) provably holds a selref slot's contents in the same block gets a data xref to that slot (`Analysis.ObjcMsgSendCallsGetSelectorXrefs`, `cli.xrefs_objc_msgsend_json`), with no receiver-to-method association; checked on synthetic hand-built fixtures with no `llvm-objdump` verification because the generating host has none; chained-fixup and MH_OBJECT images are refused whole). | Jump tables in other shapes (left unresolved); literal pools beyond the reads of one reached block (x86-32, other architectures, an address carried across blocks or calls, a pointer loaded from memory); functions with a cold block below their entry (rejected by the verifier) |
| M4 IR/isolation | VERIFIED | Typed IR with verifier (widths, def-use, dominators, terminators); bit-vector oracle tests; unsupported instructions kept as opaque effects; isolated loader and plugin workers (POSIX; fail closed on Windows); libFuzzer targets for binaries (now including DWARF) and IR with a stored corpus. | Isolation on Windows |
| M5 Decompiler | VERIFIED | One engine for CLI and GUI; if/else, loops, switches, calls, parameters and returns render from verified IR only; source-line navigation (A16); Partial/Unsupported with notes. Loops: natural loops print as `while` and `do { } while`, with `break` and `continue`; a counter set just before the loop and stepped by a constant at the end of its latch prints as `for` (a register, or a memory slot at -O0); loops that -O2 and -O3 rotate into guarded `do`/`while` forms do not (G04-T3, partial). Goal 8: a dominator-tree fallback structurer, bounded copies of return blocks, and node splitting of irreducible functions (a loop a split leaves with two entries is copied by the fallback when its body is small: at most 16 statements per loop, 64 per function); 985 of 1,986 sampled functions stayed labelled (49.6%). G04-T5: a goto structurer prints every valid graph that nests no deeper than 128 levels structured (a deeper one prints as labelled blocks), with `goto` only for edges no structure expresses, and every candidate is checked edge by edge against the IR; 0 of the 1,986 are labelled; 986 had gotos at W1, and 913 have gotos (13,758 in all) after W1b copies small blocks in place of gotos and prints two tests as one `&&` or `||` condition (`docs/AUDIT.md`, W1). Indirect tail jumps are calls through their operand. On x86-64, calls of ten C library functions bound to the C library run executable models checked against the host C library, and strcmp, strncmp and memcmp run sign-only models whose callers are Complete only where the result is tested against zero (G21-T7, `LibcModels.*`, the `c_lib_*` corpus). | — |
| M6 Debugger MVP | VERIFIED (Linux x86-64, Linux AArch64, Windows x64) | Real ptrace/Win32 backends: launch to entry, breakpoints, step into/over/out, registers, memory read/write, pause, attach/detach, exit codes, no orphaned targets; multithreaded targets are all-stop (a breakpoint hit in a created thread stops every thread and is reported on that thread, `NativeDebug.BreakpointInACreatedThreadStopsTheProcessOnThatThread`); DebugController keeps commands off the render thread and never publishes stale registers; launch requires confirmation. | Other hosts report Unsupported |
| M7 Cross-platform debugger | VERIFIED for the claimed hosts | Same suite on Linux x86-64, Linux AArch64 and Windows x64 in CI. A refused attach explains the missing permission and leaves the adapter and static analysis usable (`NativeDebug.RefusedAttachExplainsItselfAndNothingElseBreaks`). ASLR (`NativeDebug.RelocatedExecutableTranslatesToItsStaticImage`) and a library loaded after launch (`NativeDebug.ModuleLoadedAfterLaunchMapsToItsStaticImage`: module appears, addresses map to its static image, breakpoint hits, frame named from its symbols). DWARF 2-5 names and types with provenance labels; user renames win over imported names across save/reopen (`Session.DebugInfoNamesNeverReplaceUserRenames`). | macOS, FreeBSD and Windows-on-Arm debugging; PDB; .dSYM |
| M8 Decompiler breadth | VERIFIED (integer subset) | Differential corpus (59 integer functions, compiled at -O0, -O2, -O3 and -O3 with x86-64-v2 on x86-64; the interpreter runs the lifted IR and compares it with the compiled function; any Complete result that disagrees fails CI). Measured at this commit (Complete and verified, of 59 per level): GCC 13.3 x86-64 57/54/49/50 at -O0/-O2/-O3/-O3-x86-64-v2; Clang 18.1 x86-64 58/51/51/50. On both, `c_mulhi_u64`, `c_mulhi_s64`, `c_udiv32`, `c_sdiv32`, `c_udiv64`, `c_sdiv64` and `c_div10` are Complete and verified at every level, and `DecompilerCorpus` asserts it for these two compilers on x86-64 (GCC on Linux only). The other hosts (MinGW-w64 GCC 14 x64, GCC 13 AArch64, Apple Clang 17 arm64, llvm-mingw Clang 23 arm64) were last measured on the earlier 39-function corpus and are not re-measured for this row. A callee's integer stack arguments are passed at the call when every slot it reads is provable (G21-T3); a stack argument it cannot prove keeps the caller Partial (`Ir.ACalleeWithAGapInItsStackArgumentsStaysUnresolved`). Wrong Complete results the corpus found, now fixed: 3-operand `imul`, unmapped `js`/`jns`, AArch64 `sxtb` and extended operands. Flags (x86, and AArch64 within a block from `cmp`/`tst`/`subs`/`ands`), `cmov`/`setcc`/`csel` family, sign widening, rotates and bitfield moves, register-offset addressing, x86 jump tables, struct layouts behind pointer arguments, x86-64 double-width multiply and divide (`mul`/`imul` high halves, `div`/`idiv` with an rdx:rax dividend), and a return value written as 4 bytes on one path and 8 bytes on another, are recovered. Per-ISA matrix: `docs/SUPPORT_MATRIX.md`. Type libraries (G22-T2): `donkey-cli typelib make` generates a library from preprocessed C headers with the bounded C declaration parser (integer constant expressions, and bit-fields laid out for System V x86-64 and AAPCS64, each checked against GCC), and one library ships, musl 1.2.4 for x86-64 Linux (1,563 declarations, `TypeLibMake.ShippedMuslLibraryLoads`, `typelibs/README.md`). G22-T3: a library's prototypes are applied to a project's ELF x86-64 and PE import stubs, as project type applications noted on the stub, where the import is shown to bind to a file the library provides and the library fits the image's ABI (`TypeLib.AppliesALibraryPrototypeToAnImportedName`, `TypeLib.ALibraryDoesNotApplyToAnotherCLibrary`, `TypeLib.AppliesAWin64LibraryToPeImportThunks`). G20-T2: every function of the R1 corpus of real programs (13 builds of zlib, Lua and SQLite, x86-64 and AArch64, and their stripped copies) is decompiled and counted, not executed: on `main` at `3530b46`, 1,269 of 8,406 x86-64 functions and 839 of 7,450 AArch64 functions are Complete, none Unsupported or InvalidIR (`donkey-r1 measure`, `R1.*`, `docs/SUPPORT_MATRIX.md` "Real programs"). G21-T1/T2 for AAPCS64: AArch64 direct calls to same-image callees resolve as x86-64 System V calls do, with the AAPCS64 clobber set (x30 included), and every resolved callee, on both architectures, must pass the frame check (its own code restores the stack pointer, the callee-saved registers and x30, and computes with no caller register but its arguments: `Ir.ACalleeThatDoesNotRestoreACalleeSavedRegisterStaysUnresolved`, `Ir.ACalleeThatComputesWithACallersRegisterStaysUnresolved`, `Ir.TheFrameCheckFollowsTheCallersBytesThroughAMergedWrite`); AArch64 on R1 rises to 1,086 of 7,450, and every `c_call_*` corpus function is Complete and verified at -O0, -O2 and -O3 under GCC 13.3 AArch64 (qemu-aarch64). The ten C library models of G21-T7 apply on AArch64 too (G21-T7 for AAPCS64: `x0`-`x2` in, `x0` out): AArch64 on R1 rises to 1,130 of 7,450, and every `c_lib_*` corpus function is Complete and verified at -O0, -O2 and -O3 under GCC 13.3 AArch64 (qemu-aarch64). A call of a no-return import with a fixed prototype ends its path and no longer keeps its caller Partial (G21-T5): R1 rises to 1,182 of 7,450 on AArch64 and 1,273 of 8,406 on x86-64 (unit-tested; no corpus function calls one). G21-T8: the x86-64 ELF stack-protector canary (`fs:0x28`, `mov` or `sub` into a 64-bit register) is one opaque, thread-constant value; the corpus rebuilt with `-fstack-protector-all` has 76, 76 and 70 functions Complete and verified at -O0, -O2 and -O3 (the same functions as without the protector; six -O3 SIMD loops are not evaluated), and R1 x86-64 rises to 1,323 of 8,406, then to 1,349 with sign-only comparison models (G21-T7). G08-T1: packed single/double SSE arithmetic (`addps`/`addpd`/`subps`/`subpd`/`mulps`/`mulpd`/`divps`/`divpd`) and packed moves (`movaps`/`movapd`/`movups`/`movupd`) on x86-64 lift lane-wise onto the scalar FP operations and are checked bit for bit against the compiled code (`DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`, Windows x86-64 GCC; the arithmetic functions are Partial for the MXCSR rounding reason, as scalar FP is); integer packed forms, AVX, NEON and vectorised loops stay Partial (G08-T2 to T5, `docs/SUPPORT_MATRIX.md`), stacked on it, G08-T2: packed integer moves (`movdqa`/`movdqu`) and wrap-around packed integer add/subtract at 8/16/32/64-bit lanes lift lane-wise on x86-64 and are Complete (`Ir.PackedIntegerArithmeticMatchesNativeLanes`, `Ir.PackedIntegerMovesCopyAllBytes`, the `simd_*_i*` corpus functions; saturating/widening forms stay Unsupported by test), and the `movq`/`movd` lane moves MSVC emits for the packed corpus copies (a `movq` load zeroes the high lane) lift lane-wise with `movlps`/`movhps`/`movlpd`/`movhpd`/`movlhps`/`movhlps`, checked by hand-encoded unit tests with the MSVC corpus run in CI as final proof; saturating/widening/shuffle packed forms, AVX, NEON and vectorised loops stay Partial (the rest of G08-T2 and T3 to T5, `docs/SUPPORT_MATRIX.md`). G08-T3 stage 1: the verifier accepts width 16 for assign/load/store moves only (16-byte constants, parameters and returns stay rejected) and the interpreter executes them as whole 16-byte memory accesses (`IrWideValue`, `IrEvalMemory::read_wide`/`write_wide`), holding the halves in the existing `xmmN`/`xmmN_hi` slots; every other 16-byte statement fails in the interpreter instead of truncating (`Ir.Wide16*`), and no lifter emits width 16 yet, so no corpus result changes. | Floating point beyond the scalar and packed-FP forms above, SIMD beyond packed FP and packed integer wrap arithmetic, `adc`/`sbb`, AArch64 `ccmp`, double-width multiply/divide outside the x86-64 functions measured above, varargs other than a printf-family constant format's integer arguments (G21-T4), AArch64 jump tables, typed call arguments from a type library beyond x86-64 System V integer and pointer arguments through an import stub (G22-T4 does those: the call prints them and its caller stays Partial), type libraries in the desktop app, applying a library to Mach-O, bit-fields for Win64 and Apple arm64 |
| M9 Plugin/patching | VERIFIED | Versioned C ABI, capability checks, unload after every execution (`PluginTest.TrustedPluginIsUnloadedAfterEachExecution`), crash/timeout isolation (POSIX), A20; hex and instruction patches export to a new file with original-byte checks and no partial output (A21); CLI reproduces GUI queries with JSON. | Plugin isolation on Windows |
| M10 Performance/a11y | VERIFIED with stated limits | 100 MiB (every build) and 1 GiB (Release) within a 48 MiB anonymous-memory budget (A24); scripted UI tests for keyboard-only flows, IME composition/commit, focus loss, DPI changes, display removal, device loss and layout persistence; p50/p95/p99 report (`--ui-report`): input-to-frame p95 2.7 ms with 8 background analysis threads here; background work runs at lower priority. | Real monitor hot-plug (A22 partial); screen readers; reference-machine baseline |
| M11 Beta | VERIFIED (unsigned) | Packages for Linux x86-64/arm64, macOS arm64 and Windows x64/arm64 built, tested, installed, run and removed in CI; SHA-256 files; SPDX SBOM in every package and as a release asset; THIRD_PARTY_NOTICES; user guide (`docs/USER_GUIDE.md`); schema v1-v4 projects migrate, newer or corrupt ones are refused unchanged; reproducible build commands in AGENTS.md/README. | Code signing and notarisation need the owner's certificates |
| M12 v1.0 | RELEASE CANDIDATE | Scoped claims above; 26 acceptance projects in `tests/acceptance/manifest.json` (23 pass, 3 partial with stated gaps), checked against the registered tests by `acceptance.manifest`; offline headless pipeline (A26); per-platform screenshots captured by the app (`docs/images/screenshots`). | Signing/notarisation; the items in "Not claimed" |

### 17.3 Evidence record format

Whenever a state becomes `VERIFIED`, append a concise evidence record under the corresponding milestone row or an embedded milestone note:

```text
Milestone: M2
Commit: <full SHA>
Environment: <OS/version, architecture, compiler/version, Debug/Release>
Commands: <literal build and test invocation>
Results: <pass counts, fixture IDs/hashes, relevant benchmark sample>
Caveats: <known limitations, N/A rationale>
Reviewed by: <reviewer or agent and integration approval>
```

Do not replace historical failures with a success-only narrative. Keep an issue/PR link to any regression, and include the fix commit and rerun evidence. Do not clutter this file with raw CI logs; link to reproducible artifacts or exact commands.

### 17.4 Source-of-truth maintenance

- Root `AGENTS.md`: mission, decisions, architecture, milestone gates, release truth, agent rules.
- Root `README.md`: concise intro, screenshots **of real software only**, build usage, links to this file.
- Module READMEs: narrow API-specific usage. Never maintain a duplicate roadmap or architecture there.
- Source: documentation comments of invariants and non-obvious algorithms.
- CI/test artifacts: actual measured evidence and generated reports.
- GitHub Issues/PRs: granular active tasks and discussion, not substitutes for design/acceptance contracts.

Any accepted PR that changes a milestone requirement or supported capability must update this file **in the same PR**. Deleting superseded planning markdowns requires moving their still-valid content here and preserving relevant provenance before deletion.

---

## 18. Definition of Done and review gates

### 18.1 Atomic task Done

An atomic task is `Done` only when all apply:

- Real implementation uses published interfaces; no misleading stubs.
- Behavior and negative tests exist, pass, and assert meaningful invariants.
- Code formatted; relevant compiler warnings and sanitizers addressed.
- Thread safety, memory bounds, cancellation, and failure paths reviewed.
- Cross-platform implications assessed; no incompatible dependency sneaked in.
- Real fixture or user-visible demonstration available where applicable.
- Build/test commands and environment listed in PR; failure/unsupported cases disclosed.
- Merged to main, mainline CI green, obsolete branch/worktree removed.
- AGENTS truth updated if milestone or API support changes.

### 18.2 Subsystem Done

A subsystem is `VERIFIED` only when the corresponding milestone acceptance tests pass on the claimed platform/ISA matrix, public API usage is tested, persistence behavior is covered if relevant, the malformed-input suite is green, performance behavior is documented, and UX does not block core tasks. Compiling alone is insufficient.

### 18.3 v1 product Done

A user can install Donkey, import a supported binary safely, browse correct disassembly and references, save/reopen annotations, view only evidence-supported decompilation, use the debugger within its explicitly supported permission/platform envelope, run the core headlessly, and recover gracefully from malformed files/errors. Release artifacts, source, notices, provenance and tests are public and reproducible as documented.

---

## 19. Repository policy, architecture decisions, and prohibited drift

### 19.1 Decisions locked unless changed via reviewed ADR in this file

| ID | Decision | Rationale |
|---|---|---|
| D001 | Native C++20 throughout | One toolchain and tight control of systems-facing work |
| D002 | Dear ImGui docking + SDL3 + SDL_GPU | Flexible native GPU UI without Qt or embedded web stack |
| D003 | Headless analysis core | Testable, scriptable and platform-independent functionality |
| D004 | Shared design system before feature panels | Consistency, maintainability and controlled UI quality |
| D005 | Capstone via interface, not hard-wired deep in core | Replaceable decoding and testable behavior |
| D006 | Own versioned IR and decompiler pipeline | Necessary for architecture-independent semantics and testable reasoning |
| D007 | SQLite with revisions/provenance and commands | Durable project model and user-edit integrity |
| D008 | Plugin v1 uses C ABI/IPC | Avoid unstable public C++ ABI and isolate untrusted extensions |
| D009 | Single canonical AGENTS.md | Prevent contradictory roadmaps and fictitious progress |
| D010 | MIT as target, subject to complete license review | Permissive goal without unverified promises |

Change process: open a focused PR section `Architecture Decision Change: D###`, describe need, at least two alternatives, API/migration impact, test/CI impact, security/license impact, and rollback. Coordinator reviews; update decision and all affected acceptance gates **before** implementation drift.

### 19.2 Disallowed architecture moves

- Replacing Dear ImGui with Qt, Electron, browser app, Rust/GPUI or Slint without an approved new architectural decision.
- Making GUI state authoritative for symbols/functions/annotations.
- Calling Capstone directly from UI panels or tying public API to a decoder-specific structure.
- Using a string tokenizer as the primary decompiler IR.
- Treating `catch (...)` / thread isolation as a crash sandbox.
- Hard-coding local absolute build paths, developer home directories, secret tokens or SDK versions.
- Forking vendor libraries unless a demonstrated fix and maintenance plan exists.
- Shipping AI-generated source transformations without compiler/semantic validation and human-readable diagnostics.
- Inserting opaque binary blobs or proprietary decompiler components in an otherwise open-source release.
- Running unfamiliar user binaries for the purpose of static analysis.

---

## 20. Suggested first coordinator prompt

> You are the Donkey integration coordinator. Read `/AGENTS.md` entirely. Inspect the repository and establish what **actually exists**, without assuming any milestones are done. Implement only M0 in independently reviewable atomic slices: C++20 CMake scaffold, pinned dependency/license inventory, foundational result/ID contracts and tests, headless CLI `--version`, SDL3 + SDL_GPU + Dear ImGui docking smoke application, CI on the available real platforms, and an acceptance evidence record. Publish minimal checked-in public contracts before spawning other agents. Use separate worktrees for nonoverlapping tasks; never claim tests you have not run. Do not start a decompiler or a full set of UI mock panels as a substitute for the foundation. Make main compile after every integration. Update the truth table with verified evidence and leave unsupported platforms explicitly unverified.

### M0 coordinator completion checklist

- [ ] `cmake --preset ...` configures and builds cleanly on all claimed platforms.
- [ ] Native shell renders via pinned Dear ImGui docking + SDL3/SDL_GPU without Qt.
- [ ] Headless CLI works without display/GPU/runtime UI dependency.
- [ ] Foundational API headers are real, compiling, and unit-tested.
- [ ] Formatter/linter/CTest/CI are implemented and pass on claimed hosts.
- [ ] Dependency versions and redistribution notices are recorded.
- [ ] Fresh-clone build instructions verified by a second clean environment.
- [ ] Truth table and acceptance records updated with honest evidence.

---

## 21. Upstream references to re-check before dependency upgrades

These references document **candidate technology**, not automatic approvals. Pin exact revisions in the repository once M0 starts.

- Dear ImGui: https://github.com/ocornut/imgui ; docking: https://github.com/ocornut/imgui/tree/docking
- Dear ImGui backend docs: https://github.com/ocornut/imgui/blob/master/docs/BACKENDS.md
- SDL3 + SDL_GPU Dear ImGui example: https://github.com/ocornut/imgui/tree/master/examples/example_sdl3_sdlgpu3
- SDL3 / GPU API: https://github.com/libsdl-org/SDL ; https://wiki.libsdl.org/SDL3/CategoryGPU
- Capstone: https://github.com/capstone-engine/capstone
- Zydis: https://github.com/zyantific/zydis
- LIEF: https://github.com/lief-project/LIEF
- LLVM project: https://github.com/llvm/llvm-project
- SQLite: https://www.sqlite.org/
- CMake presets: https://cmake.org/cmake/help/latest/manual/cmake-presets.7.html
- GoogleTest: https://github.com/google/googletest

---

**Final rule:** Donkey earns credibility with correct analysis, transparent limitations, useful native interactions, excellent tests, and reliable releases. Do not trade any of these for demos, task-count inflation, or unverified claims of feature parity.
