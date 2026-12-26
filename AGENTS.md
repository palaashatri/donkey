# AGENTS.md — Donkey

Donkey is a free, open-source, native binary reverse-engineering suite (disassembler, analysis graphs, decompiler, debugger) written in C++20 with a Dear ImGui + SDL3 desktop shell and a headless core. **Its goal is parity with IDA Pro and Ghidra for everyday work. It is far from that today**; [`docs/PARITY.md`](docs/PARITY.md) says where, area by area.

**Implementation started on 2026-10-30. The v1.0 scope (M0-M11) is implemented for the features and platforms it claims.** Working on `main` today (see `docs/DESIGN.md` §17.2 and `docs/SUPPORT_MATRIX.md` for evidence): bounded ELF/PE/Mach-O/raw import with optional process isolation, and readers for relocatable objects, Intel HEX, S-records, ELF cores and Windows minidumps (archives are listed), one image out of a dyld shared cache by `--dyld-image` selector with kernel collections as one Mach-O (subcache siblings are listed, not opened; slide info is reported, not applied), a raw firmware image placed by a user memory map (--memory-map/--fwmap) with a validated Cortex-M vector table and peripheral names from a user-supplied CMSIS-SVD file (--svd, synthetic fixture only; Thumb lifting is not done, G13); Capstone disassembly, CFG and xrefs, with x86 and AArch64 jump-table recovery; a verified-IR decompiler subset (x86-64, x86-32, AArch64) for integer code and scalar floating point (AArch64 scalar floating point is verified under `qemu-user` with GCC only), with a subset of direct calls to same-image callees resolved on x86-64 and AArch64 (a callee that lifts Complete, its own calls resolved the same way up to 8 levels deep (a recursive callee stays unresolved), returns an integer, reads only stack arguments the call can pass (integer ones, when the callee's stack reads are provable, G21-T3), and whose own code restores the stack pointer, the callee-saved registers and, on AArch64, x30, and computes with no register of its caller but the arguments (the frame check); arguments are matched to System V, Win64 or AAPCS64 registers and stack slots (the image format selects the convention, so PE x86-64 calls carry their arguments too), structuring that falls back to dominator trees, bounded copies of return blocks and node splitting for irreducible functions (`docs/AUDIT.md`, goal 8), then a goto structurer for every valid graph that nests no deeper than 128 levels (a deeper one prints as labelled blocks), each candidate checked edge by edge against the IR (G04-T5); SQLite projects with crash-safe backup/restore; safe patching (CLI and GUI hex editor); process-isolated C ABI plugins on POSIX; a JSON-RPC server with a batch mode and an optional Python client, and the same dispatch in the desktop app's Script Console against the live session (G31-T2, partial: the type-store methods refuse live and script-staged patches are session-local); a **native debugger on Linux (ptrace, x86-64/AArch64) and Windows (Win32 debug API, x64 and, partially, ARM64; G14-T4 Partial, windows-11-arm CI evidence pending), plus a partial macOS backend (Mach task ports plus BSD ptrace, x86-64/AArch64; G14-T3 Partial, `task_for_pid` needs the `com.apple.security.cs.debugger` entitlement or root, so CI runs its applicable test subset under `sudo`; `docs/SUPPORT_MATRIX.md` lists the macOS gaps and the evidence is pending)**, with hardware watchpoints on Linux x86-64 and conditional breakpoints on Linux in the library and CLI; and the SDL3 + Dear ImGui desktop app, packaged as .deb/.rpm/.tar.gz, .dmg/.zip, NSIS setup/.zip by `.github/workflows/package.yml`. Also working: DWARF 2-5 import with provenance, PDB 7.00 for C structures, enums, C++ class layouts (base classes with their offsets, vfptrs and vftable shapes, and methods, for classes without virtual bases; a class with virtual bases is reported and left out), procedures and globals, separate and compressed debug files with `.dSYM` lookup, Itanium, MSVC, Rust legacy and v0 demangling, a Swift `$s`/`$S` demangling subset and Objective-C class/method/category/selref metadata in Mach-O images (G25-T3 and its follow-ups; all partial; the Objective-C reader is checked on synthetic fixtures, with chained-fixup and object-file images refused whole), Itanium RTTI and vtables for ELF and MSVC RTTI for x86/x64 PE, library function signatures (format, matcher, a generator for x86-64 ELF objects and archives, one shipped set for musl 1.2.4), import binding across ELF images from the CLI, function matching between two images from the CLI (`donkey-cli diff`, G28-T1 partial: masked byte hashes, instruction fingerprints and call-graph/CFG structure with terminal ambiguity) and carrying names/comments/types from one build to the next in a project (`donkey-cli project carry`, G28-T2 partial: dry-run by default, one transaction on apply, conflicts never overwrite existing work, function/code/data annotations never carry, provenance is the JSON review report with no schema change; no desktop diff view yet), Go pclntab function starts and names and build information for ELF and Mach-O images (G25-T1, partial: the 1.2/1.16/1.18/1.20 layouts and build information from the named sections, dependency lines not surfaced; no PE table location), a type store with a bounded C declaration parser and desktop Types-panel add/edit/remove for user-defined types with located parse-error refusal, reference checks, undo/redo and save_project() persistence via Project::replace_types (G05-T4 partial; Linux/macOS UI legs pending), make-code/data/array/string edits with undo and inline data/array/string/undefined rows in Disassembly (G12-T2, `ui.script_data_inline`, `ui.script_utf16`; Linux/macOS UI legs pending), struct layouts behind pointer arguments, desktop windows for search, symbols, the cross-reference graph and classes with a command palette, a differential decompiler corpus (`DecompilerCorpus.*`, interpreter in `donkey/ir/eval.h`), a bounded CLI `emulate` that interprets one function's lifted verified IR over a copy of the image's bytes with preset registers and mapped memory, reporting the return value, registers and changed bytes and stopping with a diagnostic at anything unmodelled (G27-T1; G27-T2 partial adds an opt-in writable image copy, a bounded free-less stub heap and import hooks, in the library and through the CLI's `--writable-image`, `--heap-size` and return-only `--import-return`), a desktop Emulate panel in the Decompiler view that emulates the selected function off the render thread (lifted and verified on a worker; register presets, step cap, writable image copy and stub heap) and keeps the result as a provenance comment or, for one file-backed write range, a data definition (G27-T3 partial: `ui.script_emulate` proves the comment round-trip on x86-64; the panel has no positional arguments, mapped inputs or import returns, and the data definition is not script-proven), emulation from a debugger stop in the library and CLI (`debug/emulate_start.h`: a stopped target's canonicalized registers, flag bits and a bounded stack copy -- read only, never written or resumed -- preset a run started at the stop's PC at a statement boundary; a non-zero ASLR delta with an absolute in-image operand is refused with `emulation.address_space` rather than guess-adjusted, register/stack code under a delta runs over memory built at runtime bases; `debug launch --emulate-at-stop` nests the outcome in the debug document, G27-T4a partial), a desktop "Emulate from stop" action (Debugger panel button, Navigate menu and palette entries, enabled only while the target is stopped, running that capture on a scheduler thread from the controller's published snapshot and showing the core's diagnostics verbatim, G27-T4b partial: `ui.script_emulate_stop` proves the not-stopped refusal everywhere and a real breakpoint stop's capture behind the native-debugger gate; the from-stop comment store is not script-proven), scripted UI tests (`docs/UI_TESTING.md`), memory-mapped loading of large files, and an SPDX SBOM in every package. Decoded but not lifted: 32-bit ARM (A32 and Thumb), RV64GC, MIPS and PowerPC.
Not implemented: structured output without `goto` for 913 of 1,986 sampled functions (G04-T5 prints them structured with gotos, 13,758 in all after W1b copies small blocks in place of gotos and prints two tests as one `&&` or `||` condition, where 985 were labelled blocks before; `docs/AUDIT.md` W1 and W1b); call arguments and results for calls to other images (their callers stay `Partial`), except, on x86-64 and AArch64, calls of twenty-four C library functions with executable models (and, on x86-64 only, of strcmp, strncmp and memcmp when a caller only tests the result against zero; overlapping copies/concats and non-ASCII char searches stop with `ir.eval_model`, and the fourteen models added after the original ten have no corpus function or R1 re-measurement yet), whose callers can be Complete, and a callee that reads a stack argument the call cannot prove (its caller is `Partial`), varargs decompilation and SIMD beyond the x86-64 forms the decompiler lifts (packed single/double SSE arithmetic and moves, packed integer moves, wrap-around and saturating add/subtract, the low, high and widening multiplies, `pmaddwd`, horizontal add/subtract, compares-to-mask, packed integer logicals, packed shifts, `pshufb`, the VEX three-operand forms of those, and `__m128`/`__m256` arguments and results; G08-T1 to T3 stage 4, `docs/SUPPORT_MATRIX.md`), the saturating horizontal forms, `pmaddubsw`, `pmulhrsw`, shuffles and unpacks beyond legacy SSE2 \pshufd\/\punpckl*\/\punpckh*\ (G08-T2 shuffle slice), and the VEX forms of the FP logicals, shuffles and broadcasts stay unimplemented, Thumb lifting, lifting for any instruction set beyond x86 and AArch64, signature sets beyond musl and signatures in the desktop app, typed call arguments from type libraries beyond integer and pointer arguments of x86-64 System V calls through the import stubs that a library applies to (one, for musl 1.2.4, is shipped and applies to programs whose imports bind to musl, G22-T3; such calls print the prototype's arguments and their callers stay Partial, G22-T4), unwind tables beyond the function starts they give (the `.eh_frame` and `.pdata` readers name starts), function discovery beyond the entry point, exported symbols, call targets, the ELF initialisation and termination functions and the starts of `.eh_frame` and PE x64 `.pdata` entries of the Mach-O `LC_FUNCTION_STARTS` table and of Mach-O compact unwind (`__unwind_info`) entries (no prologue scan, but x86 gap starts, see `docs/SUPPORT_MATRIX.md`; no-return calls are found only for imports bound to a runtime library and the functions propagated from them, and in an ELF shared library only when the program that loads it is given, G24-T3), the rest of Go metadata (locating a PE image's table, Go-specific lifting, dependency lines of the build information; function discovery from ELF/Mach-O pclntabs is Partial, G25-T1), Rust/Swift metadata and Swift demangling beyond the `$s`/`$S` subset, chained-fixup decoding, `objc_msgSendSuper` and indirect-send selector and receiver-to-method association, native debugging on macOS beyond the partial G14-T3 backend (worker-thread breakpoints are not reported; successful attach/detach, PDB-free module DWARF and the rest of the M7 suite are not covered there) and on Windows on Arm beyond the partial G14-T4 backend (CI evidence pending), remote debug adapters, and in the desktop panel positional arguments, mapped inputs, import returns and a script-proven data definition (G27-T3 partial; G27-T2's writable copy, heap and import hooks are partial), an assembler, a desktop diff view (the CLI function matcher, G28-T1, and project carry, G28-T2 partial, exist), PDB C++ class layouts with virtual bases (they are reported and left out), editing non-user types in the Types panel or applying stored project type applications in the decompiler (G05-T4 partial), several images in one desktop project, cross-image references for PE and Mach-O, screen readers, signed/notarised packages. Do not describe unverified platforms or unfinished milestones as working in READMEs, PRs or release notes. Check the truth table in `docs/DESIGN.md` §17.2 before claiming anything works. When this paragraph and the truth table disagree, the truth table wins: fix this paragraph in the same PR.

The full design — architecture, module rules, decompiler pipeline, debugger model, milestones M0–M12, acceptance tests and backlog — is in [`docs/DESIGN.md`](docs/DESIGN.md). This file is the short instruction sheet.

## Mission: parity with IDA Pro and Ghidra

Three documents direct the work past v1.0. Read them in this order.

1. [`docs/PARITY.md`](docs/PARITY.md): the scorecard (24 areas, each with what IDA Pro has, what Ghidra has, what `main` has, and a level), how parity is measured, the order of the work in five waves, and the decisions only the owner can make.
2. [`docs/IDA_GAP_LEDGER.md`](docs/IDA_GAP_LEDGER.md): gaps G01-G32. G01-G19 have task-sized plans with the files to touch and the tests that prove each task. G20-G32 are planned at gap level; the first task of each (T0) writes its detailed plan. Read sections 1-3 (rules, workflow, verification) before taking a task, and update the task's status row in the same PR.
3. `docs/DESIGN.md`, for the architecture a task must fit.

All three are plans and measurements, not capability lists: never cite them as something Donkey does.

Rules for parity work, on top of the ledger's rules:

- **Measure before you build.** A gap with a `[ground truth]` or `[oracle]` task gets that task first. The measurement decides the order of the rest, and its number goes in the PR.
- **Coverage never costs correctness.** The decompiler's `Complete` means executed and compared with the compiled code. Widening the subset by guessing is a regression, even if the output looks better. Unknown stays `Partial` or `Unsupported`.
- **Ground truth beats a reference tool.** Prefer comparing a stripped binary's analysis with its own unstripped build. Use open tools (`llvm-objdump`, `readelf`, `c++filt`, `gdb`, `qemu-user`, Ghidra run as an external program) as oracles second. IDA Pro is compared from its public documentation only.
- **Nothing proprietary enters the repository**: no IDA or Hex-Rays files, signatures, type libraries, SDK headers or output. Ghidra is Apache-2.0, so reading it and comparing with its output is allowed; vendoring any of it is a new dependency and needs the owner (ledger G26).
- **Stop for an owner decision.** `docs/PARITY.md` section 5 lists them. Do the spike or write the options; do not choose.
- **A level moves only on evidence.** The PR that moves a scorecard row updates `docs/PARITY.md`, the ledger row, `docs/SUPPORT_MATRIX.md` and `docs/DESIGN.md` §17.2 together.

## Where to start

The first-wave backlog of `docs/DESIGN.md` §16 (T000-T010 and the milestones through M11) is done. Do not restart it.

1. Read `docs/PARITY.md` sections 3 and 4, then the ledger's sections 1-3.
2. Take, in the current wave, a task that is TODO and whose dependencies are DONE: among those, the one that moves the measured numbers most (see "Highest leverage first" below), and between tasks of equal effect the first in ledger order. Today that is **Wave 1**: G20 (measure the decompiler on real programs), then G21 (call arguments and results), G24 (function discovery in stripped binaries), G23-T1 to T3 (unwind tables), and the open tasks of G04, G05 and G01.
3. For a G20-G32 gap, T0 comes first: write the task-level plan in the ledger, in its own PR, after reading the code the gap touches.
4. Before starting, check that no open PR or pushed branch already does the task (`git branch -r`, the open PR list). Finish or supersede existing work instead of starting a second copy.

## Commands

Validated hosts: macOS arm64 (AppleClang), Linux x86-64 (GCC 12/13, Ninja), and Windows x64 via MinGW-w64 GCC. FreeBSD is not a target (dropped 2026-12-07; a port can come later).

```bash
cmake --preset headless-macos       # core + CLI, no SDL/ImGui (also -linux, -windows)
cmake --build --preset headless-macos --parallel
ctest --preset headless-macos --output-on-failure --parallel 4

cmake --preset dev-macos            # core + CLI + desktop shell (also dev-linux, dev-windows)
cmake --build --preset dev-macos --parallel

# Desktop smoke tests need a display; on Linux CI they run under Xvfb:
cmake --preset dev-linux -DDONKEY_UI_SMOKE_TEST=ON
cmake --build --preset dev-linux --parallel
xvfb-run -a ctest --preset dev-linux --output-on-failure

# Release packages (static runtime, UI, smoke tests); then run cpack in the build dir:
cmake --preset package-linux        # DEB, RPM, TGZ (also package-macos, -windows)
cmake --build --preset package-linux --parallel
(cd build/package-linux && cpack)

# libFuzzer targets (Homebrew LLVM; AppleClang has no libFuzzer runtime):
cmake --preset fuzz-macos
cmake --build build/fuzz-macos --parallel
./build/fuzz-macos/fuzz_binary tests/fuzz/corpus/binary -max_total_time=60
./build/fuzz-macos/fuzz_ir tests/fuzz/corpus/ir -max_total_time=60
```

`-DDONKEY_USE_SYSTEM_SQLITE=ON` builds against the system SQLite when sqlite.org is unreachable. `.github/workflows/package.yml` is the reference for each platform's dependencies and release steps.

When you add or change presets, update this section in the same PR so it always lists commands that actually work.

## Settled decisions

| Concern | Choice |
|---|---|
| Language | ISO C++20 for all Donkey-owned code (Objective-C++ only for minimal macOS shims). No Qt, Electron, web UI, JVM, Rust or mandatory Python. |
| Build | CMake + Ninja + `CMakePresets.json`; explicit source lists (no `GLOB_RECURSE`) |
| UI | Dear ImGui **docking** branch, SDL3, SDL_GPU (`imgui_impl_sdl3` + `imgui_impl_sdlgpu3`), pinned revisions |
| Storage | SQLite with migrations |
| Decoding | Capstone (stable release) first; Zydis optional for differential testing |
| Tests | GoogleTest + CTest; libFuzzer + ASan/UBSan for parsers |
| Licence | MIT for Donkey code; MIT/BSD/Apache-2.0 dependencies; no GPL/AGPL without an explicit decision |

## Architecture rules

- **The headless core is the product.** `libdonkey` (formats, decode, analysis, IR, decompiler, project, scheduler) must build and run without SDL, ImGui, a display or a GPU. The GUI, CLI, debugger adapters and plugins are clients of its API.
- Module dependency direction and target names are in `docs/DESIGN.md` §2.3 and §11.2. UI code never parses binaries or writes SQL directly.
- **Untrusted input.** Every reader is bounds-checked and returns a status; no file is ever executed because it was opened. Truncated, overlapping or overflowing headers produce deterministic errors, never crashes or unbounded allocation. Add fuzz targets for each parser.
- **Responsive UI.** File I/O, analysis, decompilation and database writes never run on the render thread.
- **Shared UI components first.** Buttons, tables, trees, search fields and modals come from `src/ui/components`; features don't restyle their own.
- Public plugin boundary is a versioned C ABI or out-of-process RPC; C++ exceptions never cross it.

## Honesty rules

- A feature is done only when its acceptance tests pass on the platforms it claims (`docs/DESIGN.md` §12, §18). Unknown or partially-analysed results are shown as `Partial`/`Unsupported`, never as `Complete`.
- Never generate pseudocode by string formatting or an LLM; the decompiler works from verified IR (§6).
- Don't commit proprietary binaries, SDKs or code from IDA, Hex-Rays, Binary Ninja or other closed tools. Test fixtures must be redistributable, with provenance recorded (§11.5).
- Keep the milestone truth table in `docs/DESIGN.md` §17.2 accurate; update it in the PR that changes a milestone's state.

## Git workflow

- Never push to `main`. Branch as `agent/<area>/<milestone>-<topic>` (e.g. `agent/elf/M1-bounded-loader`), one backlog task per PR.
- PR description: task ID, what was tested (commands + results), platforms not tested.
- No warning-suppression blankets on project sources; build both Debug and Release before opening a PR.
- **`main` is the only place finished work lives.** Every pushed branch has an open PR, or is named in the open PR that carries its commits. Never leave pushed work with neither.
- Do not stack a branch on an unmerged one unless the task depends on it, and say so in both PRs.

## Delivering fast without lowering the bar

Speed comes from removing waits, never from skipping a check. Every review finding is fixed or answered with evidence, every test runs, nothing merges red, and the honesty rules above hold.

- **Review before review.** Before a PR is opened, and before each push to it, review the diff adversarially against ground truth (the loader, the ABI, the compiled code, the format specification): for every new rule, ask what input makes it give a wrong answer, and test that input. Most reviewer findings should be found here first.
- **One push per review round.** Collect every fix for a round of findings, run the full Debug and Release suites once, and push once. Each push cancels the CI run in progress.
- **Keep the pipeline full.** Finished, tested work goes up as a PR at once, so review and CI of one task overlap the work on the next.
- **Highest leverage first.** This is the rule for choosing the next task, and it replaces plain ledger order: among the tasks of the current wave that are TODO with their dependencies DONE, take first the one that moves the scorecard's measured numbers most (`docs/PARITY.md` section 3, `docs/AUDIT.md`), and say in the PR which number it moves and by how much.
- When a PR merges, delete its branch in the same session. Before deleting a branch that was not merged as it stands, prove that nothing is lost: `git cherry origin/main <branch>` must list no `+` commit that is not in the replacement. Close the superseded PR with a link to what replaced it.
- Before ending a session, list what is unmerged (`git branch -r --no-merged origin/main`) and report each branch as: has an open PR, superseded (with proof), or needs a decision.