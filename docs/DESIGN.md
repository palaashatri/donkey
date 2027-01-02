# Donkey Engineering Constitution

> **Moved from `AGENTS.md` on 2026-10-20.** This is the long-form design, milestone and acceptance reference. Day-to-day agent instructions live in the root [`AGENTS.md`](../AGENTS.md), which takes precedence where the two differ. Wherever this document says "this file" or "AGENTS.md" as the owner of truth, read "this document plus the root AGENTS.md". Section numbering is unchanged.

> **Project:** Donkey (`donkey`)  
> **Purpose:** Free, open-source, native binary reverse-engineering suite  
> **Primary implementation:** ISO C++20 throughout the product  
> **Desktop:** Dear ImGui (docking) + SDL3 + SDL_GPU  
> **Platforms:** Windows x86-64/ARM64, macOS Apple Silicon/Intel, Linux x86-64/AArch64 (support gated by CI and real testing)  
> **License goal:** MIT for Donkey-owned code, subject to a verified third-party license inventory  
> **Status at authoring:** Design contract only. No implementation, benchmark, platform support, or parity has been demonstrated.  
> **Owner of truth:** This file. Update it as part of every feature-completing change.

**Read this entire file before changing source.** This is an executable engineering contract for human developers and AI coding agents. Terms such as **MUST**, **MUST NOT**, **SHOULD**, and **MAY** express requirement strength. The milestone gates, test evidence, and current truth below override optimistic claims in PR descriptions.

---

## 0. Mission, positioning, and nonnegotiable constraints

Donkey aims to become a production-grade, fully open-source alternative to IDA Pro, Hex-Rays, Ghidra, and Binary Ninja for authorized analysis of executables, libraries, firmware, crash artifacts, and other binary code. Its differentiators are responsiveness, useful native UX, transparent analysis, scriptability, reliable headless operation, and high-quality decompilation.

**We are not building:** a thin UI wrapper around Ghidra, a rebranded hex editor, a malware-execution environment, an AI-generated pseudocode viewer, or a collection of nonfunctional menu items.

### 0.1 Product principles (priority order)

1. **Correctness and honesty first.** Wrong instruction boundaries, invented types, silent data corruption, misleading pseudocode, and fake benchmark results are release blockers.
2. **Untrusted input by default.** A file being inspected must never execute just because it is opened or analyzed. Parsing and analysis must be bounded, fuzzable, and isolated where appropriate.
3. **The headless core is the product.** The GUI, CLI, debugger adapters, and plugins consume APIs from `libdonkey`; the core must run without SDL, Dear ImGui, a display server, or a GPU.
4. **One C++ implementation stack.** All Donkey-owned application and engine code is C++20 (with minimal platform-required Objective-C++ `.mm` shims on macOS). Build tooling, CI configuration, fixtures, and externally authored scripts are exceptions, not alternate application architectures. No Qt, Electron, browser UI, JVM runtime, Rust frontend, or mandatory Python runtime.
5. **A genuine shared UI component library first.** No feature owns an independently styled button, tree, panel, table, scrollbar, modal, or shortcut implementation when a common component exists.
6. **Responsive by construction.** File I/O, analysis, symbol downloads, decompilation, database writes, and debugging requests never block the render thread.
7. **Incremental and reproducible.** Every analysis artifact has provenance, dependencies, and revision information. Edits invalidate the minimum required downstream computations.
8. **Portable and inspectable.** The same project opens consistently on supported systems; outputs are diffable or inspectable and never silently discarded.
9. **No false parity.** A feature is complete only when passing its acceptance tests on its declared platforms and fixtures.
10. **License hygiene.** No proprietary IDA/Hex-Rays/Ghidra binaries or assets, copied closed-source algorithms, unverifiable code provenance, or dependencies with incompatible redistribution requirements.

### 0.2 Scope and support tiers

- **Tier A, initial release:** PE/ELF/Mach-O; Windows/Linux/macOS hosts; x86, x86-64, AArch64; static analysis; a usable native disassembly/hex/xrefs/functions/CFG workspace; persistent projects; basic pseudocode for a clearly defined supported instruction subset; local debugging on validated hosts.
- **Tier B, later stable releases:** ARM32, RISC-V, MIPS, PowerPC and selected other ISAs; additional loaders; richer C++ recovery, DWARF/PDB symbol intelligence; advanced debugging and automation; large binary workflows.
- **Tier C, research/long-term:** advanced obfuscation handling, firmware ecosystems, multimodule lifting, JVM/.NET/Wasm analysis, collaborative projects, semantic matching, microcode-level tooling, remote agents, and optional local AI assistance.

Do not advertise Tier B/C features as supported merely because a dependency recognizes some instruction bytes. **Decoding**, **control-flow recovery**, **lifting**, **decompilation**, **debugging**, and **binary rewriting** are separate capability claims.

### 0.3 Explicitly out of scope for the first stable release

- Executing untrusted code as part of routine static analysis.
- Automatic exploit generation, payload delivery, stealth or persistence functionality.
- Guaranteed reconstruction of original source code, original variable names, or the original build environment.
- Full feature parity with every competitor, every processor, and every operating system in v1.
- Kernel debugging, hypervisor debugging, live kernel modification, anti-cheat evasion, and undocumented-protection bypass.
- A cloud requirement, telemetry requirement, user account, or proprietary service dependency.

---

## 1. Technology choices and dependency policy

### 1.1 Mandatory foundation

| Concern | Choice | Policy |
|---|---|---|
| Language | C++20 | Compiler portability; avoid nonportable language extensions in shared core |
| Build | CMake + Ninja + `CMakePresets.json` | Reproducible presets, out-of-tree builds, locked dependencies |
| Dependencies | `vcpkg` in manifest mode or CMake `FetchContent` with pinned SHAs | Pick one canonical approach at M0; no unpinned HEAD and no hidden system-only dependencies |
| UI | Dear ImGui **docking branch**, pinned commit | Explicit docking + multi-viewport tests; do not assume base `master` includes the requested behavior |
| Windowing/input | SDL3 | Native IME, clipboard, input, windows, cursors, DPI and events via SDL APIs |
| GPU | SDL_GPU with `imgui_impl_sdl3` + `imgui_impl_sdlgpu3` | Primary path; SDL_GPU selects a suitable supported system backend |
| Storage | SQLite | WAL where safe, migrations, transactions, integrity checks, backup/restore |
| Tests | GoogleTest (or an M0-approved C++ equivalent) + CTest | Unit, integration, golden, property, fuzz, GUI smoke, performance |
| Formatting/lint | clang-format, clang-tidy, compiler warnings | CI-enforced; stable pinned configuration |
| Observability | Structured logging and tracing | Local/offline by default; privacy-aware, no automatic upload |

**SDL_GPU note:** it abstracts modern native APIs such as Vulkan, Metal, and Direct3D 12; it is not a guarantee that any GPU, OS version, or driver works. M0 must probe creation, swapchain, font rendering, multiple viewports, DPI changes, device loss, and renderer fallback behavior on real target systems. If SDL_GPU proves inadequate, a renderer change requires an architecture decision; do not covertly fork UI code per OS.

**Dear ImGui note:** use the official `docking` branch and official SDL3/SDL_GPU backend files at a pinned, mutually tested revision. Enable docking and keyboard navigation; enable platform viewports only after the complete lifecycle passes each target platform's tests. Account for `ImGui_ImplSDLGPU3_PrepareDrawData(...)` before the GPU render pass as required by the pinned backend, and re-check API spelling at every dependency upgrade.

### 1.2 Candidate dependencies, not blanket approvals

| Domain | Candidate | Decision gate |
|---|---|---|
| Instruction decoder | Capstone (BSD) | Pin **stable** reviewed release/commit; avoid a pre-release without explicit acceptance |
| Alternative decoder | Zydis (x86/x64) | Optional differential decoder; evaluate licensing, maintenance, and added complexity |
| Binary loaders | Own bounded readers first; LIEF evaluated as an optional adapter | Verify exact version/license and ensure we can fuzz and audit every exposed input path |
| DWARF | LLVM DWARF or equivalent open-source library | Public API stability, size, license, cross-platform packaging |
| PDB/CodeView | LLVM-based reader or own constrained parser | No redistributable proprietary SDK requirement for baseline analysis |
| Debug symbol indexing | Internal symbol/type model | All third-party symbol formats mapped to the same normalized types |
| Assemblers/patching | Keystone/LLVM MC considered | Explicit per-ISA correctness and license review before enabling writes |
| Compression | zlib/zstd or standard alternatives | Bound decompression size and ratio; record notices |
| Testing fuzz | libFuzzer + ASan/UBSan on supported toolchains | Persistent corpora and reproducible crash minimization |

All third-party components need a pinned upstream URL, commit/version, SPDX expression, license text/notice, vulnerability review, permitted uses, and redistribution verification in the M0 dependency inventory. Prefer MIT/BSD/Apache-2.0-compatible dependencies. **Do not add GPL/AGPL code to a purported MIT-only binary without prior explicit licensing decision.** No license text should be altered or removed. Licensing decisions are engineering requirements, not legal guarantees.

### 1.3 Target compilers and build characteristics

- Windows: current supported MSVC toolset and clang-cl; x64 first, ARM64 gated separately.
- Linux: supported Clang and GCC; x86-64 first, AArch64 gated separately.
- macOS: Apple Clang; arm64 first, x86-64 gated separately; isolated Objective-C++ platform shim permitted.
- Avoid C++ compiler ABI crossing public plugin boundaries. Public native plugins use a versioned **C ABI** or versioned out-of-process RPC, while implementation remains C++.
- Exceptions are permitted internally but never cross C ABI or foreign thread boundaries. Every exported API returns explicit status and diagnostics.
- Warn on narrowing conversions, signed/unsigned misuse, UB-prone shifts, shadowing and lifetime bugs. Do not enforce warning flags that break external vendored sources.

---

## 2. System architecture

### 2.1 Component graph

```mermaid
flowchart TB
    Desktop[donkey desktop\nDear ImGui + SDL3 + SDL_GPU]
    CLI[donkey-cli\nheadless tools and automation]
    Plugins[Plugin host and SDK\nversioned C ABI / IPC]
    API[libdonkey public application API\nqueries, commands, events, snapshots]
    Scheduler[Analysis scheduler\npriorities, cancellation, bounded workers]
    Data[Project model + SQLite storage\nrevisions, provenance, migrations]
    Parse[Binary ingestion\nELF / PE / Mach-O / raw]
    Decode[ISA decoders + instruction semantics]
    CFG[Function, CFG, xref and call-graph analysis]
    Lift[Normalized IR + SSA]
    Decomp[Decompiler passes + C-like emitter]
    Debug[Debug adapter interface\nWindows / Linux / macOS]
    Desktop --> API
    CLI --> API
    Plugins --> API
    API --> Scheduler
    API --> Data
    Scheduler --> Parse
    Scheduler --> Decode
    Scheduler --> CFG
    Scheduler --> Lift
    Scheduler --> Decomp
    API --> Debug
    Parse --> Data
    Decode --> Data
    CFG --> Data
    Lift --> Data
    Decomp --> Data
    Debug --> API
```

The diagram shows logical dependencies, not a mandate for each box to be an independent library or thread. **No lower layer depends on Dear ImGui, SDL, GPU APIs, or GUI-owned state.** Analyzers may consume and produce versioned data through explicit APIs; they may not directly edit GUI widgets.

### 2.2 Repository layout (target)

```text
donkey/
├── AGENTS.md                       # Short agent instructions (commands, rules, workflow)
├── docs/DESIGN.md                  # This document: canonical specification, plan, truth
├── README.md                       # Short project overview and installation links only
├── LICENSE                         # Approved project license
├── THIRD_PARTY_NOTICES             # License and attribution manifest (non-Markdown OK)
├── CMakeLists.txt
├── CMakePresets.json
├── vcpkg.json                      # If vcpkg is selected in M0
├── .clang-format
├── .clang-tidy
├── .editorconfig
├── .gitignore
├── .github/workflows/              # Build, test, fuzz, packaging/security
├── cmake/                          # Toolchains and shared CMake modules
├── include/donkey/                 # Stable public C++ API surfaces
│   ├── core/                       # IDs, Result, events, cancellation, versions
│   ├── binary/                     # BinaryImage/section/address contracts
│   ├── analysis/                   # Function, xref, CFG, discovery API
│   ├── ir/                         # Typed, versioned IR contracts
│   ├── decomp/                     # Decompilation result/status API
│   ├── debug/                      # DebugSession/adapter contracts
│   ├── project/                    # Storage and migration contracts
│   └── plugin/                     # Versioned C ABI and RPC schemas
├── src/
│   ├── foundation/                 # Allocators, spans/readers, logging, IDs
│   ├── binary/                     # Bounded readers, ELF, PE, Mach-O, raw
│   ├── decode/                     # ISA-independent decoder adapters
│   ├── analysis/                   # Code/data distinction, functions, xrefs, CFG
│   ├── symbols/                    # Imports/exports, DWARF, PDB, types
│   ├── ir/                         # IR nodes, verification, lift, SSA
│   ├── decomp/                     # Pass manager, type recovery, restructuring
│   ├── debug/                      # Common debugger state machine
│   │   ├── windows/                # Debug API adapter
│   │   ├── linux/                  # ptrace adapter
│   │   └── macos/                  # Mach/LLDB adapter subject to permissions
│   ├── project/                    # SQLite, serialization, migrations, jobs
│   ├── scheduler/                  # Async orchestration, dependency graph
│   ├── plugin/                     # Trusted native plugins, isolated plugin host
│   ├── ui/
│   │   ├── shell/                  # SDL event loop, SDL_GPU, docking/layout
│   │   ├── components/             # Shared UI primitives, theme, a11y helpers
│   │   ├── workspace/              # Panels, tabs, state, command registry
│   │   ├── disassembly/            # Virtualized assembly explorer
│   │   ├── pseudocode/             # Editor-like pseudocode viewer
│   │   ├── hex/                    # Hex/ASCII viewer/editor
│   │   ├── graph/                  # CFG, call graph, minimap
│   │   ├── debugger/               # Threads, regs, stack, memory, breakpoints
│   │   └── settings/               # Preferences, themes, shortcuts
│   └── app/                         # Top-level composition and lifecycle
├── apps/
│   ├── donkey/                      # Native desktop executable entry point
│   ├── donkey-cli/                  # Headless CLI entry point
│   └── donkey-plugin-host/          # Optional out-of-process plugins
├── tests/
│   ├── unit/
│   ├── integration/
│   ├── golden/
│   ├── e2e/
│   ├── fuzz/
│   ├── performance/
│   ├── fixtures/
│   │   ├── source/                # Tiny test program source + build recipes
│   │   ├── binaries/              # Redistributable fixture binaries only
│   │   └── manifests/             # Fixture provenance/expected structure
│   └── helpers/
├── tools/                            # Dev harness, fixture generators, smoke tools
├── packaging/                        # Windows/macOS/Linux packaging and signing
└── examples/                         # Public API and plugin usage
```

The tree is a **target**, not evidence that directories already exist. M0 establishes it incrementally. There is ONE root `AGENTS.md`: no parallel `TRUTH.md`, `ROADMAP.md`, `TASKS.md`, alternative `AGENTS.md`, or competing architecture documents. Per-module `README.md` files are allowed for API usage; code-generated documentation, machine-readable fixtures, licenses, and CI configuration are allowed. Substantial architectural decisions, release truth, and milestone gates belong **here**.

### 2.3 Module dependency rules

Allowed high-level direction:

```text
foundation <- binary <- decode <- analysis <- ir <- decomp
          \       \                    \          \
           \       symbols              project      scheduler
            \______________________________________________/

core APIs <- {desktop, CLI, plugins}
debug platform adapters -> debug API -> core APIs
```

This sketch is illustrative. Enforce the exact module graph through CMake target dependencies and automated dependency checks at M0. Major boundaries:

- `foundation` depends only on C++ standard library and approved low-level libraries.
- `binary` **must not** depend on disassembly, UI, plugin system, or debugger.
- `decode` produces architectural instructions and validated metadata; it does **not** invent function boundaries.
- `analysis` never assumes every decodable byte belongs to code.
- `ir` and `decomp` depend on normalized instruction semantics, never rendered instruction strings.
- `project` is an API-owned persistence subsystem; analyzers do not issue raw SQLite SQL.
- `ui` depends on public/core application APIs only; no UI callback executes a parser or analysis algorithm synchronously.
- `plugins` have capability-filtered services rather than raw mutable pointers into application internals.

### 2.4 Ownership and communication

- **Immutable public snapshots**: UI and CLI read `ProjectSnapshot` / `AnalysisSnapshot` with stable revision identifiers.
- **Command bus**: all writes (`RenameSymbol`, `SetType`, `AddComment`, `ApplyPatch`, etc.) are validated commands; each mutation records an audit entry and triggers invalidation.
- **Event bus**: `ProjectOpened`, `AnalysisProgress`, `FunctionChanged`, `DatabaseCommitted`, `DebugStopped` are versioned and queued.
- **Task scheduler**: CPU-bound analyses run on bounded background workers, I/O in separate bounded queues. Prioritize visible function over batch work, without starving background tasks.
- **UI thread**: exclusive owner of ImGui context, SDL window state, docking model, and GPU resources. Worker threads may produce data, never call ImGui.
- **Debug state machine**: debug sessions publish snapshots; UI requests operations asynchronously. Never infer a process is stopped from stale register data.

### 2.5 Data flow: open file to pseudocode

```mermaid
sequenceDiagram
    participant User
    participant UI as Desktop/CLI
    participant API as Core API
    participant Sandbox as Ingestion worker
    participant Store as Project DB
    participant Jobs as Scheduler
    participant Engine as Decode/CFG/IR/Decomp
    User->>UI: Open binary
    UI->>API: OpenBinary(path, options)
    API->>Sandbox: Parse with bounded resources
    Sandbox-->>API: BinaryImage + diagnostics
    API->>Store: Transaction: image + provenance
    API-->>UI: ProjectSnapshot (immediate)
    API->>Jobs: Queue discovery/analysis
    Jobs->>Engine: Decode, find CFG/functions, lift
    Engine-->>Store: Validated artifacts + revisions
    Store-->>UI: Incremental snapshot updates
    User->>UI: Inspect function pseudocode
    UI->>API: RequestDecompiler(functionId)
    API->>Jobs: Visible-priority job
    Jobs->>Engine: IR passes, type/CFG restructuring
    Engine-->>UI: Result or explicit unsupported/partial status
```

**Time to first UI interaction must not wait for full auto-analysis.** The on-disk file may be larger than RAM; loading can be paged or mapped behind safe readers. Any parsing process boundary must be designed so a crash is reported, the GUI survives, and the project remains recoverable.

---

## 3. Foundational API and correctness contracts

### 3.1 Addresses, arithmetic, and identity

- Never confuse **file offset**, **relative virtual address (RVA)**, **virtual address (VA)**, **mapped runtime VA**, or **source location**.
- Represent a code/data location as `{ImageId, AddressSpace, uint64_t offset}`; keep preferred image base and runtime relocation mapping separate.
- Use checked conversions and checked addition/subtraction for offsets, sizes, alignments, relocation, branch targets, and section bounds.
- Binary byte order is explicit. Decode alignment and instruction width are ISA attributes, not global assumptions.
- `FunctionId`, `ImageId`, `SectionId`, `BlockId`, `SymbolId`, and `TypeId` are stable project-scoped IDs, not dereferenced pointers or UI row indexes.
- Shared API entities include `schema_version`, `origin/provenance`, `confidence` where relevant, and an analysis revision.
- A target of a branch or xref may legitimately be unknown, external, dynamic, overlapping, or unresolved. Store that state rather than fabricating a target.

### 3.2 Parse/decode status model

Core operations return typed outcomes; never coerce all non-success cases into a generic empty result.

```text
Success | Partial | Unsupported | InvalidInput | ResourceLimit |
Cancelled | PermissionDenied | CorruptProject | InternalError
```

Diagnostics contain stable machine-readable code, severity, context (image/offset/function), and safe user text. No raw unbounded exception messages or potentially secret binary strings automatically enter logs.

### 3.3 Cancellation, re-entrancy, and resource limits

- Long-running APIs accept `CancellationToken` and `ResourceBudget` (CPU/deadline, memory, bytes, task count, optional recursion depth).
- Cancellation leaves the project in a valid committed revision, not half-written state.
- Parsers validate sizes before allocation; bound recursion, string scans, section counts, relocation counts, and decompress output.
- Decoder instances are per-worker or otherwise confirmed thread-safe at the pinned version; no unsafe global mutable engine state.
- Never submit unbounded work for every address in a 64-bit sparse address space.
- No data race, deadlock, persistent leaked thread, busy-wait render loop, or UI wait on a worker future.

### 3.4 Security boundary for input

Opening a binary **must not** launch it. Features that execute a target require an explicit, separate, user-initiated debugger workflow with host OS permissions. Treat third-party formats, debug symbols, archive members, compressed sections, external symbol servers, and plugins as hostile surfaces.

Initial reader protection may use checked parsing in-process during M1; by M4 or before wide public untrusted-file support, move crash-prone or high-risk ingestion into a **real OS process boundary** with CPU/memory/time controls. A thread, C++ `try/catch`, or `std::async` does not constitute sandboxing. On Windows/macOS/Linux document which OS isolation guarantees actually exist, and degrade safely if an isolation primitive is unavailable.

---

## 4. User experience and shared component library

### 4.1 Visual and interaction principles

Donkey should feel like a carefully designed native engineering tool, not an ImGui demo with a dark theme. Use density appropriate for reverse engineering, legible typography, consistent shortcuts, predictable focus, reliable selection, and smooth large-data interaction. Do **not** copy the visual assets or trademarked UI of competitors.

Design tokens, typography, colors, animation timing, spacing, icon alignment, focus ring, contrast, and component state are central and themeable. A11y is a product requirement: keyboard operation, color-independent state, IME, Unicode, high-DPI, text scale, and screen-reader exposure must be assessed explicitly. Dear ImGui alone does not provide complete platform accessibility; an adapter or platform-native assistive integration may be required. Record such limitations instead of claiming compliance.

### 4.2 Component library before feature-specific panels

Implement and test shared components in `src/ui/components/`:

| Group | Required primitives |
|---|---|
| Navigation | app menu, command palette, searchable tree, tabs, dock host, breadcrumbs, history back/forward |
| Editors | selectable monospace text, searchable large-file lines, syntax/semantic spans, inline edit, annotations, tooltip |
| Data | virtualized table, sorted/filterable columns, outline, multi-select list, lazy tree, status/progress view |
| Controls | button, toggles, split-button, checkbox, radio, combo, numeric input, search field, command binding |
| Feedback | toast, non-modal progress, modal confirmation, error details, empty/loading/partial state, diagnostics |
| Layout | resizable panes, multi-monitor scaling, persistent workspace presets, context menu, floating panels |
| Specialized | address input, hexadecimal byte grid, register-value view, graph viewport, minimap, diff markers |

Each primitive has: input contract, stable ID behavior, theme tokens, hover/focus/disabled/error states, text scaling, keyboard contract, test coverage, and screenshot baseline (where practical). Feature teams **must** consume shared primitives; they may extend through documented extension points, not copy-paste widgets.

### 4.3 Required first-party workspace panels

- **Start / Recent Projects**: clear open/import workflow, safety warning for running targets, recent list, project settings.
- **Disassembly**: address, bytes, mnemonic, operands, labels, comments, symbols, branch navigation, xref links, bookmarks.
- **Pseudocode**: typed C-like text, clickable symbols, synchronized selections with disassembly, per-function status/provenance.
- **Hex/ASCII**: virtualized byte ranges, configurable grouping, search, selection synchronized with addresses; edits gated.
- **Functions/Segments/Imports/Exports/Symbols**: sortable searchable indexes; lazy loading.
- **Strings**: bounded extraction, encodings, xrefs, search filters; no blind allocation for malicious counts.
- **Cross-References/Call Graph/CFG**: directed navigation, nodes/edges with metadata, zoom/fit/search, keyboard access.
- **Types/Structures**: view and edit recovered/user types with attribution and conflict handling.
- **Debugger**: target/process status, threads, breakpoints, registers, stack, memory, watches, disassembly source location.
- **Task/Analysis Monitor**: state, progress units, cancellation, CPU/memory budget, diagnostics.
- **Settings/Shortcuts/Themes**: persistent and importable, backed by validated schema.
- **Logs/Diagnostics**: structured, searchable, redaction-aware and exportable on user request.

A placeholder panel is allowed only while explicitly marked `Not implemented` in both UI and truth matrix; never show fabricated pseudocode, graphs, or registers.

### 4.4 Interaction acceptance rules

1. Disassembly/hex views **virtualize** rows; no ImGui widget per instruction in a million-instruction dataset.
2. A single logical selection/caret model is shared across disassembly, hex, pseudocode, xrefs, and graph navigation; synchronizations are best-effort and never forge address mappings.
3. All long actions give progress/cancellation and do not hold input hostage.
4. Dock layouts persist and recover after unplugging a monitor or changing DPI.
5. Users can operate main navigation and data inspection with keyboard only; focus is visible.
6. Multi-viewport windows are optional until proven stable on each target; a robust single-window docking mode must always remain functional.
7. Text input handles IME, copy/paste, Unicode and invalid/unavailable glyph fallback without crashes.
8. High contrast/theme changes must not encode graph or debugger states by color alone.
9. Performance screenshots are not evidence of correctness. Every displayed data field must map to a core API source.

---

## 5. Binary formats and processor architecture

### 5.1 Binary ingestion contracts

MVP loaders: **ELF**, **PE/COFF**, **Mach-O** (thin and fat/universal), and **raw binary with explicit user-supplied CPU/endianness/base-address metadata**. Every loader must:

- Validate headers, file bounds, offsets, lengths, alignments, section overlap and integer overflow.
- Preserve raw bytes and enough normalized metadata to reconstruct import/export tables, relocations, architecture, entry points, sections, segments and mappings.
- Permit malformed-but-partially-usable inputs only with explicit diagnostics and trustworthy bounds.
- Support multiple embedded images, image rebasing, and architecture variants without address collisions.
- Preserve unknown vendor fields and opaque regions rather than pretending to understand them.
- Expose random-access bounded reading and avoid eagerly copying entire giant files.
- Record file content hash, parser version, requested options, source origin, and import timestamp in the project.

Do not automatically unpack executable packers in M1. Treat archives, self-extractors, compressed debug sections, and fat binaries as bounded nested inputs with explicit expansion budgets.

### 5.2 Decoder and semantics interface

The processor registry supplies `ArchitectureInfo`, `DecodeInstruction`, `ClassifyBranch`, `RegisterBank`, `CallingConvention`, and eventually `LiftInstruction`. It must represent:

- Instruction mode (e.g., x86 16/32/64, ARM/AArch64 variants, endianness) and feature sets.
- Instructions with authoritative byte length, raw bytes, operands, implicit register effects, optional memory effects, branch metadata and known/unknown flags.
- Invalid and truncated encodings as normal results with forward progress rules; never infinite loops.
- Indirect calls/jumps as unresolved until evidence supports a target; delays and interworking where applicable.
- Conservative distinction between executable section bytes, likely code, known code, padding, and embedded data.

Decoder support does **not** imply correct semantics lifting; capability reporting is a tuple: `{loader, decode, cfg, lifter, decompile, debug}` for each ISA/OS combination.

### 5.3 Functions, CFG, xrefs, and types

- Discovery starts from entry points, symbols, exports, relocations, exception metadata, and validated call targets, with speculative discovery tracked separately.
- Represent overlapping functions, shared tails, thunks, tail calls, jump tables, indirect edges, exceptions, and noreturn hypotheses without corrupting the project.
- Every edge has source, target (optional), kind, evidence, and confidence; both incoming and outgoing xrefs are indexed.
- User overrides are higher-priority facts than heuristics but reversible; changing a function boundary must invalidate related CFG/IR/pseudocode.
- Symbols and types have namespaces, scoped names, provenance (imported/debug/user/inferred), and conflict resolution. Never silently overwrite user edits with analyzer guesses.
- Type system must eventually model signedness, widths, pointer qualifiers, arrays, structures, unions, bitfields, function prototypes, ABI calling conventions, and platform-specific layouts.

---

## 6. Decompiler architecture (not a string formatter)

### 6.1 Pipeline and intermediate representations

```text
instruction bytes
   -> decoded instruction + explicit semantic effects
   -> low-level instruction IR (register/memory/flags semantics)
   -> normalized CFG + call-site ABI facts
   -> SSA / memory-SSA or a clearly documented memory-effect model
   -> dataflow and alias analysis
   -> constant propagation / DCE / simplification / value tracking
   -> type and calling-convention inference
   -> structured control flow recovery
   -> language-neutral high-level IR
   -> deterministic C-like pseudocode + diagnostics + source maps
```

Requirements:

- IR defines bit-vector widths, signedness rules, endianness, CPU flags, memory spaces, side effects, atomics and undefined/unknown values.
- Use explicit `unknown/unsupported` semantic nodes with reason codes; **never silently erase** unmodeled instructions.
- Lifter conformance is tested on individual instructions and short programs. Validate arithmetic, carry/borrow, comparisons, shifts, memory, calls, returns, stack effects, and condition flags.
- All IR transformations preserve semantics by construction and must run a verifier before committing output.
- Deterministic pass ordering and canonical formatting enable golden tests and stable diffs; cache keys include engine version and settings.
- Pseudocode nodes map back to source address ranges; if precision is unavailable, show `unmapped`, not a fake location.
- User-defined names/types/comments survive decompilation updates.
- A failure in one function does not poison the whole project; surface `Unsupported`, `Partial`, and pass-level diagnostics.

### 6.2 Decompiler delivery sequence

1. **D0**: IR for basic arithmetic/moves/branches/stack operations in selected x86-64 subset; verifier, lifter unit suite.
2. **D1**: Correct structured output for straight-line functions and reducible if/else/loops with primitive integers.
3. **D2**: Calls, arguments, returns, ABI-aware stack/register recovery, basic locals and pointers.
4. **D3**: Better alias analysis, switch/jump tables, structs, arrays, global variables and symbol propagation.
5. **D4**: Optimized binaries, interprocedural inference, exception models, floating point/SIMD support per ISA.
6. **D5**: Rich C++ recovery including classes/vtables/RTTI/templates-related compiled patterns (without promising original templates), architecture expansion, rewrite-quality diagnostics.

D0–D2 are reasonable staged foundations, not evidence of product parity. Differential tests compile known source fixtures with GCC/Clang/MSVC where legally available and compare recovered **behavioral/structural facts**, not only pretty pseudocode snapshots. Use interpreter/oracle or execution-equivalence tests when feasible in a controlled sandbox; never execute unknown user files in the default pipeline. Optimization levels at least `-O0`, `-O1`, `-O2`, `-O3`, and applicable LTO fixtures eventually belong to the conformance suite.

### 6.3 Acceptance of decompiled output

The engine may report `Complete` for a function only if all emitted constructs use supported semantics and verifier checks pass; otherwise mark as `Partial`, annotate unsupported regions, and retain assembly fallback. Preserve deliberate unknowns. Do not optimize a guess into a claimed fact. Measure separately: (a) functions processed, (b) functions with supported semantics, (c) verified structure/behavior, (d) rendering stability, and (e) decompilation time distribution.

---

## 7. Debugger and target-execution boundary

### 7.1 Common debugger model

Debugging is independent from disassembly. Define a versioned `DebugAdapter` with:

- `Capabilities()` for launch, attach, detach, pause, step, step-over, step-out, continue, reverse support (if any), thread enumeration, register access, memory read/write, breakpoint/watchpoint types, module loads, stop reasons, symbol resolution and target architecture.
- `DebugSession` state machine: `Disconnected -> Launching/Attaching -> Running <-> Stopped -> Terminating/Detached/Exited/Error` with explicit transitions, stop IDs and event sequence numbers.
- Operations returning asynchronous completion and errors, including permission/policy/entitlement issues.
- Separate process memory addresses from on-disk image offsets and from relocated module addresses.
- Explicit user consent before target execution, write-memory, injection-like actions, or modifications.

### 7.2 Platform adapters

- **Windows:** supported native debugging APIs; process bitness/architecture and privileges handled explicitly.
- **Linux:** `ptrace` or permitted native APIs; handle Yama restrictions, signal delivery, thread states and executable mappings without security-policy bypass.
- **macOS:** approved Mach/LLDB facilities subject to code signing, hardened runtime and entitlements. Ship meaningful errors when access is denied; do not recommend disabling host security globally.
- **Remote:** future separately versioned client/server protocol with authentication, encryption, explicit endpoint authorization and audited capabilities; not required in MVP.

Initial debug MVP supports authorized local launch, pause/continue, step, software breakpoint, registers, stack and memory read on one validated host/ISA. Cross-platform parity is individually gated later. No secret privileged helper installation; any helper must be auditable, least-privilege and clearly consented to.

---

## 8. Project storage, history, and portability

### 8.1 Project format

- SQLite database with `PRAGMA user_version` migrations; canonical storage schema version is separate from analysis engine semantic version.
- A project folder/database stores source file content hashes, import metadata, images, mapped segments, instructions where cached, functions, blocks, xrefs, names, types, comments, bookmarks, UI layout, job state summaries and provenance.
- Original binaries are **not** silently copied; make embed/reference choice explicit. If referenced externally, missing/mismatched files produce recoverable diagnostics.
- Analyzer-owned cached artifacts have recomputation version IDs; user edits use protected namespaces and event history.
- Every write is transactional. Enable WAL only when the deployment/filesystem supports it; close/checkpoint correctly. Do not open a project simultaneously for write from multiple processes without a defined locking protocol.
- Migrations must be forward-only, reversible by backup/restore if not truly reversible, and tested across supported schema versions.
- Preserve older files with a read-only fallback if the engine is newer than the project format and safe upgrade is not possible.

### 8.2 Suggested core tables (schema is evolutionary)

```text
projects, source_files, images, sections, segments, relocations,
functions, basic_blocks, edges, instructions_cache, xrefs,
symbols, types, type_members, comments, bookmarks,
analysis_artifacts, artifact_dependencies, jobs,
user_changes, migrations, workspace_layouts, settings
```

Specify primary keys, indexes, cascading behaviors, and uniqueness at M1. Avoid one SQLite row per byte. Batch writes; cap transactions to keep UI query latency bounded. Project backups and integrity checks are required before destructive schema migration.

### 8.3 Patching and edit history

Binary patching is **not** automatic or lossless by default. Require explicit edit mode, original-byte verification, preview, validation of address/file mappings, rollback, audit history and save-as output. Changing instruction bytes invalidates relevant decode/CFG/IR artifacts. `ExportPatchedBinary` must never overwrite the original by default. Repacking code-signed or checksummed artifacts may invalidate signatures; warn instead of claiming correctness.

---

## 9. Public APIs, plugins, automation, and headless workflow

### 9.1 Stable high-level API

Define thread-safe service facades with versioned models:

```text
ProjectService      open/create/save/close/snapshot/migrate
BinaryService       list images/sections/read bounded ranges/address mapping
AnalysisService     schedule/query/cancel/decode/functions/CFG/xrefs
DecompilerService  decompile/query artifact/read source map
TypeService        inspect/edit symbols, prototypes, structures
DebuggerService    launch/attach/step/memory/registers/capabilities
CommandService     validated user actions/undo/redo/audit
EventService       subscribe/replay cursor/filter
PluginService      discover/manifest/capability grants
```

Public C++ API models are explicit, documented, testable and exception-safe. Internal data structures can evolve, but persistent schemas and plugin ABIs have compatibility rules.

### 9.2 CLI command plan

The executable must be genuinely useful without a GUI or GPU. Proposed stable syntax after M0 review:

```bash
donkey-cli info ./fixture.bin --json
donkey-cli analyze ./fixture.bin --project ./fixture.donkey --arch auto
donkey-cli functions ./fixture.donkey --json
donkey-cli xrefs ./fixture.donkey --address 0x401000 --json
donkey-cli decompile ./fixture.donkey --function 0x401000 --format c
donkey-cli project verify ./fixture.donkey
```

These commands are **planned contracts**, not presently implemented tools. Machine mode stdout contains only requested output; diagnostics use stderr, exit codes are stable, and JSON fields have explicit versions. Support `--timeout`, `--max-memory`, `--threads`, `--no-network`, `--no-plugins`, and `--read-only` where applicable. No terminal escape noise in JSON mode. Network access opt-in only (e.g., symbol retrieval).

### 9.3 Plugin architecture

- **Trusted native plugins:** versioned C ABI with opaque handles, lifecycle hooks, capability negotiation, size/version headers, validated pointers and explicit ownership rules. A `.so/.dll/.dylib` loaded into the process is **not** sandboxed; label it trusted.
- **Untrusted/isolated plugins:** separate process with a versioned protocol, minimal grants, time/memory budgets and crash recovery. No raw application pointers or unrestricted database access.
- Extension points: loaders, decoders/semantics, analysis passes, renderers, format exporters, symbol providers, commands, views and debugger adapters.
- Permission model: file read, project read/write, network, debugging, patching, subprocess, and UI extensions independently granted as relevant.
- Python/MCP adapters are optional **external integrations**, not a Python or web implementation dependency for Donkey. Any agent-assisted mode is explicit opt-in, never required for normal analysis, and does not exfiltrate binaries by default.

Plugin ABI tests include invalid versions, missing symbols, permissions, cancellation, crash, slow response, multithreaded calls, unloading and backwards compatibility.

---

## 10. Security, privacy, legal, and ethical engineering

Donkey is designed for authorized analysis, education, interoperability, malware defense, incident response, and legitimate debugging. Users are responsible for obtaining appropriate rights and permissions. Product design must not silently weaken OS protections or encourage unauthorized access.

Security baseline:

1. **Never execute a file upon import.** Static analysis, preview, symbol extraction and graph generation only read data.
2. Treat binaries, malformed metadata, plugins, symbol servers, project files, archive members and update manifests as hostile.
3. Bound every parse path; fuzz parsers, expression evaluators, demanglers, decoders, decompression and plugin parsers.
4. Sandbox dangerous ingestion in an external worker as protection is implemented; document residual risks and unsupported sandbox hosts.
5. Restrict network by default. Ask before fetching external symbols; redact or avoid sending sensitive binary names/hashes unless explicit.
6. No telemetry or remote access unless explicitly enabled. Logs remain local, have retention settings, and avoid leaking target content by default.
7. Sign/notarize release artifacts when appropriate and publish checksums/provenance; never use a hidden updater.
8. Verify provenance of fixtures, fonts, icons, test binaries and dependencies; redistribute only with rights.
9. Do not copy or reverse engineer commercial competitor source/assets to implement Donkey. Study documented formats, public research, and permissively licensed code under their terms.
10. Security bugs, parser crashes, project corruption, sandbox escapes, or silent memory modifications block stable release.

Use full legal permission boundaries for debugger attach and memory modification. No global weakening of SIP, Gatekeeper, Secure Boot, antivirus, kernel security, or Linux ptrace restrictions in installation instructions.

---

## 11. Build, test, CI, and local developer experience

### 11.1 Expected build contract after M0

The following commands must work **once M0 has implemented and checked in the corresponding presets/targets**. They are not claims about the presently empty repository.

```bash
# Linux example after prerequisites are installed:
cmake --preset dev-linux
cmake --build --preset dev-linux --parallel
ctest --preset dev-linux --output-on-failure

# Headless-only build must be supported:
cmake --preset headless-linux
cmake --build --preset headless-linux --parallel
ctest --preset headless-linux --output-on-failure

# CLI smoke verification, after CLI exists:
./build/dev-linux/apps/donkey-cli/donkey-cli --version
```

Expected names: `dev-linux`, `dev-windows`, `dev-macos`, `headless-linux`, `headless-windows`, `headless-macos`, `asan-linux`, and `release-*`, with matching configure/build/test presets when applicable. Do not hardcode executable output paths in external contracts until M0 standardizes them; document in a short root README. Configure defaults to no external telemetry and no hidden SDK download. Reproducibility must be achievable from a clean clone plus documented toolchain prerequisites.

### 11.2 Required CMake target families

```text
donkey_foundation
donkey_binary
donkey_decode
donkey_analysis
donkey_ir
donkey_decomp
donkey_project
donkey_scheduler
donkey_debug
donkey_plugin
donkey_ui_components
donkey_ui_workspace
donkey_app
donkey_cli
```

Targets must declare public/private dependencies correctly. No `file(GLOB_RECURSE ...)` for source discovery where changes become silently untracked; no global include directories or linker flags that erase module boundaries. Vendor warning settings are separate from project warning policy.

### 11.3 Test pyramid

| Suite | Coverage intent | Gate |
|---|---|---|
| Unit | Checked readers, addresses, decoders, CFG, IR, storage commands, UI component models | Every PR on supported CI hosts |
| Property | Parse invariants, address round trips, CFG graph invariants, serialization stability | Every relevant PR |
| Golden | Small redacted redistributable fixtures, ABI cases, disasm/IR/pseudocode output | Every relevant PR; review expected-output changes |
| Integration | Import -> analyze -> save -> reopen -> query/decompile | Every PR after M2 |
| E2E UI | Launch, open fixture, navigate, dock, search, keyboard, close | Daily/PR where stable automation available |
| Fuzz | ELF/PE/Mach-O/raw, symbols, demangling, decoder adapters, project load, plugin RPC | Nightly continuous corpus jobs; blockers triaged |
| Sanitizers | ASan/UBSan; TSan where supported and practical | Nightly + targeted PRs |
| Performance | Latency, analysis throughput, memory, graph/scroll responsiveness, DB reopen | Baseline recorded and checked for material regressions |
| Security | Resource limits, malformed input, permissions, sandbox escape assumptions | Every change to trust boundaries |
| Packaging | Clean install/uninstall, relocatability, portable mode, license notices | Each release candidate/platform |

**No flaky-test dismissal.** Quarantine with an issue, owner, reproduction strategy and deadline; no permanent silent skips. Never mark `pass` unless the relevant command actually ran and exited successfully. Tests may use compact C++ fixture programs compiled in CI, with fixed compiler/version metadata where binary determinism matters.

### 11.4 Cross-platform CI matrix (staged)

At M0: `Linux x86-64 Debug/Release`, `Windows x86-64 Debug/Release`, `macOS arm64 Debug/Release`, plus headless builds. Expand toward `Linux AArch64`, `Windows ARM64`, `macOS x86-64` when workers/hardware exist. Unsupported combinations must be labelled `Not tested`, not silently `Supported`.

Required PR checks: configure, build, unit tests, integration tests as present, formatting, selected static analysis, dependency/notice check and changed-API compatibility review. Nightlies add fuzz, sanitizer, UI and performance checks. Release candidates require native manual smoke testing on each claimed host configuration and clean virtual machines when safe/relevant. A VM without GPU acceleration does not prove SDL_GPU compatibility on a physical machine.

### 11.5 Test fixture provenance

Each binary fixture records:

```yaml
id: pe_x64_calls_o2_001
format: PE
architecture: x86_64
compiler: clang-cl
compiler_version: pinned-in-ci
optimization: O2
source_license: MIT
source_path: tests/fixtures/source/calls.cpp
expected:
  imports: ["example-only"]
  functions_min: 2
  entrypoint_valid: true
  decompiler_status: partial-or-better
sha256: generated-and-verified-by-build
```

The manifest is an **example schema**, not a real fixture. Fixture binaries are kept small, redistributable, and verified by hash. Include corrupted/truncated fixtures and explicitly expected failures. Golden results describe observable invariants rather than unreliable guesses about original variable names.

---

## 12. Quantitative acceptance and performance contract

### 12.1 Universal correctness gates

Every finished feature MUST pass:

- Correctness tests for valid, malformed, truncated and boundary inputs.
- Repeated open/close/cancel cycles without crashes or resource leaks.
- Save/reopen where state is persistent; clear invalidation of caches after edits.
- Headless accessibility when the feature is core logic.
- Windows/Linux/macOS builds for any feature advertised as cross-platform; exceptions documented per host/ISA.
- Documentation of supported and unsupported cases, evidence links and reproduction commands.
- A real test assertion for every claimed acceptance requirement, not merely a checkbox.

### 12.2 Performance service objectives (provisional until baselined)

Benchmark on a documented **reference machine** (suggested initial baseline: 8 logical CPU threads, 16 GiB RAM, SSD, mainstream supported GPU; record exact OS/compiler/build and dependency versions). Hard performance gates begin only after M0 harness and baseline are recorded.

| Operation | Intended threshold | Benchmark notes |
|---|---|---|
| UI launch without project | p95 <= 2 s after warm start | Hardware- and OS-specific; record cold start separately |
| Window input during analysis | p95 input-to-next-frame <= 50 ms | Measured under 8-way analysis load; no render-thread blocking |
| Virtualized 1,000,000-row synthetic disassembly | p95 frame time <= 33 ms while scrolling | Data provider stub vs real analysis measured separately |
| 100 MiB binary initial metadata view | UI interactive <= 5 s | Import/parse may continue; distinguish warm/cold cache |
| Function focus -> cached disassembly | p95 <= 100 ms | Known cached function, no DB cold read |
| Cancel analysis | stop or acknowledge cancellation <= 2 s | No data corruption; noninterruptible OS waits separately documented |
| Project save/reopen | No data loss, bounded growth | Full latency benchmark set after M2 |
| Decompiler | Per-function p50/p95 and support rate published | No arbitrary numeric speed claim without corpus and machine |

These are **engineering targets, not achieved numbers**. PRs must not manufacture measurements. Document variance, warm/cold behavior, sample sizes, and significant regressions. A slow correct parser is preferable to a fast unsafe parser; performance work cannot weaken validation.

### 12.3 Release readiness

- All release-blocking tests green on every claimed platform.
- No confirmed critical/high-severity security flaw unresolved, no known reproducible project corruption.
- Installer, portable binaries and symbol/third-party notices validated.
- Backward-compatible project import or an explicit migration supported with recovery path.
- All supported features have a real demonstrable acceptance fixture and stated capability level.
- No mandatory network access, no hidden updater, no unlicensed bundled assets.
- A user can reproduce the signed artifact build/provenance to the degree the platform toolchain permits.

---

## 13. Milestones and mandatory exit criteria

Milestones are **capability gates**, not calendar promises. A milestone is not `Done` merely because its folders or classes exist. Agents can implement later-layer groundwork in parallel only when interface contracts are frozen; never mark downstream acceptance complete early.

### M0 — Foundational repository, build, design contracts

**Deliver:** compilable C++20 monorepo, `donkey-cli --version`, empty SDL3+Dear ImGui shell, project conventions, licenses/notice inventory, CI and test runner.

**Acceptance (all):**

- Clean clone configures/builds/tests on Linux x86-64, Windows x86-64 and macOS arm64 (or records explicit infrastructure blocker and labels support unverified).
- Headless mode builds and runs on each validated host without SDL/UI dependencies; dependency-graph test rejects forbidden links.
- Shell opens/closes; SDL_GPU backend initializes and renders a dockspace on all claimed hosts; fallback/unsupported GPU error explains itself.
- A basic shared button/search/table component is visibly used in a test screen; scaling and keyboard input smoke tests exist.
- One runnable GoogleTest, one CTest integration invocation, clang-format check, CI workflows, pinned dependency manifests and license notices exist.
- No warning suppression blankets project sources. All new source targets are in CMake and tested in both Debug and Release.

### M1 — UI foundation and safe binary import

**Deliver:** common UI components, workspace shell, binary access services and basic ELF/PE/Mach-O/raw import with safe metadata.

**Acceptance:**

- Open at least one tiny valid ELF, PE and Mach-O fixture on each host irrespective of originating platform; display format, architecture, mapped segments, entry point and deterministic hash.
- Truncated/overlapping/overflowed headers return deterministic errors without crash, OOM, read beyond buffer or infinite loop.
- Binary offsets and virtual addresses round-trip on validated mapped segments; overflow is rejected.
- Dock layouts, keyboard shortcuts, high-DPI resizing, theme tokens and per-panel selection work on tested hosts.
- Save/reopen a project with image metadata and user annotation exactly preserved.
- UI responsiveness and thread separation tested with intentionally slow mock import.

### M2 — Disassembly navigation vertical slice

**Deliver:** Capstone-backed x86-64 and AArch64 decode, function seeds, disassembly, hex viewer, symbols, strings, xrefs, `donkey-cli info` and `analyze`.

**Acceptance:**

- Deterministic disassembly for ELF x86-64, PE x86-64 and Mach-O AArch64 golden fixtures; lengths/targets agree with independently verified reference facts for the tested subset.
- Decode invalid/truncated instruction safely and advance or stop by documented policy; no hang.
- Navigation works among bytes, addresses, functions, xrefs, imports and strings; selection correspondence validated.
- 1,000,000-row synthetic virtualization test avoids per-row persistent ImGui objects and meets baselined UI threshold.
- Headless CLI exports versioned deterministic JSON; machine output has no UI noise.
- Database reopen gives the same functions/xrefs/comments as before closure.

### M3 — Robust analysis graph and project model

**Deliver:** CFG, call graph, more reliable function discovery, relocation handling, symbol namespaces/types foundation, reversible edits and incremental job scheduler.

**Acceptance:**

- CFG block edges validated against known branching fixtures, including conditional/unconditional, call/ret, tail-call and a bounded indirect case.
- Incorrect or uncertain edges are represented as partial/unknown, never silently resolved to fabricated addresses.
- Rename, comment, bookmark, function boundary edit survive save/reopen and undo/redo; dependent caches invalidate.
- CFG viewer supports zoom/pan/layout/search, navigating graph <-> assembly; handles 10k-node synthetic graph without render-thread hang.
- Cancellation during queued/running analysis leaves a consistent committed revision; repeated cancel/restart works.
- Scheduler honors high-priority visible-function requests and bounded worker limits; concurrency tests pass.

### M4 — Semantic lifting, IR verifier, and isolation

**Deliver:** low-level bit-precise IR, verifier, x86-64 lifter D0, reader worker isolation, typed diagnostics and code/data provenance.

**Acceptance:**

- Lifter agrees with independent specified arithmetic, flags, shifts, branches and memory cases for a documented instruction subset.
- SSA/IR validation detects type-width mismatch, invalid dominator use, bogus block targets and non-well-formed control flow.
- Unsupported instructions preserve explicit opaque effects/diagnostics; no silent dropping.
- Malformed executable that crashes isolated parser worker leaves desktop running and project recoverable; real process isolation is demonstrated on supported hosts.
- Fuzzer for format parser and IR verification runs, has stored corpus and crash minimization instructions.

### M5 — First honest decompiler

**Deliver:** D1/D2 staged C-like pseudocode for supported x86-64 subsets, verified control-flow structuring, pseudocode workspace, symbol mapping.

**Acceptance:**

- Golden fixtures covering arithmetic, if/else, nested loops, simple calls, parameters and return values produce syntactically valid C-like text with verified structural/semantic invariants.
- `donkey-cli decompile` and GUI use one engine and produce same canonical function output.
- Every pseudocode token/range with known source location navigates to assembly; unknowns are visibly marked.
- Unsupported/mis-analyzed cases report `Partial`/`Unsupported` with actionable diagnostics, not bogus `Complete`.
- Editing symbol/type/comments yields deterministic recomputation and preserved user edits; no UI freeze.

### M6 — Debugger MVP and safe process control

**Deliver:** one host/ISA end-to-end debug adapter, process state model, basic debugger panels, permission UX.

**Acceptance:**

- Launch controlled local fixture; stop at entry/breakpoint, step, inspect registers/stack/memory, continue and detach/exit; no orphaned target process.
- Target runtime address -> module mapping -> static image mapping is verified with relocated fixture.
- Permission denied, target exit, timeout, attach failure and debug-session cancellation are all graceful.
- GUI never shows stale registers as current after resume; debugger commands never block render loop.
- Attach and memory-write privileges require explicit supported capabilities/consent; no weakening of host security.

### M7 — Cross-platform debugging and advanced symbols

**Deliver:** tested adapters for Windows/Linux/macOS, PDB/DWARF enrichment, types and call stacks on supported combinations.

**Acceptance:**

- Local debugging smoke suite passes separately on each host/ISA advertised as supported.
- Missing entitlements or system debugging permission yields an explanatory error and unaffected static-analysis workflow.
- Imported DWARF/PDB names and types are provenance-labelled; type conflicts do not destroy user edits.
- Debugger/analysis address synchronization works for ASLR and dynamic module loading fixtures.

### M8 — Decompiler breadth and quality

**Deliver:** D3 and selected D4: switch recovery, structs, arrays, pointer analysis, ABI model, common optimized code patterns; AArch64 lifter/decompiler subset.

**Acceptance:**

- Publish tested per-ISA support matrix including instruction/lifter/decompiler coverage, optimizer modes and failing classes.
- Validate integer, pointer, arrays, loop variants, switch and ABI fixtures from supported compilers at O0/O2/O3.
- Regression suite includes exact expected unsupported outcomes and does not game quality by hiding failures.
- Relative to M5 baseline, publish semantic correctness and coverage improvements with corpus provenance.

### M9 — Plugins, automation, patching, and extensible analysis

**Deliver:** stable v1 plugin protocol, trusted and isolated plugin examples, API usage examples, patch preview/export and rollback, CLI scripting-friendly outputs.

**Acceptance:**

- Plugin load/unload, version negotiation, capability enforcement, crash handling and external process isolation tests pass.
- Plugin cannot mutate persistent data except through validated commands granted by capabilities.
- Hex edit and instruction patch fixture generates correct output bytes in save-as file; original stays unchanged; failed patch leaves no partial output.
- CLI automation reproduces GUI query results; no mandatory Python/web/AI runtime.

### M10 — Large-binary reliability, ergonomics, and accessibility

**Deliver:** production-performance pass; huge sparse images, large symbol tables, scalable UI virtualization, consistent keyboard behavior, advanced workspace UX.

**Acceptance:**

- 100 MiB and 1 GiB synthetic/redistributable datasets run within documented memory budgets and show clear progress; test environment recorded.
- Cross-monitor DPI, hotplug, docking persistence, GPU context/device loss, Unicode/IME, keyboard-only flows validated on claimed OS versions.
- `p50/p95/p99` responsiveness reports backed by repeatable harness; no unjustified improvements claimed.
- Fuzz corpus growth and memory-leak checks show no known severe regressions.

### M11 — Public beta hardening

**Deliver:** tested installers/portable releases, migrations, notices, user docs, recovery, error reporting without telemetry, preview/beta support matrix.

**Acceptance:**

- Fresh-install and clean-uninstall tests on all advertised platforms.
- Import/project/decompile/debug smoke projects complete without data loss or stuck UI.
- Reopening old projects from all supported prior DB schema versions either migrates correctly or fails read-only with recovery instructions.
- Published SHA-256, SBOM/license notices, exact known limitations, support matrix and reproducible build instructions.
- No confirmed release-blocking parser crash, project corruption or high-severity security bug.

### M12 — v1.0 general availability

**Deliver:** stable native release with defined Tier A claims, public API compatibility window, support policy and documented limitations.

**Acceptance:**

- All M0–M11 release-blocking criteria met for every feature claimed in v1.0.
- No false feature parity claim; exact advertised capabilities reflected by passing tests and demo corpus.
- Headless CLI and GUI work offline for ordinary static analysis.
- At least 20 independent end-to-end acceptance projects (see §14) pass on appropriate host/ISA targets, with source/provenance.
- No known major accessibility blocker without explicit release note and a tracked correction plan.
- Release signed/notarized where feasible and supportable; checksums and third-party license attributions published.

---

## 14. End-to-end acceptance projects (minimum 20)

Each project is versioned, builds or supplies a permitted fixture, has a manifest, automated assertions, and a reproducible analyst walkthrough. Pass/fail is tracked separately by host/ISA/optimization. **A mock graph or static screenshot cannot pass a project.**

| ID | Scenario | Main acceptance assertions |
|---|---|---|
| A01 | ELF x86-64 hello, O0 | Valid segments, entry, main discovery, baseline assembly |
| A02 | ELF x86-64 arithmetic, O2 | Correct operand widths, control flow, partial-or-better decompilation |
| A03 | PE x86-64 imports/exports | IAT/export symbols and xrefs land at validated addresses |
| A04 | Mach-O arm64 thin binary | Sections, entrypoint, correct AArch64 instruction boundaries |
| A05 | Mach-O universal binary | Multiple architecture slices with independent identities |
| A06 | Raw firmware blob | Explicit architecture/base handling and unknown-region labeling |
| A07 | Truncated ELF/PE/Mach-O | Controlled `InvalidInput`/`Partial`, zero crash/OOB |
| A08 | Maliciously large declared section | Resource cap, no OOM, recoverable error |
| A09 | x86-64 branch-heavy CFG | Known block/edge facts, no invented indirect targets |
| A10 | Large function index | Virtualized list, search and fast scrolling |
| A11 | Symbol rename + type correction | User edits persist and invalidate affected pseudocode |
| A12 | Database migration from older schema | Backup/restore, content preserved, integrity check |
| A13 | Transaction cancellation | Consistent revisions, no ghost rows after restart |
| A14 | Two independent binaries linked by imports | Distinct image identities and cross-image references |
| A15 | IR arithmetic/flags corpus | Verified bit-vector semantics and unsupported handling |
| A16 | If/loop decompiler corpus | Structured C-like result and source-map navigation |
| A17 | Switch/jump-table corpus | Evidence-backed targets, graceful unresolved cases |
| A18 | Local debugger launch fixture | Step/breakpoint/register/stack/exit correct on validated OS |
| A19 | ASLR-enabled debugger fixture | Runtime VA translates to correct static image region |
| A20 | Plugin bad-version/crash fixture | Explicit rejection/crash isolation and core survival |
| A21 | Hex patch + export fixture | Original unchanged; patched output hash and bytes verified |
| A22 | Multimonitor workspace fixture | Dock/save/reopen and display removal recover gracefully |
| A23 | Unicode/IME/keyboard navigation | Input and accessibility basics survive focus changes |
| A24 | 1 GiB or malformed oversized file | Bounded peak memory; no unbounded allocation; deterministic diagnostics |
| A25 | Architecture capability matrix | Unsupported lifter vs supported decoder accurately represented |
| A26 | Offline headless import/report | No GPU, UI, Python, account, telemetry or network required |

A01–A26 are a **planned suite**, not present binaries or completed tests. Build an initial smaller subset early, then grow it milestone by milestone. A given platform may mark a legitimately inapplicable debugger test `N/A` with justification; never convert it into a pass.

---

## 15. Multi-agent development operating system

The repository is deliberately designed for independent human/AI agents working concurrently. Throughput does not justify races, duplicate implementations, or integration debt. All agents follow the same contracts.

### 15.1 Agent roles and responsibilities

| Role | Ownership | Must not independently change |
|---|---|---|
| **Coordinator/integrator** | Milestone plan, API approvals, integration, truth updates, release gates | Fake test evidence or merge unreviewed conflicting API changes |
| Foundation agent | IDs, checked readers, errors, logging, resource budgets | UI, parser heuristics |
| Build/CI agent | Toolchain, dependencies, presets, CI, packaging | Semantic core APIs without owner review |
| UI foundation agent | SDL3/SDL_GPU shell, design tokens, shared widgets | Parsers, SQL, decoder semantics |
| Binary formats agents | ELF / PE / Mach-O / raw under mutually exclusive file ownership | Unreviewed common reader changes |
| Decode/ISA agent | Decoder adapters, capability registry, golden instruction tests | IR semantic contracts without IR owner review |
| Analysis agent | Functions, CFG, xrefs, scheduler integration | Binary file parsing internals |
| Storage agent | Schema, migrations, transactions, provenance, snapshots | Direct UI changes or hidden global state |
| IR/decompiler agent | Typed IR, lifter, SSA and transformations | UI render loop or debugger target state |
| Debugger agents | Common adapter then OS-specific backend per host | Silent privileged operations |
| Plugin/API agent | Public C ABI, process IPC, sandbox capability model | Leaking mutable core pointers |
| Verification/red-team agent | Differential tests, fuzzers, perf benchmark and security assumptions | Moving expected outputs merely to make tests green |

An agent may touch another ownership area only after obtaining an integration contract and recording the reason. The **coordinator alone** resolves conflicts in public APIs, dependency upgrades, schema migrations, and mainline integrations. In a single-repo workflow, use worktrees and topic branches, **not permanent branches for components**.

### 15.2 Suggested worktree naming

```bash
# Start from updated main and a claimed, non-overlapping issue:
git fetch origin
git worktree add ../donkey-agent-elf -b agent/elf/M1-bounded-loader origin/main
# Work and test only the assigned module and published API contracts.
# Open a focused PR back to main. Delete the branch/worktree once merged.
```

Do not delete a branch/worktree with unmerged contributions, untracked test evidence, or unresolved integration review. Do not force-push to `main`. A git branch represents a **change**, not a product subsystem. The canonical product always builds from `main`.

### 15.3 Dependency-aware work scheduling

```mermaid
flowchart LR
    A[M0 core contracts + build] --> B[M1 binary reader API]
    A --> C[M0 UI platform shell]
    A --> D[M0 database service contract]
    B --> E[ELF/PE/Mach-O independent loaders]
    B --> F[Decoder adapters]
    E --> G[Image metadata integration]
    F --> H[CFG/functions/xrefs]
    G --> H
    D --> H
    F --> I[IR + lifter]
    H --> I
    I --> J[Decompiler]
    C --> K[UI widgets/virtualized views]
    H --> L[Disassembly/graph panels]
    K --> L
    D --> M[Project persistence/undo]
    H --> M
    A --> N[Debug adapter contract]
    N --> O[OS-specific debugger adapters]
```

**Concurrency rule:** Start with 4–8 genuinely independent agents while contracts are fluid. Increasing to ~15–20 agents is permitted only after a coordinator confirms sufficiently isolated ownership, pinned interfaces, available CI capacity, and integration throughput. Do not equate agent count with progress. Make tasks small enough for 1–3 reviewable PRs, with defined inputs, outputs, tests and ownership. Never assign two agents the same core files or database migration version simultaneously.

### 15.4 Frozen interfaces and change control

Before launching implementation in parallel, the coordinator publishes:

1. `Address`, `ImageId`, `Result`, `Diagnostic`, `CancellationToken`, `ResourceBudget` contracts.
2. BinaryImage/section/mapping APIs and error semantics.
3. Project snapshot/events/command APIs.
4. Decoder output and graph model.
5. Thread ownership and dispatch rules.
6. CMake target names and dependency graph.

Agents must compile against these **real checked-in headers**. Do not invent temporary duplicate headers, fake implementations or `TODO` stubs that masquerade as real features. API changes require a focused proposal: caller impact, migration, tests, and coordinator approval. Schema changes require a numbered migration allocated by the storage owner.

### 15.5 Universal agent execution protocol

Every agent MUST:

1. Read this file and current `main`; inspect actual code rather than trusting a prior summary.
2. State assigned issue/milestone, owned paths, dependent APIs, expected acceptance tests, and stop conditions.
3. Search for existing implementations before adding files or new libraries.
4. Write or update failing tests **before or alongside** the implementation; tests must exercise behavior and error paths.
5. Make minimal, modular changes; prefer a vertical slice with real data over scaffolding for an entire future subsystem.
6. Run formatter, relevant unit tests and integration tests; run the broad matrix where accessible.
7. State exact commands, test results, platform, compiler/build mode, fixture hashes and unresolved blockers in the PR.
8. Add only dependencies that pass licensing/size/security review; pin versions and include notices.
9. Mark incomplete paths explicitly, using `Unsupported`/`Partial` return values, not fictitious success.
10. Update the appropriate milestone/truth cells in this file only for **evidenced** completed work.
11. Open a focused PR and wait for integration. Agents MUST NOT self-merge conflicting public API, schema, or release changes.
12. On merge, delete stale branches/worktrees and ensure `main` remains buildable.

**Forbidden shortcuts:** hardcoded expected output keyed to fixture filename; tests that only assert non-null pointers; catching all exceptions and returning success; disabling failing tests; ignoring sanitizer reports; vendor code without provenance; source code copied from proprietary targets; blanket `NOLINT`; unbounded recursion/allocations; direct SQLite writes from the UI; modifying compiler flags to hide UB; stub pseudocode presented as complete; invented performance numbers or pretend release parity.

### 15.6 PR contract (copy this template into the PR body)

```text
Title: [M#][module] concise behavior change
Scope/owner: <paths and module>
User-visible behavior: <exact difference>
API/schema changes: <none or explicit versioned changes>
Dependencies and licenses: <none or verified list>
Acceptance criteria: <checkbox + test names>
Build/tests: <exact commands and outputs, OS, compiler, config>
Fixtures: <IDs and hashes where relevant>
Safety/negative tests: <malformed, limits, cancellation, permissions>
Performance: <measured data or not measured>
Known limitations: <specific unsupported conditions>
AGENTS.md truth updated: <section and evidence>
Integration risk/rollback: <concrete plan>
```

### 15.7 No silent takeover / task ownership

The coordinator tracks `Issue ID -> owner -> paths -> dependencies -> state -> PR -> review/test evidence`. The issue tracker (e.g., GitHub Issues) holds transient assignments; this `AGENTS.md` holds architecture and milestone truth. If an agent stalls, do not have another agent rewrite its files without reassigning ownership and rebasing against current main. Avoid a giant coordinator branch containing unfinished changes from many agents.

---

## 16. First-wave atomic implementation backlog

All items are **not started** at design authoring. Work from topological order; M0 contracts before parallel feature work.

| Task | Deliverable | Dependencies | Test/acceptance |
|---|---|---|---|
| T000 | Monorepo skeleton, CMake presets, test runner | None | Configure/build/CTest on available CI |
| T001 | Dependency lock + license inventory | T000 | NOTICE verification rejects unknown dep |
| T002 | `foundation` Result/Diagnostic/IDs | T000 | Unit tests incl. overflow/errors |
| T003 | Checked binary reader + address mappings | T002 | Property tests: bounds/VA-offset round trips |
| T004 | UI platform shell using SDL3/SDL_GPU | T000,T001 | Native window/docking/GPU error smoke |
| T005 | Theme tokens, shared input/button/table | T004 | UI behavioral + screenshot smoke |
| T006 | Core event bus, scheduler/cancellation | T002 | Deterministic cancellation/race tests |
| T007 | SQLite project schema v1 + migration harness | T002 | Transaction, reopen, integrity test |
| T008 | ELF reader | T003 | ELF32/64/endian and malformed fixtures |
| T009 | PE/COFF reader | T003 | PE32/PE32+/imports + bad offsets |
| T010 | Mach-O thin/fat reader | T003 | Two slices + bounds/bad headers |
| T011 | Raw image metadata/import service | T003 | Explicit ISA/base requirement + project hash |
| T012 | Binary service + project import flow | T007,T008–T011 | CLI inspect + save/reopen |
| T013 | Decoder registry + Capstone adapter | T002,T003,T001 | x86-64/AArch64 instruction golden tests |
| T014 | UI virtual list + large text selection | T005 | 1M synthetic rows, keyboard navigation |
| T015 | Disassembly / hex view backed by real API | T012,T013,T014 | Known file browsing + address synchronization |
| T016 | Function seed/CFG/xref service | T012,T013,T006 | Known branches and negative edges |
| T017 | Persisted analysis artifacts/invalidation | T007,T016 | Cancel, edit, reopen, cache rejection |
| T018 | Headless CLI info/analyze/functions | T012,T016 | JSON schema + no UI linkage |
| T019 | IR node model and verifier | T002,T013 | Well-formed/invalid IR cases |
| T020 | x86-64 D0 lifter | T019 | Small instruction semantics corpus |
| T021 | CFG/pseudocode panel framework | T005,T016 | Navigation and honest unsupported state |
| T022 | Debug state machine/API and fake adapter | T002,T006 | Transition & async error tests |
| T023 | Fuzz harness for reader/loaders | T003,T008–T011 | Instrumented fuzz smoke in CI |
| T024 | Build provenance + release artifact checks | T001,T000 | SBOM/notices/checksums match artifact |

**First deliverable to merge:** T000 + T001 + T002 + T004 as small verified PRs, followed by T003/T005/T006/T007 in independent worktrees. Avoid assigning full decompiler or debugger implementations before core IDs, results, addresses, and scheduler contracts are stable.

---

## 17. Verification rubric, truth table, and progress reporting

### 17.1 Truth statuses

Only these statuses are permitted:

- `NOT_STARTED`: no accepted implementation.
- `IN_PROGRESS`: implementation exists or PR open; not all acceptance criteria pass.
- `BLOCKED`: external dependency, missing permission/hardware, or prerequisite unresolved; record cause.
- `VERIFIED`: all declared criteria passed with evidence on the declared platform matrix.
- `REGRESSED`: previously verified behavior now fails; highest-priority repair.
- `N/A`: test legitimately not applicable; record rationale, never count as pass.

No freehand `100%`, `production ready`, or `feature parity` without a test-grounded scope. Subsystem score is **not** the average of impressions. The authoritative metric is `passed required criteria / applicable required criteria`, together with the coverage matrix and critical blockers; unimplemented criteria count as failures, not N/A.

### 17.2 Current truth at authoring (2026-10-13, updated 2026-10-31)

**Donkey implements milestones M0-M11 for the features and platforms it claims; v1.0 claims are scoped below.** "CI" means `.github/workflows/ci.yml` (headless: Ubuntu 24.04 x86-64 and arm64, macOS 15 arm64, Windows Server 2022 x64; desktop under Xvfb) and `package.yml` (Release builds with the UI tests on Linux x86-64/arm64, macOS arm64, Windows x64/arm64, then install/run/uninstall checks). Not claimed for v1.0: native debugging on macOS (beyond the partial G14-T3 backend) and on Windows on Arm beyond the partial G14-T4 backend (Win32 debug API, ARM64 `CONTEXT`; the `package.yml` windows arm64 job on windows-11-arm builds and runs the `NativeDebug` suite, evidence pending that run); PDB and .dSYM beyond the scope stated in the M7 row; floating-point and SIMD decompilation beyond the forms stated in the M8 row; cross-image import resolution; screen readers; signed/notarised packages (needs the owner's certificates). G05-T4 adds desktop type-store add/edit/remove for User types with located parse-error refusal, removal reference checks (	ype.in_use/	ype.applied), non-user restriction (	ype.not_user), undo/redo and save_project() persistence via Project::replace_types (Session.TypeStore*, ui.script_types_edit). One post-v1.0 capability is partial and scoped: binary diffing (G28-T1) — `donkey-cli diff <old> <new> [--json]` matches the functions of two images by masked byte hash, instruction fingerprint and call-graph/CFG structure, reporting identical/matched/changed/ambiguous/added/removed with ambiguity terminal and import stubs excluded; carrying names, comments and types into a project (G28-T2) — `donkey-cli project carry <db> <old-image-id> <new-image-id> [--apply] [--json]` moves renames, comments, bookmarks, local names and type applications from the old image to the new one in the same project (dry run by default, one transaction on apply with rollback on failure, existing work on the new image never overwritten, function/code/data annotations never carried, interior addresses, local names and DataSlot applications only for identical pairs, provenance in the JSON review report with no schema change) — is also partial and scoped; a desktop diff view (G28-T3) is not claimed. Library function identification (G09-T1/T2/T3) is also partial and scoped: `donkey-cli sig make` generates `donkey.signatures.v1` sets from x86-64/AArch64 ELF objects and shared objects, x86-64 PE COFF objects, and static archives (import stubs reported, not signed); `donkey-cli sig match <binary> <sigfile> [--json]` matches a set (16 MiB JSON cap, start mode over analyzed function starts and 16-byte executable boundaries, architecture mismatch refused before analysis, ambiguity names nothing) with one shipped set, musl 1.2.4 (34 named, 28 ambiguous aliases, 5 unmatched, 0 wrong on the static fixture; G09-T3's 90 % named bar remains an open owner decision), while `--project` user-name filtering in the CLI and desktop UI integration are not implemented. Open annotation interchange (#257) — `donkey-cli project export-annotations` / `import-annotations` for canonical `donkey.annotations.v1` JSON (dry-run by default, one write transaction on `--apply`, SHA-256 mismatch refusal, conflict-safe merge, zero schema change; `Interchange.*`, `cli.project_annotations_roundtrip`), plus library-only 3-way bundle merge (`merge_annotation_bundles`), SARIF 2.1.0 export/import (`Sarif.*`, `fuzz_sarif`), and a bounded Ghidra Program XML subset (`GhidraXml.*`, `fuzz_ghidra_xml`; parsed Ghidra bundles use a different schema without image SHA-256 and cannot be passed directly to `import_annotations`); CLI/desktop wiring for SARIF and Ghidra XML, desktop Import/Export actions, staged byte patches and `fuzz_annotations_json` remain unimplemented under #257. External debugger symbol export (#280) provides deterministic little-endian ELF64 (`export_elf64_symbols`) and ELF32 (`export_elf32_symbols`, explicit `options`) `ET_REL` objects (`SymbolExport.*`) plus CLI `project export-symbols` dispatching ELF32/ELF64 by image architecture while refusing big-endian or unverified bi-endian targets (`cli.project_export_symbols`); big-endian ELF, PDB/WinDbg export and live debugger stack-trace verification remain open.
| Milestone | State | Evidence | Not claimed / next |
|---|---|---|---|
| M0 Foundation | VERIFIED | CMake presets per OS, GoogleTest + CTest, clang-format check and pinned dependencies (FetchContent with revisions/hashes; SBOM `donkey.spdx.json`, test `sbom.valid`). The headless core builds without SDL/ImGui on every CI host; `deps.core_has_no_ui_links` proves no core target reaches SDL, ImGui, a graphics API or `donkey_ui`, and `deps.checker_rejects_ui_link` proves the check works. The shell opens a dockspace on SDL_GPU or falls back to SDL_Renderer with a message; the shared components are on a test screen driven by keyboard and scale tests (`ui.script_gallery_keyboard`, `ui.script_display_dpi_device`). Debug and Release built in CI. | — |
| M1 Import/UI | VERIFIED | ELF/PE/Mach-O/fat/raw fixtures on every host; truncation and mutation sweeps; offset/VA round trips; project save/reopen; dock layouts persist (`ui.script_layout_save`/`_restore`); keyboard shortcuts, DPI changes and theme tokens (`ui.script_keyboard_ime`, `ui.script_display_dpi_device`); render thread never waits on a deliberately slow import (`Session.SlowImportNeverBlocksTheCallerAndCancelsCleanly`: 120 simulated frames < 25 ms, cancel < 2 s). G30-T2 (post-v1.0 scope): one image opens out of a dyld shared cache by `--dyld-image` path or `#index` selector over the mapped cache, its segments validated against the cache mappings (`DyldCache.*`, `cli.dyld_list`, `cli.dyld_image_info`, on the synthetic fixture in `tests/fixtures/dyld_cache/`; subcache siblings are listed, not opened, slide info is reported not applied, and no real cache has been tested). G30-T3 (post-v1.0 scope): a raw firmware image places by a user memory map (`--memory-map`/`--fwmap`, line-numbered `fwmap.` errors) with an opt-in validated Cortex-M vector table seeding the entry from the reset handler, and peripheral names come from a user-supplied CMSIS-SVD subset (`--svd`, labels only, no bundled vendor file), tested on the hand-written synthetic fixture in `tests/fixtures/firmware/` (`FirmwareMap.*`, `VectorTable.*`, `Svd.*`, `Firmware.*`, `cli.firmware_*`, `cli.svd_*`); Thumb lifting remains G13 and is not done, so the loader makes firmware loadable, validated and entry-correct without making its code decompile. Windows minidump (`MDMP`) thread context decoding covers x86-64 (including `eflags`), ARM64 and x86 registers (`MinidumpReader.*`, synthetic fixtures only; architectures beyond those three stay partial without registers and no Windows-written dump has been checked). | —. `symserver.h` builds symbol-server (SymSrv) and debuginfod URLs and cache paths from a PDB or build identifier. It is library code only and performs no network I/O: nothing downloads a file. |
| M2 Disassembly | VERIFIED | Capstone 5.0.9 x86/x86-64/AArch64 with golden facts per format; invalid bytes stop with a diagnostic; navigation (G go to, history, xrefs, Functions → disassembly scroll); 1,000,000-row virtualised table: <= 200 rows submitted per frame, ImGui state growth <= 16 entries, p95 frame 1.5 ms here (`ui.script_virtualization`); versioned JSON from every CLI command; reopened databases give the same functions and comments; user-defined data, array, UTF-8/UTF-16 string and undefined ranges render inline in Disassembly in address order with a bounded 16-byte hex preview, shared badges, synchronized selection and undo removal (G12-T2, `ui.script_data_inline`, `ui.script_utf16`; Linux/macOS UI legs pending). | — |
| M3 Analysis graphs | VERIFIED | CFG with conditional/fallthrough/call/indirect and recovered jump-table edges (x86 and AArch64 in the GCC and Clang forms, evaluated from the bounds check and table bytes; `DecompilerCorpus.JumpTableIsRecoveredWithEvidence`, `DecompilerCorpus.JumpTableFixtureAgreesWithTheCompiledCode`, `Cfg.AArch64*JumpTable*`); unresolved indirect branches stay Partial; a recovered table's bytes in executable code are data: not decoded, and no function starts inside them (`Cfg.X86JumpTableInTextIsDataNotCode`, `Cfg.AArch64JumpTableInTextIsDataNotCode`, G24-T5); so are the words a PC-relative read of reached code proves (`Cfg.X86RipRelativeConstantIsDataNotCode`, `Cfg.AArch64LiteralLoadIsDataNotCode`, `Cfg.AArch64AdrpRelativeConstantIsDataNotCode`, G24-T5), while a `lea` alone proves nothing (`Cfg.X86LeaTargetStaysCode`); a jump to another function's start is a tail-call edge (`Cfg.JumpToAnotherFunctionIsATailCall`); indirect call sites carry a joined target record (`IndirectCallTargets` in `ControlFlowGraph::indirect_calls`, x86/x86-64: a full-width register constant, register copy, read-only RIP-relative load, `cmovcc` unioning both arms, or a bounded table with displacement 0 in a non-writable section; AArch64: a `blr` through a bounded `ldr`/`ldrsw` table (`Cfg.AArch64IndirectCallThroughABoundedTableGetsItsTargets`, `Cfg.AArch64IndirectCallWithoutABoundGetsNoTargets`, `Cfg.AArch64IndirectCallIndexWiderThanTheComparedRegisterGetsNoTargets`), joined over the paths from the function's entry; only a complete record resolves Call edges to function starts, an incomplete one is a lower bound with no edges and every owner estimated; writable PT_GNU_RELRO file bytes are pre-relocation values and prove nothing; `Cfg.X86IndirectCallThroughABoundedTableGetsItsTargets`, `Cfg.X86IndirectCallThroughCmov*`, `Cfg.AWritableTableIsNotReadEvenWhenRelro`, `docs/SUPPORT_MATRIX.md`); import stubs are named by their import (`abort@plt`: ELF `.plt`, `.plt.sec` on x86-64 and AArch64, `.plt.got` on x86-64, PE IAT slots and MinGW `jmp *slot` thunks) and printed by the import's name in pseudocode, and one-jump functions are thunks, named `j_<target>` when the thunk has only a synthetic name and its chain of one-jump forwards (at most 8 links, without a cycle) reaches a function with a name (otherwise it keeps its name); function starts in gaps of x86 and x86-64 `.text` for ELF and PE images with no table or symbol naming them (`Function::from_gap`, a heuristic: after a return, trap or padding, opening with `endbr64`, `push` or `sub rsp`, outside every unwind range, no jump target; measured on R1 in `docs/IDA_GAP_LEDGER.md` G24-T2; `GapStarts.*`; a computed-goto interpreter gets handler blocks wrongly marked when no unwind table exists); a direct jump out of its function into code no function starts at seeds that target as a function when it is laid out like a start, is entered only by direct jumps and lies outside the rest of the function's span and runs on a frame of its own (x86 and x86-64: no pop above its entry, `rsp` written only by a constant add or sub, return at zero; G24-T2) (`Function::from_tail_call` with the jump site, G24-T2; capped at 1,024 starts with a diagnostic; x86, x86-64 and AArch64); a call to a no-return import bound to its runtime (or to a function propagated from one; for a shared library, bound in the scope of the program that loads it, named with `--program`; without it, a library's bindings are Unknown and none of its imports is marked no-return) ends its path, with no fall-through edge and no `return` printed after it (G24-T3: `Cfg.NoReturnCallEndsTheBlock`, `Analysis.PropagationUsesOnlyProvenMarks`, `Ir.NoReturnCallHasNoSuccessorAndNoReturnStatement`, `cli.decompile_prints_no_return_call_without_return`) (G24-T4: `Analysis.*Stub*`, `Analysis.*Thunk*`, `cli.functions_lists_import_stubs_by_name`, `cli.decompile_prints_import_calls_by_name`); Go pclntab starts and names for ELF and Mach-O images (G25-T1, Partial: the 1.2/1.16/1.18/1.20 layouts, build information in the inline and pointer forms from the named sections with dependency lines not surfaced, no PE table location; `GoPcLnTab.*`, `GoBuildInfo.*`, `Analysis.Go*`, `cli.functions_go_json`, `cli.info_go_buildinfo*`); call graph (`CallGraph.*`, `cli.callgraph_json`); rename/comment/bookmark/function-boundary edits survive save/reopen and undo/redo and re-run analysis (`Session.FunctionBoundaryEditsReanalyseUndoAndPersist`, schema v4); local names of parameters and frame slots (schema v7, `local_names`) survive save/reopen and undo/redo and are renamed in the Decompiler with F2 (`Session.LocalNamesSaveAndReopenWithTheProject`, `ui.script_rename`); local types for the same locals (schema v10, `local_types`: declaration templates resolved from a type-store name or a parser-checked snippet, print-only in the signature and declaration lines, set from the CLI, RPC, the Types panel (by type id) and the desktop palette and undoable, `cli.local_types`, `Session.LocalTypesSaveAndReopenWithTheProject`, `ui.script_localtype`, `ui.script_types`; register locals and the definition address in the key are not done); 10,005-node layout in 26 ms with search; cancellation and restart (`Session.*Cancel*`); JobScheduler priorities and worker bound (`JobScheduler.*`) drive the decompiler (visible function first, callees prefetched). Rust symbols demangle, Partial, in the legacy and v0 schemes; a versioned v0 name is refused, and no Rust-specific lifting or type metadata (G25-T2: `demangle_rust`, tried before Itanium in `readable_name` and the CLI `demangled_name` so a legacy `_ZN` name no longer takes the Itanium path; 218 of 218 recorded `rustfilt` pairs match, `RustDemangle.*`, `cli.info_demangles_rust_exports`, `cli.info_demangles_rust_legacy_exports`). Swift symbols demangle in a subset of the `$s`/`$S` scheme (G25-T4: `demangle_swift`, tried after Rust, Itanium and MSVC in both display paths; 50 of 50 docs-derived corpus pairs match — 18 transcribed from swiftlang/swift's `manglings.txt` and 32 constructed from the ABI Mangling document, with no local `swift demangle` verification because the generating host has no Swift toolchain — `SwiftDemangle.*`, `cli.info_demangles_swift_exports`). Objective-C metadata in Mach-O images (G25-T3: `read_objc_of_image` walks the class list to each `class_ro_t` and its metaclass, reads instance and class method lists in absolute and relative forms, the category list (a `category_t`'s class resolved against the class list; an orphan category skipped and counted) and the selref slots, and analysis seeds each executable `imp` as `-[Class selector]`/`-[Class(Category)selector]`/`+[Class selector]` below symbol names, `Function::from_objc`, `AnalysisResult::selector_refs`, `Objc.*`, `cli.functions_objc_json`, `cli.xrefs_objc_selref_json`; checked on synthetic hand-built fixtures with no `llvm-objdump` verification because the generating host has none; chained-fixup and MH_OBJECT images are refused whole). A direct call to a function named `objc_msgSend` whose selector register (`rsi`/`x1`) provably holds a selref slot's contents in the same block gets a data xref to that slot (`Analysis.ObjcMsgSendCallsGetSelectorXrefs`, `cli.xrefs_objc_msgsend_json`), with no receiver-to-method association. | Jump tables in other shapes (left unresolved); literal pools beyond the reads of one reached block (x86-32, other architectures, an address carried across blocks or calls, a pointer loaded from memory); functions with a cold block below their entry (rejected by the verifier) |
| M4 IR/isolation | VERIFIED | Typed IR with verifier (widths, def-use, dominators, terminators); bit-vector oracle tests; unsupported instructions kept as opaque effects; isolated loader and plugin workers (POSIX; fail closed on Windows); libFuzzer targets for binaries (now including DWARF) and IR with a stored corpus. The same interpreter is the user-facing `emulate_ir` / `donkey-cli emulate` (G27-T1): one function over a copy of the image's bytes with register presets and mapped inputs, bounded steps and memory, final registers and changed bytes read back, and a diagnosed stop at anything unmodelled (`Emulation.*`, `DecompilerCorpus.EmulationMatchesTheOracle`, `cli.emulate_*`); `evaluate_ir` is reimplemented over that core with byte-identical errors. G27-T2 (partial) adds the opt-in writable image copy (stores never touch the file bytes), a bounded free-less stub heap with deterministic bump addresses, and host import hooks after the library-model and callee-IR paths (library API, plus the CLI's `--writable-image`, `--heap-size` and return-only `--import-return`); an unhooked or declined import still stops with `ir.eval_call`. G27-T3 (partial) adds the desktop Emulate panel: the selected function runs off the render thread (lifted and verified on the worker; unverified IR refused) with register presets, a step cap, the writable image copy and stub heap, and its result can be kept as a provenance comment or, for one file-backed write range, a `1:<count>` data definition through the ordinary annotation paths (`ui.script_emulate` proves the comment round-trip; the panel has no positional arguments, mapped inputs or import returns). G27-T4a (partial) adds a debugger-stop start in the library and CLI: `emulate_from_stop` captures a stopped target's registers (canonicalized through the evaluator's tables; segment/unknown registers refused by name), flag bits and a bounded stack copy, and starts the lifted IR at the stop's PC only at a statement boundary (`emulation.start_not_at_statement_boundary` / `emulation.ambiguous_start` otherwise); a non-zero ASLR delta with an absolute in-image operand is refused (`emulation.address_space`, never guess-adjusted) while register/stack code under a delta runs over runtime-based memory; `debug launch --emulate-at-stop` nests that outcome in the debug document and never resumes or writes the target (`Emulation.FromMockStop`, `Emulation.AddressSpaceRefusalAndRuntimeSpaceUnderDelta`, `cli.debug_launch_emulate_mock_json`, `NativeDebug.EmulatesFromARealStopWithoutTouchingTheTarget`). G27-T4b (partial) adds the desktop "Emulate from stop" action (Debugger panel button, Navigate menu and palette entries, stopped-only): T4a's capture verbatim on the emulation scheduler -- the controller's published snapshot registers, stack through `DebugController::read_memory` on its own thread -- showing the outcome, refused registers and runtime-space flag with core diagnostics verbatim, storing a from-stop result through the T3 paths with `from stop` provenance (`ui.script_emulate_stop` proves the not-stopped refusal everywhere and a real breakpoint stop's capture behind the native-debugger gate; the from-stop comment store is not script-proven). The bounded read-only `emulate` JSON-RPC method and `donkey_emulate` MCP tool (35 tools total: 21 read-only, 14 write-gated) expose single-function IR emulation over `donkey-cli serve` without mapped inputs, import hooks, or debugger-stop start (`test_mcp_server.py`). | Isolation on Windows; rebasing absolute operands at lift time under a non-zero delta (G27-T4 partial); mapped inputs/import hooks/debugger-stop start in RPC `emulate` |
| M5 Decompiler | VERIFIED | One engine for CLI and GUI; if/else, loops, switches, calls, parameters and returns render from verified IR only; source-line navigation (A16); Partial/Unsupported with notes. Loops: natural loops print as `while` and `do { } while`, with `break` and `continue`; a counter set just before the loop and stepped by a constant at the end of its latch prints as `for` (a register, or a memory slot at -O0); guarded `do`/`while` loops from -O2 and -O3 also print as `for` when the entry guard matches the latch test (folded into the `for`) or provably implies it on entry (guard kept outside) with no `continue` skipping the step and a provably dead-after-step constant `add`/`sub` step (G04-T3, partial; on Windows MinGW GCC 16.2 `c_*`: -O0 4→4, -O2 0→7 of 10, -O3 0→3 of 5; -O3 vectorised `while (1)` loops with `goto` scalar tails do not). Goal 8: a dominator-tree fallback structurer, bounded copies of return blocks, and node splitting of irreducible functions (a loop a split leaves with two entries is copied by the fallback when its body is small: at most 16 statements per loop, 64 per function); 985 of 1,986 sampled functions stayed labelled (49.6%). G04-T5: a goto structurer prints every valid graph that nests no deeper than 128 levels structured (a deeper one prints as labelled blocks), with `goto` only for edges no structure expresses, and every candidate is checked edge by edge against the IR; 0 of the 1,986 are labelled; 986 had gotos at W1, and 913 have gotos (13,758 in all) after W1b copies small blocks in place of gotos and prints two tests as one `&&` or `||` condition (`docs/AUDIT.md`, W1). Under the default goto-reduction rules, interior switch-case branches targeting the switch join also fold into `break;` (`GotoSwitchBreak.*`; the 1,986-function counts are unchanged until re-measured, and other goto shapes remain open). Indirect tail jumps are calls through their operand. On x86-64, calls of twenty-four C library functions bound to the C library (`strlen`, `strnlen`, `memchr`, `memrchr`, `rawmemchr`, `strchr`, `strchrnul`, `strrchr`, `strspn`, `strcspn`, `strpbrk`, `strstr`, `strcpy`, `stpcpy`, `strncpy`, `stpncpy`, `strlcpy`, `strcat`, `strncat`, `strlcat`, `memcpy`, `mempcpy`, `memmove`, `memset`) run executable models checked against the host C library or exact POSIX/GNU/BSD specification (overlapping copies/concats and non-ASCII char searches stop with `ir.eval_model`; the six added ISO C string models and eight added POSIX/GNU/BSD models are unit-tested by `LibcModels.*`, with no new corpus function or R1 re-measurement yet), and `strcmp`, `strncmp` and `memcmp` run sign-only models whose callers are Complete only where the result is tested against zero (G21-T7, `LibcModels.*`, the `c_lib_*` corpus; calls of other imports stay Partial). Library only, no CLI or desktop caller: standard import stubs for emulation (imports only; no 32-bit stack arguments), an in-memory override store (not applied or saved), stack-string recovery (ASCII and ASCII-range UTF-16LE) and decompiled-text search over supplied documents. Structuring copies bounded small-block chains and recovers joins after a returning arm (synthetic evidence only); AArch64 calls take library prototypes up to the eight argument registers, variadic ones fixed arguments only, caller Partial. | — |
| M6 Debugger MVP | VERIFIED (Linux x86-64, Linux AArch64, Windows x64) | Real ptrace/Win32 backends: launch to entry, breakpoints, step into/over/out, registers, memory read/write, pause, attach/detach, exit codes, no orphaned targets; multithreaded targets are all-stop (a breakpoint hit in a created thread stops every thread and is reported on that thread, `NativeDebug.BreakpointInACreatedThreadStopsTheProcessOnThatThread`); DebugController keeps commands off the render thread and never publishes stale registers; launch requires confirmation. | Other hosts report Unsupported |
| M7 Cross-platform debugger | VERIFIED for the claimed hosts | Same suite on Linux x86-64, Linux AArch64 and Windows x64 in CI. A refused attach explains the missing permission and leaves the adapter and static analysis usable (`NativeDebug.RefusedAttachExplainsItselfAndNothingElseBreaks`). ASLR (`NativeDebug.RelocatedExecutableTranslatesToItsStaticImage`) and a library loaded after launch (`NativeDebug.ModuleLoadedAfterLaunchMapsToItsStaticImage`: module appears, addresses map to its static image, breakpoint hits, frame named from its symbols). DWARF 2-5 names and types with provenance labels; user renames win over imported names across save/reopen (`Session.DebugInfoNamesNeverReplaceUserRenames`). The macOS backend (G14-T3, partial) is Mach task ports plus BSD ptrace in `src/debug/native_macos.cpp`. `task_for_pid` needs the `com.apple.security.cs.debugger` entitlement or root, so macos-15 CI runs the applicable subset under `sudo`: everything except `NativeDebug.BreakpointInACreatedThreadStopsTheProcessOnThatThread` (skipped: worker-thread breakpoint hits are not reported), `NativeDebug.RefusedAttachExplainsItselfAndNothingElseBreaks` (skipped as root) and `NativeDebug.AttachAndDetachLeaveTheProcessRunning` (registered on Linux only). The CLI `--break` JSON test runs in that pass; its fixture uses the default main-thread loop. The subset is not yet green on the macOS runner (some native debugger tests still fail there), so no macOS evidence is claimed yet. Debug information beyond DWARF, scoped: PDB 7.00 structures, enums, procedures and C++ class layouts without virtual bases (`PdbReader.ReadsTheFieldsOfTheCompleteStruct`, `PdbTypes.MapsCppClassLayoutsWithTheirBases`; a class with virtual bases is reported and left out); `.dSYM` bundles found by UUID (`SeparateDebug.DsymFindsTheBundleWhoseUuidMatches`, `SeparateDebug.ADsymWithAnotherUuidIsRefused`). GDB remote adapter (G14-T1, partial): RSP `Z2`-`Z4`/`z2`-`z4` hardware watchpoints (`Write`, `Read`, `ReadWrite`), validated `watch:`/`rwatch:`/`awatch:` stop replies, best-effort disarm on detach/terminate, and `can_hardware_watchpoints` enabled only after stub acceptance (`GdbRemote.Watchpoint*`; loopback mock only, live watchpoint trapping not yet run). | macOS debugging beyond the partial G14-T3 backend (worker-thread breakpoints, successful attach/detach coverage, conditional breakpoints and hardware watchpoints); Windows-on-Arm debugging beyond the partial G14-T4 backend; GDB remote `Z1` hardware breakpoints, conditional remote watchpoints/breakpoints, and live `gdbserver`/`qemu -g`/`lldb-server` watchpoint verification; FreeBSD (dropped 2026-12-07); PDB C++ classes with virtual bases |
| M8 Decompiler breadth | VERIFIED (integer subset) | Differential corpus (90 functions, compiled at -O0, -O2, -O3 and -O3 with x86-64-v2 on x86-64, and with stack protectors at -O0, -O2 and -O3; the interpreter runs the lifted IR and compares it with the compiled function; any Complete result that disagrees fails CI). Measured on `main` at 785e2c4 (Complete and verified, of 90 per level, from `tests/decompiler-corpus-report.json` summarised by `cmake/checks/corpus_summary.cmake`): GCC 13.3 x86-64 Linux 81/76/71/71 at -O0/-O2/-O3/-O3-x86-64-v2. Clang 18.1 x86-64 was last measured on the earlier 59-function corpus (58/51/51/50) and is not re-measured for this row. Under GCC 13.3, `c_mulhi_u64`, `c_mulhi_s64`, `c_udiv32`, `c_sdiv32`, `c_udiv64`, `c_sdiv64` and `c_div10` are Complete and verified at every level; `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode` asserts them for GCC 13.3 on Linux and for Clang 18.1 on x86-64. The other hosts (MinGW-w64 GCC 14 x64, GCC 13 AArch64, Apple Clang 17 arm64, llvm-mingw Clang 23 arm64) were last measured on the earlier 39-function corpus and are not re-measured for this row. A callee's integer stack arguments are passed at the call when every slot it reads is provable (G21-T3); a stack argument it cannot prove keeps the caller Partial (`Ir.ACalleeWithAGapInItsStackArgumentsStaysUnresolved`). Wrong Complete results the corpus found, now fixed: 3-operand `imul`, unmapped `js`/`jns`, AArch64 `sxtb` and extended operands. Flags (x86, and AArch64 within a block from `cmp`/`tst`/`subs`/`ands`), `cmov`/`setcc`/`csel` family, sign widening, rotates and bitfield moves, register-offset addressing, x86 jump tables, struct layouts behind pointer arguments, x86-64 double-width multiply and divide (`mul`/`imul` high halves, `div`/`idiv` with an rdx:rax dividend), and a return value written as 4 bytes on one path and 8 bytes on another, are recovered. Per-ISA matrix: `docs/SUPPORT_MATRIX.md`. Type libraries (G22-T2): `donkey-cli typelib make` generates a library from preprocessed C headers with the bounded C declaration parser (integer constant expressions, and bit-fields laid out for System V x86-64 and AAPCS64, each checked against GCC), and one library ships, musl 1.2.4 for x86-64 Linux (1,563 declarations, `TypeLibMake.ShippedMuslLibraryLoads`, `typelibs/README.md`). G22-T3: a library's prototypes are applied to a project's ELF x86-64 and PE import stubs, as project type applications noted on the stub, where the import is shown to bind to a file the library provides and the library fits the image's ABI (`TypeLib.AppliesALibraryPrototypeToAnImportedName`, `TypeLib.ALibraryDoesNotApplyToAnotherCLibrary`, `TypeLib.AppliesAWin64LibraryToPeImportThunks`). G20-T2: every function of the R1 corpus of real programs (13 builds of zlib, Lua and SQLite, x86-64 and AArch64, and their stripped copies) is decompiled and counted, not executed: on `main` at `3530b46`, 1,269 of 8,406 x86-64 functions and 839 of 7,450 AArch64 functions are Complete, none Unsupported or InvalidIR (`donkey-r1 measure`, `R1.*`, `docs/SUPPORT_MATRIX.md` "Real programs"). G21-T1/T2 for AAPCS64: AArch64 direct calls to same-image callees resolve as x86-64 System V calls do, with the AAPCS64 clobber set (x30 included), and every resolved callee, on both architectures, must pass the frame check (its own code restores the stack pointer, the callee-saved registers and x30, and computes with no caller register but its arguments: `Ir.ACalleeThatDoesNotRestoreACalleeSavedRegisterStaysUnresolved`, `Ir.ACalleeThatComputesWithACallersRegisterStaysUnresolved`, `Ir.TheFrameCheckFollowsTheCallersBytesThroughAMergedWrite`); AArch64 on R1 rises to 1,086 of 7,450, and every `c_call_*` corpus function is Complete and verified at -O0, -O2 and -O3 under GCC 13.3 AArch64 (qemu-aarch64). The ten C library models of G21-T7 apply on AArch64 too (G21-T7 for AAPCS64: `x0`-`x2` in, `x0` out): AArch64 on R1 rises to 1,130 of 7,450, and every `c_lib_*` corpus function is Complete and verified at -O0, -O2 and -O3 under GCC 13.3 AArch64 (qemu-aarch64). A call of a no-return import with a fixed prototype ends its path and no longer keeps its caller Partial (G21-T5): R1 rises to 1,182 of 7,450 on AArch64 and 1,273 of 8,406 on x86-64 (unit-tested; no corpus function calls one). G21-T8: the x86-64 ELF stack-protector canary (`fs:0x28`, `mov` or `sub` into a 64-bit register) is one opaque, thread-constant value; the corpus rebuilt with `-fstack-protector-all` has 76, 76 and 70 functions Complete and verified at -O0, -O2 and -O3 (the same functions as without the protector; six -O3 SIMD loops are not evaluated), and R1 x86-64 rises to 1,323 of 8,406, then to 1,349 with sign-only comparison models (G21-T7). G08-T1: packed single/double SSE arithmetic (`addps`/`addpd`/`subps`/`subpd`/`mulps`/`mulpd`/`divps`/`divpd`) and packed moves (`movaps`/`movapd`/`movups`/`movupd`) on x86-64 lift lane-wise onto the scalar FP operations and are checked bit for bit against the compiled code (`DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`, Windows x86-64 GCC; the arithmetic functions are Partial for the MXCSR rounding reason, as scalar FP is); NEON and vectorised loops stay Partial (`docs/SUPPORT_MATRIX.md`); G08-T2: packed integer moves (`movdqa`/`movdqu`) and wrap-around packed integer add/subtract at 8/16/32/64-bit lanes lift lane-wise on x86-64 and are Complete (`Ir.PackedIntegerArithmeticMatchesNativeLanes`, `Ir.PackedIntegerMovesCopyAllBytes`, the `simd_*_i*` corpus functions), and the `movq`/`movd` lane moves MSVC emits for the packed corpus copies (a `movq` load zeroes the high lane) lift lane-wise with `movlps`/`movhps`/`movlpd`/`movhpd`/`movlhps`/`movhlps`, checked by hand-encoded unit tests with the MSVC corpus run in CI as final proof; the shuffles and unpacks, NEON and vectorised loops stay Unsupported or Partial (`docs/SUPPORT_MATRIX.md`). G08-T3 stage 1: the verifier accepts width 16 for assign/load/store moves only (16-byte constants, parameters and returns stay rejected) and the interpreter executes them as whole 16-byte memory accesses (`IrWideValue`, `IrEvalMemory::read_wide`/`write_wide`), holding the halves in the existing `xmmN`/`xmmN_hi` slots; every other 16-byte statement fails in the interpreter instead of truncating (`Ir.Wide16*`). G08-T3 stage 2 (the register file): the interpreter holds each register whole as one 128-bit cell, its 8-byte views being its two halves, and the passes track both halves at width 16; signature inference keeps a register read at width 16 an 8-byte `Partial` parameter until vector arguments are seeded whole. At stage 2 no lifter emitted width 16, so no corpus result changed. G08-T3 stage 3 (printing): packed FP and packed integer wrap-around add/subtract arithmetic and the packed moves lift as whole width-16 statements (a lane width of 4 or 8 for FP, 1/2/4/8 for integer lanes; the interpreter applies each lane's scalar rule inside the one statement) and print as intrinsic forms (`v_add_ps(a, b)`, `v_add_pd`, `v_add_epi32`) over a `__m128` vector type, with no per-lane lines for those forms; the shuffles and unpacks are not lifted yet, and G08-T3 stage 4 (VEX 256-bit forms and whole vector arguments): the VEX three-operand forms of that packed FP and packed integer arithmetic and the VEX packed moves lift as whole 32-byte statements (two 128-bit lanes; a width-16 VEX.128 write zeroes bits 255:128 and `vzeroupper` is a no-op on values) over a `__m256` printer type, the verifier and interpreter admit width 32 for those kinds only with one region-checked 32-byte memory access, and `__m128`/`__m256` arguments and results by value are seeded and read back whole (one 64-bit evaluator chunk per 8 bytes of a vector parameter; a vector result whole in `IrEvalResult::wide_return_value`); the other VEX forms stay Unsupported and resolved calls with vector arguments are not modelled. G08-T2 remainder slice: saturating packed add/subtract (`paddsb`/`paddsw`/`paddusb`/`paddusw`/`psubsb`/`psubsw`/`psubusb`/`psubusw`, clamped per lane by their own IR operations), the multiplies `pmullw`/`pmulld` (low product bits, the scalar `Mul` at lane widths 2/4) and `pmuludq` (widening even-lane products, its own IR operation), the compares-to-mask `pcmpeqb`/`pcmpeqw`/`pcmpeqd` (all-ones lanes, its own IR operation) and `pand`/`por`/`pxor` with a memory source lift as whole 16-byte legacy values on x86-64 and are Complete (`Ir.PackedSaturatingArithmeticMatchesNativeLanes`, `Ir.PackedMultiplyFormsMatchNativeLanes`, `Ir.PackedCompareEqualMasksMatchNativeLanes`, `Ir.PackedLogicalMemoryFormsMatchNativeBytes`, sixteen more `simd_*` corpus functions, 42 packed corpus functions in all on the Windows GCC host; `pmulld` is proved by the hand-encoded lanes test only, the corpus building at `-msse2`); the saturating horizontal forms, `pmaddubsw` and `pmulhrsw` stay Unsupported. G08-T2 VEX remainder slice: the three-operand VEX forms of those instructions lift at widths 16 and 32 (the legacy wide operations over the whole value; the integer logicals as a wide bitwise `And`/`Or`/`Xor`, and a VEX.128 write zeroes the upper lane), checked against native AVX2 intrinsics on the Windows GCC host, an independent Python derivation from the Intel rules and native execution of the exact hand-encoded bytes (`Ir.PackedVexRemainderFormsMatchNativeLanes`). G08-T2 high-multiply slice: the high multiplies `pmulhw`/`pmulhuw`, the paired multiply-add `pmaddwd`, the 64-bit compare `pcmpeqq`, the and-not `pandn`/`vpandn` and the horizontal `phaddw`/`phaddd`/`phsubw`/`phsubd` lift at widths 16 and 32 (their own wide IR operations; `Ir.PackedRemainingIntegerFormsMatchNativeLanes`, four more `simd_*` corpus functions, 52 packed corpus functions in all). G08-T2 shifts slice: the packed shifts (`psrlw`/`psllw`/`psraw`, `psrld`/`pslld`/`psrad`, `psrlq`/`psllq`, immediate and variable counts from the low 64 bits of a 128-bit operand, never masked to the lane width: zero or sign fill past it) and the byte shifts `psrldq`/`pslldq`, and `pshufb` (bytes from the same 128-bit lane, zero on a high-bit index), with their own wide IR operations, lift as whole 16-byte legacy and 16/32-byte VEX values on x86-64 and are Complete (`Ir.PackedShiftImmediateFormsMatchNativeLanes`, `Ir.PackedShiftVariableCountFormsMatchNativeLanes`, `Ir.PackedShuffleBytesMatchNativeLanes`, `Ir.PackedShiftVexFormsMatchNativeLanes`, thirteen more `simd_*` corpus functions, 55 packed corpus functions in all on the Windows GCC host; `pshufb` is proved by the hand-encoded lanes test only, the corpus building at `-msse2`). G08-T2 shuffle slice: legacy SSE2 `pshufd` and `punpcklbw`/`punpcklwd`/`punpckldq`/`punpcklqdq`, `punpckhbw`/`punpckhwd`/`punpckhdq`/`punpckhqdq` lift as whole 16-byte values (preserving bits 255:128 via `IrStatement::preserve_upper_lane`), and their VEX.128/VEX.256 forms (`vpshufd`, `vpunpckl*`, `vpunpckh*`, EVEX broadcasts rejected) lift at widths 16/32 per 128-bit lane with VEX.128 zeroing bits 255:128 (`PackedShuffleDwords`, `PackedUnpackLow`, `PackedUnpackHigh`; printing `v_shuffle_epi32`, `v_unpacklo_epi*`, `v_unpackhi_epi*`), checked bit-for-bit against Intel SDM formulas (and compiled SSE2 intrinsics for legacy forms) on MinGW-w64 GCC 16.2.0 (`SimdShuffle.*`); all 26 static shuffle/unpack instructions in `libdonkey_corpus_O3.dll` (3,270 instructions) lift, dropping `Partial/not-evaluated` from 5->4 at O2, 10->4 at O3 (zero `ir.eval_unsupported` left) and 8->4 at O3-x86-64-v2 (Complete unchanged: 80/75/70/71). | Floating point beyond the scalar and packed-FP forms above, SIMD beyond the forms claimed above (other shuffles and unpacks, EVEX broadcasts, MMX, NEON, the saturating horizontal forms, `pmaddubsw`/`pmulhrsw`, and the VEX forms of the FP logicals, shuffles and broadcasts), `adc`/`sbb`, AArch64 `ccmp`, double-width multiply/divide outside the x86-64 functions measured above, varargs other than a printf-family constant format's integer arguments (G21-T4), typed call arguments from a type library beyond x86-64 System V integer and pointer arguments through an import stub (G22-T4 does those: the call prints them and its caller stays Partial), type libraries in the desktop app, applying a library to Mach-O, bit-fields for Win64 and Apple arm64 |
| M9 Plugin/patching | VERIFIED | Versioned C ABI, capability checks, unload after every execution (`PluginTest.TrustedPluginIsUnloadedAfterEachExecution`), crash and timeout isolation on POSIX (`PluginTest.IsolatedCrashFixtureVerifiesA20`, `PluginTest.IsolatedHangFixtureTimesOutCleanly`) and on Windows via Job Object + `donkey-plugin-worker.exe` (with stdout redirected off the IPC pipe and explicit inheritable handle list; plugin stdout is discarded, Windows worker tests run in CI); hex and instruction patches export to a new file with original-byte checks and no partial output (`PatchTest.ExportPatchedBinaryVerifiesA21`); the CLI emits versioned JSON (`cli.*_json` tests). | Plugin stdout forwarding from isolated Windows worker |
| M10 Performance/a11y | VERIFIED with stated limits | 100 MiB (every build) and 1 GiB (Release) within a 48 MiB anonymous-memory budget (`AcceptanceSuite.A24_BoundedMemoryOnLargeOrMalformedFile`); scripted UI tests for keyboard-only flows, IME composition and commit, focus loss, DPI changes, display removal, device loss and layout persistence (`ui.script_keyboard_ime`, `ui.script_display_dpi_device`, `ui.script_layout_save`, `ui.script_layout_restore`); p50/p95/p99 report (`--ui-report`): input-to-frame p95 2.7 ms with 8 background analysis threads on the authoring host; background work runs at lower priority. | Real monitor hot-plug (A22 partial); screen readers; reference-machine baseline |
| M11 Beta | VERIFIED (unsigned) | Packages for Linux x86-64/arm64 (.deb, .rpm, .tar.gz), macOS arm64 (.dmg, .zip) and Windows x64/arm64 (setup, .zip) built, tested, installed, run and removed in CI (`.github/workflows/package.yml`); SHA-256 files; SPDX SBOM in every package and as a release asset (`sbom.valid`); THIRD_PARTY_NOTICES; user guide (`docs/USER_GUIDE.md`); projects migrate through the schema versions (`Project.MigratesSchemaV3AnnotationsToV4AndAcceptsFunctionEdits`, `Project.MigratesSchemaV5AnnotationsToV6AndKeepsThem`, `Types.MigratesFromSchemaV8`), and a newer schema is refused unchanged (`Project.RejectsNewerSchemaWithoutTouchingIt`); reproducible build commands in AGENTS.md/README. | Code signing and notarisation need the owner's certificates; FreeBSD is dropped (2026-12-07) |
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
