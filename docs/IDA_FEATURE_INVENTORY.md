# IDA Pro feature inventory (from public documentation)

This file lists what IDA Pro says it does, in its own public documentation, and sets each item against
what Donkey does today. It exists to find gaps that the scorecard in [`PARITY.md`](PARITY.md) and the
ledger in [`IDA_GAP_LEDGER.md`](IDA_GAP_LEDGER.md) do not yet name.

**It is a measurement of IDA's published scope, not a capability list of Donkey.** Donkey's own state
is in [`DESIGN.md` §17.2](DESIGN.md) and [`SUPPORT_MATRIX.md`](SUPPORT_MATRIX.md).

## Rules

- Public documentation only. IDA is never run, and nothing from IDA is committed: no files, signatures,
  type libraries, SDK headers, screenshots or output (`AGENTS.md`). Entries below are paraphrases.
- The target is the latest public release. This file was written against **IDA 9.5** (release notes,
  editions and processor pages), read on 2026-12-07. A later release adds rows; it does not rewrite old ones.
- "Donkey today" is taken from `AGENTS.md`, `PARITY.md` and the truth table at the commit this file was
  written. Where Donkey's state is not stated there, the cell says "not on main", never a guess.
- Nothing here changes a level in `PARITY.md`. Levels move only on evidence.

## What has been read, and what has not

**Phase 1:** the IDA 9.0, 9.1, 9.2 and 9.5 release notes, the 8.4-vs-9.0 feature overview, the editions
and features page, the decompiler availability page and the supported processors page.

**Phase 2 (this version):** the overview page of each User Guide area, and for some areas the most
relevant concept or how-to page: Disassembler (overview, supported file formats, loaders), Decompiler
(overview, analysis rules, batch mode, microcode view), Debugger (overview, instant debugger, replayer,
WinDbg time-travel debugging), Types (overview, creating type libraries), FLIRT (overview, FLIRT 2.0,
Makesig), idalib, the add-ons (Malware Analysis, Assist, IDA MCP, Teams, Lumina), the plugins overview and
the IDAPython page.

**Not yet read (phase 3):** the per-architecture decompiler specification pages, the remaining decompiler,
debugger and disassembler concept pages, the Assist tool catalog, the Malware Analysis emulator and
unpacker pages, the C++ SDK and IDC references, the user-interface reference, and anything about patching
and assembling. Rows that depend on them say "not read yet". Overview pages state scope but not limits, so
a row built from one says what IDA claims, not how well it works.

## Scale, as the documentation states it

- **Decompilers (local, Ultimate edition):** 15 families: x86, x86-64, ARM, ARM64, MIPS, MIPS64, PowerPC,
  PowerPC64, RISC-V, RISC-V64, ARC, V850, Dalvik, TriCore and Hexagon (QDSP6). The entry-level editions
  deliver 11 of them as cloud decompilers.
- **Processors:** the documentation calls the supported list too large to enumerate. It includes several
  dozen families, from x86/x64, ARM and ARM64 (with SVE2 and SME) through MIPS, PowerPC, RISC-V, SuperH,
  68k, AVR, PIC, MSP430, 8051, Z80, 6502, WebAssembly, the Java VM, .NET CIL and Dalvik, to game-console
  and microcontroller families. The source of some modules ships with the SDK.
- **Free tier:** IDA Free decompiles x86 and x86-64 only, in the cloud, for non-commercial use, and
  includes only the local debugger of its platform. The larger gap Donkey fills is therefore the
  breadth and the commercial use, not the existence of a free x86 decompiler.
- **Debuggers (Pro and Ultimate):** local on Windows, Linux and macOS; remote GDB; other remote servers
  for Windows, Linux, macOS, iOS, XNU, Android and ARM Linux; and WinDbg, Bochs, an Intel PIN tracer,
  time-travel replay and a Dalvik debugger.

## Inventory

Status words for Donkey: **Usable**, **Basic**, **None** as in `PARITY.md`, or "not on main".

| Area | IDA 9.5 (public docs) | Donkey today | Where it is planned |
|---|---|---|---|
| Executable loaders | PE, ELF, Mach-O and many others; Apple dyld shared cache; Apple kernelcache (expanded in 9.5); UEFI firmware images with protocol-call recovery; transparent zstd; VDEX/DEX 040; WebAssembly. The format list also has Windows crash dumps, Intel HEX, S-records, COFF, ZIP and JAR archives, and many legacy and console formats (DOS NE/LX/LE, NetWare NLM, OMF, a.out, QNX, PEF, console ROMs). A loader fills the database, then a processor module disassembles it; a file with several suitable loaders lets the user choose | ELF, PE, Mach-O, raw; relocatable objects, Intel HEX, S-records, ELF cores, minidumps; archives are listed. Dyld shared cache, kernelcache, UEFI, WebAssembly, and the legacy and console formats: not on main | G15, G30 (the dyld shared cache and Mach-O kernel collections are G30-T2; WebAssembly is G30-T4). **UEFI firmware images are not named in the ledger: proposed G33. Legacy and console formats: proposed G40, deferred** |
| Processors (disassembly) | Several dozen families | x86, x86-64, AArch64 (Capstone); ARM32, RV64GC, MIPS, PowerPC decoded | G13, G26 |
| Decompilers | 15 families, listed above | x86-64, x86-32, AArch64 integer and scalar floating point | G13, G26 |
| Bitfield recovery | Shows member accesses instead of shift and mask arithmetic, on every decompiled architecture, including the dedicated extract and insert instructions; bit order can be flipped per type | None. **Proposed G34** (a type-system task: needs applied struct types, G05) | G05, G04 |
| SIMD in the decompiler | An AVX lifter turns AVX, AVX2 and AVX-512 into native operations or intrinsics; SSE/AVX loads and stores print as assignments; XMM/YMM/ZMM modelled as views of one register | None (SIMD is Partial or Unsupported). | G08 |
| x87 and other numeric details | Better x87 handling; register-variable splitting; scattered pairs | Scalar floating point only | G01, G08 |
| Control-flow recovery | Smarter switch-case recovery; register values tracked across loops; jump to function-pointer targets | x86 and AArch64 jump tables; no register tracking across loops | G24, G04 |
| Exceptions | Correct exception-handling stack levels; robust try blocks | `.eh_frame`, PE x64 `.pdata` and Mach-O compact unwind (`__unwind_info`) function starts, and the Itanium LSDA call-site table (landing pads as functions and CFG edges; G23-T4, partial, exception semantics not modelled); the unwind data itself (CFI programs, `.xdata`) is not read | G23 |
| Types | Clang is the default C parser; type libraries (`.til`) ship for popular platforms and can be built with a Clang front end or the TILIB tool; version-matched XNU type libraries; a Local Types window; type annotations; assembler-level versus C-level types; C++ type details; the Rust calling convention; types also come from DWARF and PDB | Bounded C declaration parser; one musl type library, and a generator that builds libraries from musl headers; struct layouts behind pointer arguments; types from DWARF and PDB. No type editing UI | G05, G22 |
| Library identification | FLIRT 2.0 (signature format version 11 records the references a library function makes, so IDA also names the small helper functions, globals, tables and strings it points to); new glibc signatures and the current MSVC runtimes bundled; Makesig builds signatures from an analysed database (all functions, selected ones, or a byte range) or from libraries; signatures can be applied through IDA Feeds | Format, matcher and a generator for x86-64 ELF objects and archives; one shipped set (musl 1.2.4). No glibc or MSVC sets, no reference-driven naming, and signature generation from an analysed program is not on main | G09 |
| Shared function database | Lumina: a repository of function metadata that users push and pull. The public server is shared by the community (50 million curated function signatures since 9.5); a private server is an add-on | None. The owner decision is "local first, no shared database for now" | not planned |
| Language runtimes | Go (including corrupt or obfuscated metadata), Rust ABI extended to ARM, ARM64, MIPS, PPC and RISC-V, Rust type recovery, Swift 6 demangling and stripped-Swift recovery, Objective-C | Itanium and MSVC demangling (partial), Itanium and MSVC RTTI. Go, Rust, Swift and Objective-C metadata: not on main | G25, G10 |
| Debug information | DWARF and PDB handling, with memory improvements on large inputs | DWARF 2-5, PDB 7.00 for C, separate and compressed debug files, `.dSYM` | G06, G07 |
| Debugger | Local debuggers on Windows, Linux and macOS; remote GDB (with guides for VMware and OpenOCD); iOS, Android and Dalvik debuggers; PIN, Bochs and WinDbg including its time-travel traces; breakpoints; an instant debugger started from the command line with no database | Native on Linux (ptrace, x86-64 and AArch64) and Windows (x64); hardware watchpoints on Linux x86-64; conditional breakpoints on Linux. No macOS, FreeBSD or remote debugging | G14 |
| Trace and replay debugging | Any debugger can record an instruction, function or basic-block trace; a replayer pseudo-debugger replays it and can also step backwards (x86, x86-64, ARM, MIPS, PPC targets); WinDbg time-travel traces; the Intel PIN tracer | None. **Proposed G35** (a trace format and a replayer; recording from the native debugger first, then emulation-backed traces after G27) | G27 |
| Emulation | The Bochs debugger (x86 and x64 only); the Malware Analysis add-on adds isolated system emulation with the Bochs, Speakeasy and Sogen emulators; Assist exposes an emulator to its agent | None | G27 |
| Listing and graph views | Graph and text modes; a proximity view; the xref graph; Pathfinder; hiding and collapsing output; segment address-space handling; an HTML listing renderer; a quick filter | Desktop windows for search, symbols, the xref graph and classes, with a command palette. Proximity view and Pathfinder: not on main | G17 |
| Whole-program export | Recursive "Create C file" export of decompiled code | Per-function pseudocode only. **Proposed G36** | not planned |
| Decompiler interactivity | Rename, retype and collapse in the pseudocode; a microcode view whose edits (delete an instruction, specify an operand value) propagate to the pseudocode; a CTree view; overlapped variables; analysis rules for volatile and constant memory; instruction-set extension handling; batch decompilation from the command line | Pseudocode from verified IR and a CLI `decompile` command. No user override of the IR or the output. **Proposed G38** | G04, G12 |
| Headless library use | idalib runs the C++ and IDAPython APIs outside IDA, for bulk analysis, headless decompilation, CI and agent backends | `libdonkey` is headless by design and the CLI and RPC server are its clients (a strength). No Python binding of the core API: the optional Python client talks RPC | G31 |
| Scripting and API | IDAPython, IDC, C++ SDK (60-plus sample plugins, and the source of some processor modules and loaders), a Domain API, a class API, installation manifests for extensions; plugins shipped for Swift, Go and Rust | JSON-RPC server (it rejects JSON-RPC batch arrays; `donkey-cli batch` runs a script of requests in one session instead), optional Python client; plugins through a versioned C ABI, run in the host process by default and in an isolated process only with `--isolate`, on POSIX hosts | G31 |
| Agent interfaces | IDA MCP (first-party, open source, multiplexes several databases and sessions); Assist (an agent panel inside IDA whose typed tools read, and with permission modify, the open database, with memory, permission settings and an emulator); idalib as a headless backend for agents | JSON-RPC only. **An MCP adapter over the existing RPC server is proposed G37** | G31 |
| Collaboration | Teams: Git-backed version control of IDA databases (Git is the default backend since 9.4, Vault server before), three-way merge, and a readable structural diff as plain text, including `git diff` on databases | None. The decision is file-based export, diff and merge, no server | G32 |
| Malware analysis workflows | The Malware Analysis add-on: a multi-service checker, automated unpacking, isolated system emulation, sandbox-trace integration, CyberChef, triage, deobfuscation, stack-string recovery | None. **Proposed G39** (after G27) | G27 |
| Patching and assembly | not read yet | Safe byte patching (CLI and GUI hex editor); no assembler | G29 |
| Performance | Less memory and fewer stalls on large binaries in 9.5 (DWARF, dyld caches, RTTI, decompiler) | Files of 64 MiB and more are memory-mapped. One test extends a tiny ELF to 1 GiB and stays inside a 48 MiB anonymous-memory budget; it is a loader test, not a budget for analysing any 1 GiB binary. Benchmarks on real programs: the 123 MB `libLLVM.so.1` (every run stopped at an instruction or block bound before the analysis finished) and the stripped 8.3 MB own CLI (2.15 s, 645 MiB peak RSS); see `BENCHMARKS.md` and `PARITY.md` row 22 | G16 |

## Proposed gaps (not yet in the ledger)

These have no row in `IDA_GAP_LEDGER.md`. Each needs a T0 plan after reading the code it touches, in its
own PR, before any code.

- **G33. UEFI firmware images** with protocol-call recovery. (The dyld shared cache and Mach-O kernel
  collections, which cover the Apple kernelcache form, are G30-T2. G30-T3 is a raw firmware loader, which is a
  different task.)
- **G34. Bitfield member recovery** in the decompiler, with a per-type bit-order override. Needs G05.
- **G35. Trace and replay debugging:** record instruction, function and basic-block traces, replay them with
  backward stepping. Recording from the native debugger first; emulation-backed traces need G27.
- **G36. Whole-program decompiled export** to a C file set.
- **G37. An MCP adapter** that exposes the existing RPC server to coding agents.
- **G38. Decompiler user overrides:** let the user delete an IR instruction or specify an operand value
  and see the change in the pseudocode, with the result still verified. Needs a plan for how an override
  interacts with `Complete`: an overridden function cannot be called verified.
- **G39. Emulation-driven analysis helpers:** unpacking, stack-string recovery and deobfuscation. Needs G27.
- **G40. Legacy and console file formats** (DOS NE/LX/LE, NetWare, OMF, a.out, QNX, PEF, console ROMs).
  Deferred: not needed before the core rows are Usable.

## What matters most for the first user groups (my judgment, not IDA's)

For vulnerability researchers and malware analysts on x86-64 and AArch64, the rows above that decide whether
Donkey can replace IDA for a working day are, in order: decompiler coverage on real code (G21, G08, G04),
names and types without typing them (G09 with glibc signatures, G22), the debugger with remote GDB (G14),
and the scripting API (G31). The add-ons, Lumina, collaboration and the legacy loaders matter later.

## Next passes

1. Phase 3: read the pages listed under "Not yet read" and fill the "not read yet" cells.
2. Tutorials: pick public tutorials for each user group and walk their steps in Donkey. Failures become
   ledger tasks. Tutorial binaries are committed only when their licence allows it and provenance is recorded.
3. Re-read the release notes on each IDA release and append rows.

## Sources (public)

- IDA 9.5, 9.2, 9.1 and 9.0 release notes, `docs.hex-rays.com/release-notes`
- IDA Editions and Features, and Decompiler Availability, `docs.hex-rays.com/editions-and-licenses/ida-features-by-edition`
- Supported processors, `docs.hex-rays.com/core/disassembler/specification/supported-processors`
- Feature overview: IDA 8.4 vs 9.0, `hex-rays.com/feature-overview-ida-8.4-vs-9.0`
- User Guide overviews, read 2026-12-07: `docs.hex-rays.com/core/{disassembler,decompiler,debugger,types,flirt,idalib}`,
  `docs.hex-rays.com/add-ons/{malware,assist,mcp,teams,lumina,plugins}` and `docs.hex-rays.com/developer/idapython`
