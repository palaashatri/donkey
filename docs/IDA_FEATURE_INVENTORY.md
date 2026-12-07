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

Read for this version: the IDA 9.0, 9.1, 9.2 and 9.5 release notes, the 8.4-vs-9.0 feature overview, the
editions and features page, the decompiler availability page and the supported processors page.

**Not yet read** (phase 2, each needs its own pass): the User Guide pages for the Disassembler,
Decompiler, Debugger, Types and Data Structures, FLIRT, idalib, the IDAPython and C++ SDKs, the Domain API,
and the add-ons (Malware Analysis, Assist, IDA MCP, Teams, Lumina). Rows that depend on them are marked
"phase 2".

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
| Executable loaders | PE, ELF, Mach-O and many others; Apple dyld shared cache; Apple kernelcache (expanded in 9.5); UEFI firmware images with protocol-call recovery; transparent zstd; VDEX/DEX 040; WebAssembly | ELF, PE, Mach-O, raw; relocatable objects, Intel HEX, S-records, ELF cores, minidumps; archives are listed. Dyld shared cache, kernelcache, UEFI, WebAssembly: not on main | G15, G30 (the dyld shared cache and Mach-O kernel collections are G30-T2; WebAssembly is G30-T4). **UEFI firmware images are not named in the ledger: proposed G33** |
| Processors (disassembly) | Several dozen families | x86, x86-64, AArch64 (Capstone); ARM32, RV64GC, MIPS, PowerPC decoded | G13, G26 |
| Decompilers | 15 families, listed above | x86-64, x86-32, AArch64 integer and scalar floating point | G13, G26 |
| Bitfield recovery | Shows member accesses instead of shift and mask arithmetic, on every decompiled architecture, including the dedicated extract and insert instructions; bit order can be flipped per type | None. **Proposed G34** (a type-system task: needs applied struct types, G05) | G05, G04 |
| SIMD in the decompiler | An AVX lifter turns AVX, AVX2 and AVX-512 into native operations or intrinsics; SSE/AVX loads and stores print as assignments; XMM/YMM/ZMM modelled as views of one register | None (SIMD is Partial or Unsupported). | G08 |
| x87 and other numeric details | Better x87 handling; register-variable splitting; scattered pairs | Scalar floating point only | G01, G08 |
| Control-flow recovery | Smarter switch-case recovery; register values tracked across loops; jump to function-pointer targets | x86 and AArch64 jump tables; no register tracking across loops | G24, G04 |
| Exceptions | Correct exception-handling stack levels; robust try blocks | `.eh_frame`, PE x64 `.pdata` and Mach-O compact unwind (`__unwind_info`) function starts only; the unwind data itself (CFI programs, LSDA, `.xdata`) is not read | G23 |
| Types | Clang is the default C parser; version-matched XNU type libraries; local types; bitfields | Bounded C declaration parser; one musl type library; struct layouts behind pointer arguments | G05, G22 |
| Library identification | FLIRT 2.0 (cross-module information, byte-range patterns), FLAIR to build signatures, a pattern generator for any database; refreshed MSVC runtime coverage | Format, matcher and a generator for x86-64 ELF objects and archives; one shipped set (musl 1.2.4) | G09 |
| Shared function database | Lumina: server-side recognition, now an add-on | None. The owner decision is "local first, no shared database for now" | not planned |
| Language runtimes | Go (including corrupt or obfuscated metadata), Rust ABI extended to ARM, ARM64, MIPS, PPC and RISC-V, Rust type recovery, Swift 6 demangling and stripped-Swift recovery, Objective-C | Itanium and MSVC demangling (partial), Itanium and MSVC RTTI. Go, Rust, Swift and Objective-C metadata: not on main | G25, G10 |
| Debug information | DWARF and PDB handling, with memory improvements on large inputs | DWARF 2-5, PDB 7.00 for C, separate and compressed debug files, `.dSYM` | G06, G07 |
| Debugger | See "Scale" above | Native on Linux (ptrace, x86-64 and AArch64) and Windows (x64); hardware watchpoints on Linux x86-64; conditional breakpoints on Linux | G14 |
| Trace and replay debugging | Time-travel replay, Intel PIN tracer, Bochs | None. **Proposed G35** (emulation-backed trace, after G27) | G27 |
| Emulation | The Bochs debugger (x86 and x64 only) is listed among the debuggers; other emulation: phase 2 | None | G27 |
| Listing and graph views | New HTML listing renderer; linked Pathfinder and xref graph; quick filter | Desktop windows for search, symbols, the xref graph and classes, with a command palette | G17 |
| Whole-program export | Recursive "Create C file" export of decompiled code | Per-function pseudocode only. **Proposed G36** | not planned |
| Scripting and API | IDAPython, IDC, C++ SDK, a Domain API, idalib, a class API, installation manifests for extensions | JSON-RPC server (it rejects JSON-RPC batch arrays; `donkey-cli batch` runs a script of requests in one session instead), optional Python client; plugins through a versioned C ABI, run in the host process by default and in an isolated process only with `--isolate`, on POSIX hosts | G31 |
| Agent interfaces | IDA MCP server; headless licence for agent workflows | JSON-RPC only. **An MCP adapter over the existing RPC server is proposed G37** | G31 |
| Collaboration | Teams (Git and Vault) | None | G32 |
| Malware and assist add-ons | Malware Analysis and Assist add-ons exist | phase 2: their scope has not been read | phase 2 |
| Patching and assembly | phase 2: not read | Safe byte patching (CLI and GUI hex editor); no assembler | G29 |
| Performance | Less memory and fewer stalls on large binaries in 9.5 (DWARF, dyld caches, RTTI, decompiler) | Files of 64 MiB and more are memory-mapped. One test extends a tiny ELF to 1 GiB and stays inside a 48 MiB anonymous-memory budget; it is a loader test, not a budget for analysing any 1 GiB binary. Benchmarks on real programs: the 123 MB `libLLVM.so.1` (every run stopped at an instruction or block bound before the analysis finished) and the stripped 8.3 MB own CLI (2.15 s, 645 MiB peak RSS); see `BENCHMARKS.md` and `PARITY.md` row 22 | G16 |

## Proposed gaps (not yet in the ledger)

These have no row in `IDA_GAP_LEDGER.md`. Each needs a T0 plan after reading the code it touches, in its
own PR, before any code.

- **G33. UEFI firmware images** with protocol-call recovery. (The dyld shared cache and Mach-O kernel
  collections, which cover the Apple kernelcache form, are G30-T2. G30-T3 is a raw firmware loader, which is a
  different task.)
- **G34. Bitfield member recovery** in the decompiler, with a per-type bit-order override. Needs G05.
- **G35. Trace and replay debugging** on top of emulation. Needs G27.
- **G36. Whole-program decompiled export** to a C file set.
- **G37. An MCP adapter** that exposes the existing RPC server to coding agents.

## Next passes

1. Phase 2: read the User Guide pages listed above and fill the "phase 2" cells and any missing rows.
2. Tutorials: pick public tutorials for each user group and walk their steps in Donkey (see the plan in the
   PR that adds this file). Failures become ledger tasks. Tutorial binaries are committed only when their
   licence allows it and provenance is recorded.
3. Re-read the release notes on each IDA release and append rows.

## Sources (public)

- IDA 9.5, 9.2, 9.1 and 9.0 release notes, `docs.hex-rays.com/release-notes`
- IDA Editions and Features, and Decompiler Availability, `docs.hex-rays.com/editions-and-licenses/ida-features-by-edition`
- Supported processors, `docs.hex-rays.com/core/disassembler/specification/supported-processors`
- Feature overview: IDA 8.4 vs 9.0, `hex-rays.com/feature-overview-ida-8.4-vs-9.0`
