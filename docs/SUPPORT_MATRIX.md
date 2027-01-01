# Support matrix

What Donkey does per platform and instruction set, and how it was
measured. A row is filled only from a test that ran. Results from
machines the author could not run are left for CI and marked as such.

## Platforms

## Goals 1 to 10 (branch `claude/funny-meitner-cpc7oc`, merged into `main` with this change)

What these tests prove, beyond the state of `main` at `1a92abf`.

- Go pclntab (G25-T1): `.gopclntab` (ELF) and `__gopclntab` (Mach-O; `__DATA_CONST` in the
  Go 1.23 darwin fixture, matched by section component) in the 1.2, 1.16, 1.18 and 1.20
  layouts seed a stripped Go binary's functions, marked `from_gopclntab` and named from the
  table (an existing symbol name wins, then the table name, then a stub name); their ranges
  join the gap heuristic's. Unknown magic refuses the whole read (`Status::Unsupported`,
  `gopclntab.unknown_version`), as do a bad header and a table running past its section
  (`gopclntab.bad_header`/`.truncated`); malformed entries are skipped and counted, and any
  of these leaves the analysis Partial (`analysis.gopclntab_incomplete`) with the other seeds
  standing. A PE image yields nothing (no named section; the file is never magic-scanned).
  Build information is parsed from the named `.go.buildinfo` (ELF) and `__go_buildinfo`
  (Mach-O) sections at offset 0, in both the Go 1.18+ inline form and the pre-1.18 pointer
  form (pointers resolved only inside file-backed sections): Go version, main-package path,
  main module path/version/sum and build settings (Go-quoted keys and values unquoted;
  `dep`/`=>` dependency lines are not surfaced). An image without the section yields an
  empty result with no diagnostic; a refused section (bad magic, unknown flags, truncated
  or malformed module lines) carries a `gobuildinfo.*` code. `donkey-cli info` reports the
  result as its `go_buildinfo` JSON field (null when absent; a refused section adds the
  diagnostic and makes that output Partial). Tested on hand-built synthetic tables of all four
  layouts and on stripped Go 1.23.0 fixtures (linux/amd64, darwin/arm64) whose starts match
  `go tool nm` on the unstripped builds (`GoPcLnTab.*`, `GoBuildInfo.*`, `Analysis.Go*`,
  `cli.functions_go_json`, `cli.info_go_buildinfo*`; `tests/fixtures/go/PROVENANCE.md`). One function per fixture has a non-ASCII byte in its
  pclntab name and loses its name (start kept), which alone makes those analyses Partial.
  Fuzzed (`fuzz_gopclntab`: the harness body ran 200,000 mutated inputs clean;
  libFuzzer itself is not installed on the Windows host; `tests/fuzz/corpus/gopclntab`;
  `fuzz_gobuildinfo` likewise, 200,000 mutated inputs clean, `tests/fuzz/corpus/gobuildinfo`).
- Unwind seeds: ELF `.eh_frame` FDEs (`EhFrame.*`, 18 tests, the fixture matches `readelf`) and PE
  x64 `.pdata` entries (`Pdata.*`, 4 tests, the fixture matches `llvm-readobj`). Both fuzzed
  (`fuzz_eh_frame`, `fuzz_pdata`, 60 s each, clean; `tests/fuzz/corpus/eh_frame` and
  `tests/fuzz/corpus/pdata`). Chained `.pdata` entries are still not function starts; the
  `.xdata` reader follows their chains (below).
- PE x64 exception data (G23-T5): `read_xdata_of_image` reads each RUNTIME_FUNCTION's
  `UNWIND_INFO` (every unwind code with its extra slots, frame register, chained records followed
  up to 32 links with loop detection, handler flags), the SEH scope tables of
  `__C_specific_handler`, the `FuncInfo` of `__CxxFrameHandler3`, and the compressed `FuncInfo4`
  of `__CxxFrameHandler4` when named by its handler (try blocks, catches with the RTTI
  TypeDescriptor names G10 reads, optional `bbtFlags`, `contIsRVA`/0..2 continuation modes, and
  contiguous or separated IP-to-state maps, bounds-checked with `donkey/core/checked.h`;
  `Xdata.*`, 15 tests). A FuncInfo found only by its magic `0x19930522` (handler unnamed) stays
  undecoded, because FH3 and FH4 share that magic; magic-only `0x19930520/21` still decode as FH3.
  The analysis adds `ExceptionHandler` CFG edges from protected calls to the handler funclets
  (for SEH, FH3, and named FH4), and stays Partial (`analysis.exception_handling_not_modelled`; an
  unreadable table is `analysis.xdata_incomplete`). Cross-checked on Windows System32 DLLs:
  `10,806/10,806` named `__CxxFrameHandler4` functions decoded cleanly with 0 malformed, 0
  incomplete, and 0 invalid records (`1,091` try blocks, `1,251` catches, `17,259` IP-to-state
  entries across `msvcp140`, `msvcp140_atomic_wait`, `concrt140`, `d3d11`, `combase`, `shell32`,
  and `windows.storage`; `ucrtbase`'s 8 unnamed `0x19930522` handlers and `ntdll`'s 1,001 unnamed
  handlers stay undecoded). Fixtures: `tests/fixtures/windows_exceptions`, built with MSVC 19.44
  and cross-checked with `dumpbin /unwindinfo` and the disassembly (`llvm-readobj` was not
  installed). Fuzzed (`fuzz_xdata`: local mutation loop ran 200,004 inputs before FH4 and 50,000
  after, clean; libFuzzer itself is not installed on the Windows host, so Clang CI runs
  `fuzz_xdata`).
- Mach-O `LC_FUNCTION_STARTS` (G23-T3): the linker's table of function starts seeds functions in a
  stripped image, marked `from_function_starts` (`FunctionStarts.*`, 5 tests, both stripped fixtures
  match `llvm-objdump --macho --function-starts`; `Analysis.MachOFunctionStartsSeedAStrippedBinary`,
  `cli.functions_marks_function_starts`). Fuzzed (`fuzz_function_starts`, 60 s, 10.4 million runs,
  clean; `tests/fuzz/corpus/function_starts`).
- Mach-O compact unwind, `__TEXT,__unwind_info` version 1 (G23-T3): regular and compressed
  second-level pages are read, and each entry's function seeds a function in a stripped image,
  marked `from_unwind` (`UnwindInfo.*`, 9 tests). Both stripped fixtures, linked without
  `LC_FUNCTION_STARTS`, match `llvm-objdump --macho --unwind-info` entry by entry and encoding by
  encoding. On the `LC_FUNCTION_STARTS` fixtures every entry is one of the table's starts.
  `Analysis.MachOUnwindInfoSeedsAStrippedBinary` and `cli.functions_marks_unwind_info` cover the
  analysis. Fuzzed (`fuzz_unwind_info`, 60 s, 12.7 million runs, clean;
  `tests/fuzz/corpus/unwind_info`). The linker folds adjacent functions with one encoding into one
  entry, so compact unwind names a subset of the starts. The encodings are kept and not
  interpreted; an entry with UNWIND_IS_NOT_FUNCTION_START (a range inside a function) is not a
  start. The personality array is bounds-checked and not read; the index's LSDA offsets are not
  read or checked.
- Itanium LSDA, `.gcc_except_table` (G23-T4, PARTIAL): the FDE's LSDA pointer and the call-site
  table (start, length, landing pad, action) are read, bounded by the section and the table
  length (`Lsda.*`, 11 tests). The committed C++ fixture `tests/fixtures/rtti/hierarchy-aarch64-nopie`
  has 1 landing pad and 2 call-site entries with code, hand-decoded from its 15
  `.gcc_except_table` bytes and checked against `readelf --debug-dump=frames` and Donkey's own
  AArch64 disassembly. Landing pads seed functions marked `from_exception_handler`, and each
  protected call gets a `LandingPad` CFG edge (`Cfg.LsdaCallSitesGiveLandingPadEdges`). A function
  with a protected range is never Complete: the note and each call's marker say "exception
  handling is not modelled" (`Ir.LsdaLandingPadFunctionStaysPartial`,
  `cli.decompile_marks_the_landing_pad`). Fuzzed (`fuzz_lsda`; not run on this host, which has no
  Clang; seeds in `tests/fuzz/corpus/lsda`). Not done: handlers lifted inside their protecting
  function (they are functions of their own), catch types (the action and type tables), 32-bit
  and big-endian real fixtures.
- Gap starts (G24, x86 and x86-64 ELF and PE only, `from_gap`; not Mach-O, whose compact-unwind non-start marks the heuristic does not see): code in `.text` that no function reaches,
  after a return, trap or padding (or, 16-aligned, an unconditional jump), opening with `endbr64`,
  `push` or `sub rsp`, outside every unwind range and not a jump target, is a function start. Without
  `.eh_frame` on R1 x86-64 it lifts recall of named functions (lua -O2 70.2% to 90.5%, sqlite3 -O2
  64.9% to 90.9%); with `.eh_frame` it adds no wrong start. It is a heuristic: a computed-goto
  interpreter (lua -O2) gets 63 handler blocks wrongly marked.
  A second candidate kind covers uncalled import stubs: a lone `jmp *slot(%rip)` through a slot an
  import owns, after a return, trap or another jump (so a linker's run of stubs is found whole, at any
  alignment), is a start named by its import. On the PE `donkey-cli.exe` comparison with IDA Pro and
  Ghidra this was the whole disagreement: all 219 starts IDA had and Donkey lacked were such 6-byte
  stubs (`docs` of the comparison are the owner's, not in this repository).
- ELF initialisation and termination functions (G24): `DT_INIT`, `DT_FINI`, the entries of
  `DT_INIT_ARRAY`, `DT_FINI_ARRAY` and `DT_PREINIT_ARRAY` (and of the matching sections), and the
  starts of `.init` and `.fini` seed functions, marked `from_init_fini`. An array entry takes its
  `R_*_RELATIVE` addend when a relocation covers it, and an entry with a symbolic relocation is
  skipped. An entry seeds a function only when it is neither 0 nor -1 (the placeholders of
  `.ctors`-style arrays) and lies in executable code. An entry, relocation or tag that cannot be
  read leaves the analysis Partial (`analysis.init_fini_incomplete`) (`InitFini.*`,
  `Analysis.ElfInitAndFiniFunctionsAreSeeded`, `Analysis.AnUnnamedConstructorIsSeededFromInitArray`).
  Tested on 64-bit ELF (x86-64 and AArch64) and on a synthetic 32-bit image; 32-bit ELF programs
  (i386 `R_386_RELATIVE`, ARM `R_ARM_RELATIVE`) are not tested on real binaries. On the stripped R1 builds,
  the missed starts fell from 109 to 71:
  - every start of the glibc AArch64 builds is found;
  - each glibc x86-64 build still misses `register_tm_clones`, which `frame_dummy` reaches by a tail
    jump;
  - static musl still misses 65 assembly functions.
  The 3 extra starts of static musl are `_start`, `_init` and `_fini`. musl's assembly gives them
  NOTYPE symbols, which the FUNC-only ground truth does not count.
- Code addresses stored in data (G24-T2): a relocation that names an executable address from a
  data section (ELF `.rela.dyn`/`.rel.dyn` RELATIVE, IRELATIVE, absolute and `GLOB_DAT` entries;
  PE `.reloc` DIR64 and HIGHLOW base relocations), or a pointer-aligned word of an allocated data
  section that lands on a decoded instruction boundary, seeds a function marked
  `from_data_pointer`, with the evidence `relocation at <place>` or `word at <place>`. A candidate
  inside a known function's blocks or an unwind range does not split it; user data and removed
  starts are skipped. Metadata sections (relocation, symbol and string tables, `.eh_frame`,
  `.gcc_except_table`, `.pdata`/`.xdata`, debug data, ...) are not scanned as pointer tables. The
  scan is capped at 4,096 starts (`analysis.data_pointer_limit`, the analysis is Partial) and
  65,536 pointer entries; a truncated relocation table gives `analysis.data_pointer_incomplete`.
  Mach-O chained fixups are not read (its data is scanned as raw words), and Thumb pointers (the
  low bit set) are not seeded. Tests: `DataPointers.*` (8) and `Incremental.NewDataPointerStartMatchesFull`;
  the fuzz target `fuzz_code_pointers` was smoke-run, not libFuzzed (no clang on the Windows host).
- Tail-call targets (G24-T2, x86, x86-64 and AArch64): a direct unconditional jump, or a
  conditional jump whose fall-through leaves its function too, whose target lies outside every
  known function, seeds the target marked `from_tail_call`, with the jump site
  (`Function::tail_call_site`). The target must be executable decoded code, entered only by
  direct jumps, laid out like a start (after a return, trap, padding or a 16-aligned jump), and
  outside the rest of the jumping function's span; on x86 and x86-64 its own code must keep the
  stack balanced: followed from its entry, it never pops above its entry, writes `rsp` only by a
  constant `add` or `sub`, returns at height zero, and an indirect jump is taken only at zero (a
  shared epilogue that pops the jumper's frame is no function). A jump into a known function, an
  unwind range, user data or a removed start never seeds, and the scan is capped at 1,024 starts
  (`analysis.tail_call_limit`, the analysis is Partial). Tests: `Analysis.*TailCall*`,
  `Analysis.ASharedEpilogueOfTheJumperIsNotAFunction`, `Analysis.ATailTargetEndingInAnIndirectJumpIsAFunction`
  and `Incremental.*TailCall*`. R1 (x86-64, GCC 13.3 on Ubuntu 24.04): the stripped musl-static
  `lua` goes from 113 to 120 Complete and from 65 to 24 missed starts; the unstripped one stays at
  125 Complete; the ratchet passes. The 24 includes `__fstatat`, which the walk refuses because it
  follows the code after a call to `__stack_chk_fail` (a no-return call it cannot yet see on a
  stripped binary).
- Control flow: a function ends where its code jumps to, or falls through into, another function's
  start (not a call to the next instruction); jumps to named PLT import stubs are tail calls
  (`Cfg.*`), recorded as `TailCall` edges (`Cfg.JumpToAnotherFunctionIsATailCall`; a jump into
  code no function starts at stays a `Jump` unless the target is seeded as a tail-call target,
  below). The CFG block bound is one block per decoded instruction, with a floor of 200,000
  (`Cfg.BlockBoundFollowsTheDecodedInstructionCount`). An indirect tail jump (`jmp rax`) is a call
  through its operand (`Ir.IndirectTailJumpCallsItsOperand`).
- Indirect call target records (G21-T6-S2): `ControlFlowGraph::indirect_calls` carries one
  `IndirectCallTargets` record per indirect call site (x86, x86-64 and AArch64), sorted by site, joined
  over the bounded paths from the owning function's entry: on x86/x86-64, a register followed
  backward (memoized, 128-step cap, 16-target `cmov` cap) through `mov`/`movabs` (full-width
  immediate, register copy, non-writable RIP-relative slot, or bounded read-only table load with
  displacement 0), RIP-relative `lea`, and `cmovcc` (unioning both arms without assuming the
  condition; 32-bit `cmov` zero-extends both arms; any unknown, partial-width, writable/RELRO,
  non-code, or capped arm stays incomplete), or a direct `call [base+index*scale]` through a
  bounded table (`cmp` + `ja`/`jae`, displacement 0) whose base is such a constant and whose
  entries are read from a non-writable section. Only a complete record
  (`Single`/`Agreed`) resolves `Call` edges, and only to function starts; an incomplete one
  (`Joined`/`NoInformation`/`Empty`) keeps its lower-bound targets and no edges, and every
  owning function is estimated. Writable sections are never trusted, including PT_GNU_RELRO
  ones: their file bytes are pre-relocation values the reader cannot resolve (the
  `read_only_after_relocation` flag records the segment only). Not proved: a value carried
  across blocks or calls, stack slots, arithmetic results, partial-register definitions,
  vtable-slot shapes beyond a bounded table in a non-writable section, x86-32 beyond the
  same straight-line shapes, and AArch64 indirect calls outside the bounded form (G24-T7): a
  `blr` of a register loaded by `ldr`/`ldrsw` from a table indexed by the register that a
  `cmp`/`b.cond` pair bounds, with the base formed by `adrp`/`add`, `adr` or `mov` after that
  compare. A base formed before the compare, an index wider than the compared register, or an
  index rewritten before the call gives no edge (the call's record is incomplete, so the
  function is estimated). `donkey-cli cfg --json` prints every record.
- Jump tables and literal pools are data (G24-T5): when a table is recovered, the entries its
  dispatch read must be one contiguous block of equal-sized entries (`JumpTable::table_address`,
  `entry_size`), and that range is excluded from decoding like declared data: no instruction is
  decoded from it and no function starts inside it. A table in `.text` is therefore not read as
  code, and the gap-start heuristic cannot seed a function at its bytes. Tested on x86-64 and
  AArch64 fixtures (`Cfg.X86JumpTableInTextIsDataNotCode`, `Cfg.AArch64JumpTableInTextIsDataNotCode`).
  A constant word read through a PC-relative address is data the same way
  (`ControlFlowGraph::literal_pools`): an x86-64 rip-relative memory operand, an AArch64 literal
  load, or a load through a register a `lea`/`adr`/`adrp`/`add`/`mov` set in the same block, with
  the whole word inside the same executable section and not overlapping the reading instruction
  (`Cfg.X86RipRelativeConstantIsDataNotCode`, `Cfg.AArch64LiteralLoadIsDataNotCode`,
  `Cfg.AArch64AdrpRelativeConstantIsDataNotCode`; a `lea` alone proves nothing,
  `Cfg.X86LeaTargetStaysCode`; an unbounded word stays code and is Partial,
  `Cfg.X86UnboundedConstantReferenceStaysCode`). Not done: x86-32 and other architectures, an
  address carried across blocks or calls, and a pointer loaded from memory then dereferenced.
- Import stubs and thunks named (G24-T4): ELF stubs in `.plt` and `.plt.sec` (x86-64 and AArch64,
  BTI entries included) and in x86-64 `.plt.got` are functions named `<import>@plt`; the PLT0 header
  is not named. A `-fno-plt` call through a GLOB_DAT slot and a PE call through an IAT slot are
  named by the import, and a MinGW `jmp *slot` thunk is an import stub named by its import. The
  pseudocode prints such a call by the import's own name when that name is a C identifier
  (`abort();`, valid C); a name that is not (`foo.bar`) prints as before. The function list, call
  graph and xrefs use `abort@plt`. A stub for a function the image defines itself (`free@plt` in
  libc; the relocation's own dynamic symbol is defined) is named the same way but is not an
  import. A function that is only a jump to another function is a thunk named `j_<target>`.
  Tested on committed fixtures built from `tests/fixtures/stubs/stubs.c` (`Analysis.*Stub*`,
  `Analysis.*Thunk*`, `Analysis.GotCallIsNamedByItsImport`, `Analysis.PeIatCallIsNamedByItsImport`,
  `PltStubs.PltGotEntryIsNamedByItsGlobDatSlot`, `cli.*import_stubs*`,
  `cli.decompile_prints_import_calls_by_name`). Not done: AArch64 `.plt.got` entries, Mach-O stubs (no `__stubs` reader), PE
  delay-load imports, and imports by ordinal print as `ordinal_<n>`.
- No-return calls (G24-T3): a call to a name on the fixed list (`abort`, `exit`, `__stack_chk_fail`,
  `__assert_fail`, `longjmp`, `__cxa_throw`, `_Unwind_Resume`, `ExitProcess`, and the rest in
  `src/analysis/no_return.cpp`; not `error`) ends its path when the import is bound to a runtime library:
  on ELF by finding the libraries the dynamic loader would load, in its order (`ElfLoadScope`: ld.so.preload,
  DT_NEEDED breadth first, RPATH/RUNPATH/ld.so.conf/default directories, under `--sysroot`, plus `--library-path`)
  and binding each reference (its symbol version read by a bounded reader, `fuzz_elf_versions`) by glibc's lookup
  rules, and on PE by the import's DLL. An ELF shared library's references bind first in the global scope of
  the program that loads it, so its calls are marked only with that program (`--program`); without it they
  stay unmarked. Its local scope follows glibc's dlopen: a need the program already loaded is that object,
  the executable's DT_RPATH is searched, and DT_SYMBOLIC puts the library first (each checked against glibc's
  loader, `ElfLoadScope.ALibrarys*`, `ElfLoadScope.ASymbolicLibraryLooksItselfUpFirst`). `link` analyses
  each input with its executable as that program; its own import bindings and call reports come from the
  inputs it is given, and it prints no no-return marks. A library that cannot be found before the binding leaves the call
  unmarked (`analysis.no_return_unverified`, and the analysis is Partial). `functions --json` gives each mark
  its reason (`no_return_reason`); an ELF import mark names the bound library and the file it was found in,
  a PE import mark names its DLL. The ELF search models glibc's (`/etc/ld.so.cache`, inherited DT_RPATH,
  hardware-capability subdirectories) and does not read `LD_PRELOAD` or `LD_LIBRARY_PATH`; where it cannot know
  which file the loader takes, the call is not marked. A program whose interpreter is musl's loader
  (`ld-musl-x86_64.so.1`) is walked by musl's rules: its C library names (`libc.so`,
  `libc.musl-x86_64.so.1`, ...) are the loader itself, and other names are searched without the cache, in
  `/etc/ld-musl-x86_64.path` or `/lib`, `/usr/local/lib`, `/usr/lib`; a versioned reference under musl is not
  modelled (`ElfLoadScope.MuslGivesTheCLibraryNamesToItsLoader`, `ElfLoadScope.MuslWithoutItsLoaderBindsNothing`,
  `NoReturn.AMuslProgramsAbortBindsToTheLoader`; checked on Alpine 3.18's musl 1.2.4 sysroot, not on a musl
  system's own loader). Tested against the real loader's binding
  (`Analysis.AVersionedImportBoundToAnEarlierUnversionedDefinitionIsNotMarked`,
  `ElfLoadScope.FindsLibrariesInTheLoadersOrderAndBindsByGlibcRules`). Same-image functions whose
  every path ends in such a call, `ud2` or `hlt` are marked by propagation (8 rounds at most). The CFG gives
  the call no fall-through edge; the IR ends the block with an unreachable return that prints nothing; the
  evaluator stops at the call with `ir.eval_no_return`; a function with no returning path stays Partial.
  Tested: `ElfVersions.*`, `Analysis.*NoReturn*`, `Analysis.PropagationUsesOnlyProvenMarks`,
  `Cfg.NoReturnCallEndsTheBlock`, `Cfg.BytesReachedByAnotherPathStayInTheFunction`, `Ir.NoReturn*`,
  `Ir.ANoReturnBlockIsStructured`, `Ir.AFunctionWithNoReturningPathStaysPartial`,
  `cli.decompile_prints_no_return_call_without_return`, `cli.functions_list_no_return_evidence`. Not
  done: a same-image function is never marked by its name (libc's own `abort`); interposition
  (`LD_PRELOAD`) is assumed absent and recorded as such; AArch64 GOT calls are not bound.
- Calls (G21): a direct call to a same-image integer callee is resolved to its inferred arguments
  and result (x86-64 System V, Win64 and AArch64; Win64 takes rcx, rdx, r8 and r9, the 32-byte
  shadow space before the stack arguments, and the result in rax; a Win64 callee that reads rdx but not rcx stays unresolved, as its parameter order is not the register prefix) when the callee lifts Complete,
  with its own calls resolved the same way up to 8 levels deep (G21-T2: call summaries computed bottom-up
  and cached per image; a recursive callee stays unresolved; corpus `c_call_nested`, a two-level chain,
  is verified at -O0, -O2 and -O3). A callee's integer stack arguments (G21-T3) are passed too when
  every slot it reads is provable: the call reads the caller's stack slots (`[rsp + 8k]` for a call,
  `[rsp + 8 + 8k]` for a tail jump; `[sp + 8k]` on AArch64), from bytes and executed
  (`Ir.CallerOfAFunctionThatReadsAStackArgumentPassesIt`, `Ir.AStackArgumentKeepsTheWidthTheCalleeReads`,
  `Ir.AStackArgumentThroughTheFramePointerIsPassed`, `Ir.AnX86CallPassesItsStackArgumentToTheCallee`,
  `Ir.AnX86TailCallPassesItsStackArgumentToTheCallee`, `Ir.AnAArch64CallPassesItsStackArguments`,
  corpus `c_call_stack`). A callee whose stack argument cannot be proved (its address is taken, it
  is passed on, or a slot is skipped) is not resolved, so its caller is Partial
  (`Ir.ACalleeWithAGapInItsStackArgumentsStaysUnresolved`,
  `Ir.ACalleeThatTruncatesAStackAddressStaysUnresolved`,
  `Ir.VerifierAcceptsAStackSlotArgumentAndRejectsAnotherMemoryArgument`,
  `cli.decompile_lea_stack_argument_caller_is_partial`, and the through-a-conditional-move and
  store-and-reload cases). Floating-point arguments (G01) and structures by value are not passed.
  The clobber check and the callee write set are
  tested (`Ir.CallCarries*`, `Ir.CallerSaved*`, `Ir.DirectCallTo*`, `Ir.Win64*` for the Microsoft
  x64 argument order, the shadow space before the stack arguments, and a tail call's slot). The call-heavy corpus functions
  (`c_call_*`, `c_call_stack` with stack arguments included) are exercised at -O0, -O2, -O3 and
  -O3-x86-64-v2 (48 vectors each): `c_call_nested` is asserted Complete on System V, every
  `c_call_*` on AArch64, and every `c_call_*` on Win64 (MinGW-w64 GCC). The
  CLI test `cli.decompile_prints_call_arguments` shows a call with its arguments.
- Variadic arguments (G21-T4): a call through an import stub with a library prototype of a
  printf- or scanf-family function (`printf`, `fprintf`, `snprintf`, `dprintf`, `syslog`, `err`,
  `warn` and the glibc `__*_chk` forms; `scanf`, `fscanf`, `sscanf` and the glibc `__isoc99_*` and
  `__scanf_chk` forms) takes the integer arguments its constant format string names, after the
  prototype's fixed parameters, in the next System V integer registers (x86-64 only, like the
  prototype path). Every scanf conversion stores through a pointer, so its arguments are 8 bytes
  wide, a field width reads nothing and `%*` suppresses the store. The format address is the value
  the format register holds in the block (`lea`, a move, an add of a constant), and its bytes come
  from the loaded file. Not done: floating-point arguments (G01), stack arguments past the sixth
  register (G21-T3), a format from another block or from memory, the wide-character format
  families, AArch64 and Win64. The caller of an import stays Partial. Tested: `FormatString.*` and
  `Ir.Variadic*`.
- C library calls (G21-T7): on x86-64 and AArch64, a call of an import shown to bind to the C library (the
  G24-T3 load scope on ELF, with `--program` for a shared library; a C runtime DLL on PE) to
  `strlen`, `strnlen`, `memchr`, `memrchr`, `rawmemchr`, `strchr`, `strchrnul`, `strrchr`, `strspn`,
  `strcspn`, `strpbrk`, `strstr`, `strcpy`, `stpcpy`, `strncpy`, `stpncpy`, `strlcpy`, `strcat`,
  `strncat`, `strlcat`, `memcpy`, `mempcpy`, `memmove` or `memset` carries the function's prototype,
  and the interpreter runs an executable model of it (overlapping copies/concats and non-ASCII char
  searches stop with `ir.eval_model`). Every model is compared with the host C library (or exact
  POSIX/GNU/BSD specification where the host lacks the function) on random inputs
  (`LibcModels.AgreeWithTheHostCLibrary`). Under GCC 13.3 on Linux x86-64, all 44 `c_lib_*`
  corpus results are Complete and verified (48 vectors each), `c_lib_memcpy_sum`'s zeroing `xor`
  after the call included. On AArch64 the arguments are in `x0`-`x2` (an `int` in `w0`-`w2`) and the
  result in `x0`, and the call clobbers every caller-saved register and `x30`; under GCC 13.3 on Linux
  AArch64 (`qemu-aarch64`), all 33 `c_lib_*` results (-O0, -O2, -O3) are Complete and verified.
  The six added ISO C string models (`strpbrk`, `strstr`, `strcpy`, `strncpy`, `strcat`, `strncat`)
  and the eight added POSIX/GNU/BSD models (`mempcpy`, `memrchr`, `rawmemchr`, `stpcpy`, `stpncpy`,
  `strchrnul`, `strlcpy`, `strlcat`) have no corpus function or R1 re-measurement yet; calls of
  imports beyond these twenty-four exact models and the three sign-only comparison models (`strcmp`,
  `strncmp`, `memcmp`) stay Partial.
  Not tested on Windows, macOS (Mach-O imports are not bound) or FreeBSD hosts.
- Calls that do not return (G21-T5): on x86-64 and AArch64, a call or tail call of an import bound to its
  runtime library as no-return (G24-T3) whose C prototype is fixed (`abort`, `__stack_chk_fail`,
  `__chk_fail`, `__cxa_rethrow`, `__cxa_bad_cast`, `__cxa_bad_typeid`, `std::terminate`, `exit`, `_exit`,
  `_Exit`, `quick_exit`, `__fortify_fail`, `__assert_fail`) carries the prototype's arguments and no
  result, ends its path, and no longer keeps its caller Partial. The paths that return are compared as
  before; a function with none stays Partial. Unit-tested from bytes on both architectures
  (`Ir.ACallOfStackChkFailEndsThePathAndLeavesTheCallerComplete`, `Ir.ACallOfExitCarriesItsStatus`,
  `Ir.ANoReturnCallWithoutAPrototypeStaysPartial`, `Ir.ANoReturnMarkGivenByTheCallerHasNoPrototype`).
  No corpus function calls one yet, so none is executed through such a call.
- Structuring (goal 8): a statement-printing bug in the conditional emitter is fixed (defect 5 in
  `docs/AUDIT.md`; the printed-statement guard is `DecompilerCorpus.EveryKeptStatementIsPrinted`).
  Post-dominators, a dominator-tree fallback structurer, bounded copies of return blocks and node
  splitting of irreducible functions, and a loop a split leaves with two entries copied when its
  body is small (`Ir.*Fallback*`, `Ir.*PostDominator*`, `Ir.*Split*`, `Ir.*SecondEntry*`).
- Measured on a fixed list of 1,986 system-binary functions (`tools/audit/`, `docs/AUDIT.md`): 0
  InvalidIR and 0 Unsupported, 177 Complete (8.9%; 184 before the fs/gs fix, 7 of them wrong); before G04-T5, 985 labelled (49.6%, under the 52% bar).
- Structuring (G04-T5): on the same 1,986 functions no function is printed as labelled
  blocks (985 before G04-T5). 1,073 print without a goto and 913 with gotos (13,758 in all, 15,712
  on `main` before W1b copied small blocks in place of gotos and printed two tests as one `&&` or `||`
  condition; the largest function has 385). Every printed
  structure is checked edge by edge against the IR before it is shown (no candidate was refused on the
  sample). Under the default goto-reduction rules, interior switch-case branches targeting the switch's join block also fold into `break;` (`GotoSwitchBreak.*`, synthetic fixtures; the 1,986-function sample was not re-measured for it, and remaining non-join/cross-region gotos stay open). The default rules also copy a chain of up to four small blocks ending at a return, at most eight copied statements, and recover the join of an `if` or `switch` with a returning arm (synthetic evidence only; the sample was not re-measured). The gotos are the open part: most go to a block that is already printed (shared joins and
  short-circuit conditions; `docs/AUDIT.md`, W1 and W1b).
- Not done: calls of imports beyond the sixteen exact C library models and the three sign-only comparison models (Partial); calls to other images;
  Win64 calls with floating-point arguments or results (integer arguments are carried, `Ir.Win64CallCarriesFourRegisterArguments`; a callee with floating-point arguments or a floating-point result stays unresolved, `Ir.Win64CalleeWithFloatingPointArgumentsStaysUnresolved`, `Ir.Win64CalleeReturningInXmm0StaysUnresolved`); .xdata and ARM64
  unwind; structured output without gotos for the 913 functions that G04-T5 prints with gotos.

| Platform | Packages | Desktop app | CLI | Native debugger |
|---|---|---|---|---|
| Linux x86_64 | .deb .rpm .tar.gz | yes | yes | yes (ptrace) |
| Linux arm64 | .deb .rpm .tar.gz | yes | yes | yes (ptrace) |
| macOS arm64 (11+) | .dmg .zip | yes | yes | partial (Mach task ports + BSD ptrace, x86-64/AArch64; G14-T3 — macos-15 CI runs the applicable test subset under `sudo`, because `task_for_pid` needs the `com.apple.security.cs.debugger` entitlement or root: `NativeDebug.*`, `DebugController.*`, `cli.debug_native*` and the screenshot script's debugger section. The headless job passes it; the package job runs the same two passes, with that run's evidence pending). **Known gap:** a breakpoint hit in a created thread of the target process is not reported on macOS (no ptrace stop arrives), so `NativeDebug.BreakpointInACreatedThreadStopsTheProcessOnThatThread` (which runs `debuggee thread`) is skipped. Separately, `DebugController.RunsARealTargetWithoutBlockingTheCaller` runs the default main-thread `debuggee` fixture (not a created target thread) while driving the adapter on the debugger's `DebugController` worker thread instead of the caller thread; it is also skipped on macOS (its comment cites no breakpoint stop while the controller runs the target from that worker thread, which is distinct from a breakpoint in a created target thread; `DebugController.NeverPublishesRegistersWhileTheTargetRuns`, which sets no breakpoints, is not skipped). `RefusedAttach...` skips as root, and `AttachAndDetachLeaveTheProcessRunning` is registered on Linux only. The CLI `--break` JSON test uses the fixture's default main-thread loop and runs in that pass. Main-thread breakpoints driven directly through the adapter or CLI are the supported path. |
| Windows x86_64 | setup .exe, .zip | yes | yes | yes (Win32 debug API) |
| Windows arm64 | setup .exe, .zip | yes | yes | partial (Win32 debug API, ARM64 `CONTEXT`; G14-T4 - the `package.yml` windows arm64 job on windows-11-arm builds and runs the `NativeDebug` suite; evidence pending that run) |

Package installation, running and removal are checked by
`.github/workflows/package.yml`: Ubuntu 22.04/24.04, Debian 12, Fedora 41 and
Arch Linux (x86_64 only) for Linux; NSIS silent install/uninstall on
Windows; DMG mount and `lipo`/`codesign` checks on macOS. FreeBSD is not a
target (dropped 2026-12-07). Where a platform has no native debugger, the debugger
panel and `donkey-cli debug` say so; nothing is simulated.

## Formats

| Format | Read | Symbols | DWARF |
|---|---|---|---|
| ELF 32/64, LE/BE | headers, segments, sections | .symtab, .dynsym (ARM mapping symbols become Thumb mode hints) | DWARF 2-5, 32/64-bit; zlib- and zstd-compressed sections read (`inflate` and `zstd_decompress`, checked against zlib and the zstd library); split DWARF reported Unsupported; separate debug files found by build-id or debuglink |
| PE32 / PE32+ | headers, sections (long names via COFF string table) | exports, imports, COFF symbols | MinGW-style DWARF in PE sections. PDB files are read separately (PDB row). |
| Mach-O 32/64, universal | load commands (LC_UUID is read), segments, slices; one image out of a dyld shared cache by exact path or `#index` (`--dyld-image`, listed by `donkey-cli dyld list`), parsed over the mapped cache with its segments validated against the cache mappings — a cache without a selector is refused, never read raw; a Mach-O kernel collection opens as one kernel image | symtab | `__DWARF` sections when present. A `.dSYM` bundle beside the executable is found by its UUID, and `donkey-cli debuginfo --debug-file` checks a named file the same way. Tested with `ld64.lld` and `llvm-dsymutil` output on Linux (`cli.debuginfo_dsym`, `SeparateDebug.DsymFindsTheBundleWhoseUuidMatches`); checked against Apple's `dsymutil` on macOS CI (`cli.debuginfo_json`). The dyld cache path is tested on the synthetic hand-built fixture in `tests/fixtures/dyld_cache/` only (`DyldCache.*`, `cli.dyld_list`, `cli.dyld_image_info`); no real cache has been tested. Slide info is reported, not applied (the opened image is then partial), sibling subcache files are listed but not opened, and per-kext extraction from a kernel collection's prelink text is not done |
| ELF relocatable (`ET_REL`, `.o`) | laid out and linked as one image: x86-64 and AArch64 common relocations, GOT forms, COMMON symbols, x86-64 local-exec, initial-exec, global-dynamic and local-dynamic TLS, and AArch64 local-exec, initial-exec and TLSDESC (the dynamic sequences are relaxed to the static offsets as `ld` relaxes them, when the variable is defined in the object); AArch64 `-mtls-dialect=trad` DTPREL forms and the TP-relative load/store forms are reported, not applied | — | — |
| PDB 7.00 (`pdb.h`) | procedures and code sizes, global data, struct/class/union/enum names and sizes, the instance fields of complete structs with their offsets, base classes with their offsets, vfptrs and vftable shapes, member functions, pointers, arrays, const/volatile and procedures with their parameters, sections, modules, PDB GUID and age. Mapped into the type store (`types_from_pdb`) with enumerators, base subobjects, vfptrs and method prototypes; a class with a virtual base class is reported and left out, because its offset is not fixed. `LF_DERIVED` lists are read, but no fixture contains one. Checked with the MSVC C++ fixture `tests/fixtures/pdb/cxx` (`PdbReader.ReadsCppClassesWithBasesVftablesAndMethods`, `PdbTypes.MapsCppClassLayoutsWithTheirBases`). Not line information | — | — |
| ELF core (`ET_CORE`) | threads with x86-64 registers, process name, file mappings (`donkey-cli core`); memory is the PT_LOAD segments | — | — |
| Windows minidump (`MDMP`) | architecture, exception, threads with x86-64 (including `eflags`), ARM64 (`x0`-`x28`, `fp`, `lr`, `sp`, `pc`, `cpsr`) and x86 (`edi`, `esi`, `ebx`, `edx`, `ecx`, `eax`, `ebp`, `eip`, `eflags`, `esp`) registers, modules with UTF-16 names, memory ranges read by address (`donkey-cli core`, `read_minidump_memory`). Checked against synthetic files following Microsoft's documented layout only; not yet against a dump written by Windows. Architectures beyond x86-64, ARM64 and x86: threads without registers, reported partial | — | — |
| Raw | with explicit `--arch --base --entry`; or placed by a user memory map (`--memory-map`/`--fwmap`: regions, file slices, optional `entry`, and an optional Cortex-M `vector-table` that is validated — initial SP aligned inside writable RAM, odd in-image reset handler becomes the entry, later odd in-image words become handler symbols) | — unless a user-supplied CMSIS-SVD file (`--svd`) labels registers (Object symbols at peripheral base + offset) and vector-table handlers by interrupt name, recorded in `format_detail` as from the user-supplied SVD and never affecting completeness | — |
| Firmware limits | Thumb lifting is G13 and not done, so a mapped Cortex-M image is loadable, validated and entry-correct but its code does not thereby decompile. The SVD reader is a bounded subset (peripherals, `derivedFrom`, registers, fields, interrupts; caps 4,096 peripherals / 65,536 registers / 128-byte names, depth 32, five predefined entities only, CDATA refused): `enumeratedValues`, `dim`/`dimIndex` expansion, clusters and `alternateRegister` are not read. Tested on the hand-written synthetic fixture in `tests/fixtures/firmware/` only (`FirmwareMap.*`, `VectorTable.*`, `Svd.*`, `cli.firmware_memory_map_loads`, `cli.svd_marks_register_symbols`); no real firmware or vendor SVD has been tested, and none is bundled | | |

`symserver.h` builds symbol-server (SymSrv) and debuginfod URLs and cache paths from a PDB or build identifier. It is library code only and performs no network I/O: nothing downloads a file.

## Several images (`donkey-cli link`, `project link`)

| Feature | Done | Not done | Evidence |
|---|---|---|---|
| Import binding (ELF and PE) | Each import is bound to the first linked image, in link order, that exports its name and is a library the importer names: on ELF DT_NEEDED against DT_SONAME or file name, on PE the import descriptor's DLL name against the provider's file name. Unbound imports are counted and listed | Mach-O bindings; ordinal imports; forwarded exports | `Link.*`, `cli.link_binds_imports_to_needed_libraries`, `cli.link_binds_pe_imports_by_dll`, `cli.project_link_*` |
| Calls across images (ELF and PE) | Calls and jumps through a PLT stub (x86-64 and AArch64, including BTI stubs), on x86-64 a call that reads a GOT slot directly (`call *slot(%rip)`, as `-fno-plt` code makes), and on PE a call that reads an IAT slot or calls a MinGW import thunk are bound to the export. A function the image defines itself is never listed as an import | Calls through a register loaded from a GOT slot first; imports used as data pointers; AArch64 GOT calls; Mach-O stub calls | `LinkCalls.*`, `PltStubs*`, `GotSlots.*`, `cli.link_reports_calls_through_plt_stubs`, `cli.link_reports_calls_through_got_slots`, `cli.link_reports_calls_through_iat_slots`, `cli.link_reports_calls_through_import_thunks` |
| Function matching between two images (`donkey-cli diff <old> <new> [--json]`, `diff_images`, G28-T1) | Masked byte hash first (x86 address forms proven from the encoded bytes: direct branch/call rel8/rel32, RIP-relative disp32 with no following immediate, trailing `mov`/`movabs` immediates in mapped range; an empty mask on other architectures, so AArch64 matches exact bytes here; the hash key is verified by a full masked-byte comparison and the in-extent targets must agree as offsets from the function start, while external targets stay masked, so functions differing only in an external callee report `identical` by `masked_hash`), then a canonical instruction fingerprint (structured operands, address positions tokenised as `addr` outside the extent and `addr@<offset>` inside it), then call-graph/CFG structure iterated to a fixpoint on a dirty-group worklist under a total candidate-evaluation budget (mutual unique candidates pair as `changed`; exhausting the budget leaves the rest unpaired and marks the result partial); thunks follow their paired targets. Import stubs are never paired, ambiguity is terminal at every stage, and architectures, bit widths and endianness must match (`diff.architecture`). On the Windows/MinGW corpus pair: 40 identical, 4 matched, 1 changed, the identical twins ambiguous, 1 added, 1 removed | No desktop view (G28-T3); the fingerprint needs structured operand detail; function extents are estimates and are reported as such (`extent_estimated`) | `Diff.*`, `cli.diff_corpus_pair_json`, `cli.diff_corpus_pair_added`, `cli.diff_corpus_pair_added_removed`, `cli.diff_refuses_an_architecture_mismatch` |
| Carrying work to a new build (`donkey-cli project carry <db> <old-image-id> <new-image-id> [--apply] [--json]`, `carry_annotations`, G28-T2) | Both images must already be in the one project, their files must still match the recorded SHA-256 (`project.image_changed`), and the ids must differ (`diff.same_image`). Renames and start comments/bookmarks carry for identical/matched/changed pairs; interior comments/bookmarks, local names (key verbatim) and DataSlot type applications carry only for identical pairs (by offset); a FunctionPrototype application at a paired start follows the pairing and is written with source User (replacing a library application there). Function/code/data annotations never carry. Ambiguous, removed and unpaired items are listed as skipped with a reason. A dry run (the default) writes nothing; `--apply` writes in one transaction, so a failure rolls back every write. An existing different user value (or non-library type application) at a target is a conflict and is kept; an identical value already present is skipped, so a re-apply changes nothing. The JSON report (carried/skipped/conflicts with per-kind counts, old/new keys, match status and evidence, and both images' ids, paths and SHA-256s) is the provenance record; the schema is unchanged (v9) | No durable in-database provenance (a schema v10 column is a named future task); no carrying into a different project; no desktop view (G28-T3) | `DiffCarry.*`, `cli.project_carry_dry_run_json`, `cli.project_carry_applies_and_reports`, `cli.project_carry_refuses_a_changed_file` |
| Open annotation interchange (`donkey-cli project export-annotations <db> <image-id> <out.json> [--json]`, `project import-annotations <db> <image-id> <in.json> [--apply] [--json]`, #257 Slice 1) | Deterministic, sorted, Git-diffable `donkey.annotations.v1` JSON export/import of everything `Project` stores for an image: image metadata (path, SHA-256, format, architecture, bits, image base, entry point, file size), annotations (rename, comment, bookmark, function, code, data), local names, local types, type library metadata records, the type store, and type applications with provenance. Strict bounded parser (`parse_annotations_json`, no file I/O, `donkey/core/checked.h` arithmetic, RFC 8259 via `parse_json`, size/depth/node/count caps, exact keys/types/hex addresses, duplicate/NUL/overflow/dangling-ref refusals). Import is dry-run by default; `--apply` commits inside one `Project::write_transaction` with full rollback on error (`Project::replace_types` joins an active transaction). SHA-256 mismatch is refused (`interchange.sha256_mismatch`). Existing different annotations, local names, local types and type applications are reported under `conflicts` and never overwritten; structurally equal types reuse their `TypeId` and colliding distinct types remap to fresh ids; unloaded type library records are reported under `rejected` and never fabricated (schema unchanged at v10) | SARIF 2.1.0 export/import, Ghidra XML interchange, desktop Import/Export menu actions, staged byte patches (not stored in `Project`), and a `fuzz_annotations_json` libFuzzer target remain TODO under #257 | `Interchange.*`, `cli.project_annotations_roundtrip` |
| External debugger symbol export (#280) | Deterministic little-endian ELF64 (`export_elf64_symbols`: x86-64, AArch64, RV64, MIPS64, PPC64) and ELF32 (`export_elf32_symbols`: x86, ARM, MIPS32, PPC32, explicit `options`) relocatable `ET_REL` symbol objects with base-relative offsets, sanitized names and provenance records for GDB/LLDB `add-symbol-file` | CLI `project export-symbols` wiring (#299), big-endian ELF output, PDB/WinDbg symbol export, and live debugger stack-trace round-trip test | `SymbolExport.*` |

The project does not store the cross-image results: `project link` recomputes them from the saved
files, and refuses a file whose SHA-256 has changed.

## C++ symbol names

| Scheme | Demangler | Checked against | Not covered (reported Unsupported, never guessed) |
|---|---|---|---|
| Itanium (`_Z`) | `demangle_itanium` (G10-T1, partial) | 502 of 512 `c++filt` corpus names match; 10 are Unsupported | expression template arguments, generic lambdas |
| MSVC (`?`, x64 `__cdecl`) | `demangle_msvc` (G10-T2, partial) | 87 of 95 `llvm-undname` corpus names match exactly; 8 are Unsupported | templates, arrays, string literals, vftables, dynamic initialisers, function and member pointers, 32-bit forms and other calling conventions |
| Rust legacy (`_ZN...E` with hash element) and v0 (`_R`, RFC 2603) | `demangle_rust` (G25-T2, partial) | 218 of 218 `rustfilt` corpus names match exactly (109 legacy, 109 v0, no recorded residual; `tests/fixtures/rust/PROVENANCE.md`) | versioned v0 names, `$` vendor suffixes, const arguments of float/unit/never or non-basic types, legacy names without the strict 17-byte hash form; a legacy name whose last element is a 16-hex-digit `h` element is read as Rust, so an Itanium name spelled that way would be too |
| Swift (`$s`/`$S`) | `demangle_swift` (G25-T4, partial) | 50 of 50 recorded corpus names match (18 transcribed from swiftlang/swift `manglings.txt`, 32 constructed from the ABI Mangling document; **not verified against a local `swift demangle`** — no Swift toolchain on the generating host; `tests/fixtures/swift/PROVENANCE.md`) | the `_T` mangling, type-metadata and thunk globals, extensions, closures, associated types, word substitutions and Punycode, operator identifiers, nested bound-generic levels, consecutive substitution lists, generic requirements other than protocol requirements |
| Objective-C runtime metadata (Mach-O) | `read_objc_of_image` (G25-T3, partial) | Synthetic hand-built fixtures (`tests/fixtures/objc/PROVENANCE.md`): 2 classes, 8 methods, 1 category and 10 selrefs read identically from absolute (x86_64) and relative (arm64) method lists, seeding `-[Class selector]`/`+[Class selector]`/`-[Class(Category) selector]` functions in stripped images (`Objc.*`, `Analysis.Objc*`, `cli.functions_objc_json`, `cli.xrefs_objc_selref_json`); a direct call to a named `objc_msgSend` stub whose selector register provably loaded a selref slot in the same block gets a data xref to the slot (`Analysis.ObjcMsgSendCallsGetSelectorXrefs`, `Analysis.ObjcMsgSendAssociationNeedsObjcMetadata`, `cli.xrefs_objc_msgsend_json`; proven, copied, wrong-register, clobbered and non-selref cases); **not verified against `llvm-objdump --objc-meta-data`** — no `llvm-objdump` on the generating host | chained-fixup images and MH_OBJECT refused whole (`objc.chained_fixups`/`objc.object_file`); a category on a class not in the class list is skipped and counted (orphan, analysis Partial); protocols and `__objc_nlclslist` not walked; selector association only for direct calls to a stub Donkey can name (Mach-O `__stubs` naming is G15 TODO): no `objc_msgSendSuper` family (the plan names only `objc_msgSend`), no indirect GOT/lazy-pointer calls, no cross-block or stack-spilled selector loads, and no receiver-to-method `imp` xref; no 32-bit fixture |

`donkey-cli info` shows the demangled form of Rust, Itanium, MSVC and Swift exports (the `demangled` JSON field, and the name in brackets in the human output); the raw name is always kept. Rust is tried before Itanium, because a legacy Rust name is also `_Z`-prefixed; Swift is tried last. The desktop app shows the readable form of a function's symbol in the Functions list, the call graph, the disassembly call-target column, the decompiler header and the debugger's stack frames, with the raw symbol as a tooltip (`ui.script_readable_names`, on the hierarchy fixture). The decompiler's pseudocode body keeps the symbols as C identifiers (a virtual call's proven vtable slot is a comment, not an identifier: `/* vtable slot: Square::area() const */`). Its Classes window lists the classes of the image's C++ RTTI with their direct bases, vtable address and slot count (`ui.script_classes`, on the ELF hierarchy fixture: Itanium; the MSVC display has no UI test).

| MSVC RTTI and vtables (x86 and x64 PE) | `read_msvc_rtti` (G10-T3, partial) | The x64 fixture `tests/fixtures/rtti/msvc/hierarchy.exe` (clang 18 for the MSVC target, linked with LLD; see its PROVENANCE.md). The class names, the direct bases (a three-level chain, so an indirect base is not listed), the vtable groups and the slot counts are checked against the source (`RttiMsvc.*`). The COL-to-vtable reference is checked against the file bytes. `find_rtti_slot` finds a slot by address (`RttiSlot.FindsAnMsvcSlotThatHasNoSymbol`). Virtual bases are marked apart from plain bases on `hierarchy_virtual.exe` (`RttiMsvc.VirtualBasesComeFromTheVirtualBaseTable`, from the source's `Diamond : Left, Right` sharing a virtual `Base`). The x86 build `hierarchy_x86.exe` reads the same graph with 4-byte pointers (`RttiMsvc.ReadsTheClassesOfAnX86PeImage`). The decompiler names a virtual call through a proven slot, keeping it indirect, on `virtual_call.exe` (`VtableCall.NamesAnMsvcVirtualCallWhoseVptrIsWrittenInTheFunction`, `cli.decompile_names_vtable_call`); x86-32 names none (`VtableCall.DoesNotNameCallsOnX86`, `cli.decompile_no_vtable_names_on_x86`) | class names that are templates or use special characters (reported, not shown); the names of the slots (no PDB symbols; they print as `Class::vtable[N]`); the virtual base table's offsets (a virtual base is marked, its runtime offset is not computed); a call site through a vtable whose vptr is written by a constructor call that is not inlined (the constructor is not summarised, so nothing is named) |

| Itanium RTTI and vtables (ELF) | Reader | Checked against | Not covered |
|---|---|---|---|
| x86-64 and AArch64, PIE and non-PIE | `read_itanium_rtti` (G10-T3, partial) | `gdb` on the x86-64 non-PIE fixture: vtable slots, typeinfo bases and offsets-to-top match; the PIE build gives the same graph. AArch64 builds of the same source (`aarch64-linux-gnu-g++`, PIE and non-PIE) give the same graph and name the pure-virtual slot through its PLT stub. A virtual call through a proven slot is named and stays indirect; on the hierarchy fixture the intervening `Lone::ping()` call may write the vptr cells, so none is named there (`VtableCall.AnInterveningCallStopsTheNamingOnTheAArch64HierarchyFixture`) | Only the 16-byte PLT entry form is decoded for AArch64 (a BTI-prefixed entry stays unnamed and reports `rtti.plt_unnamed`); AArch64 is not run in CI; the virtual-base flag of a `__vmi_class_type_info` base entry is not read (no ELF fixture has virtual inheritance); a vptr that a constructor call (not inlined) writes is not followed |

## Instruction sets

| ISA | Decode (Capstone 5) | CFG, xrefs | Lifter / decompiler | Jump tables | Debugger |
|---|---|---|---|---|---|
| x86-64 | yes | yes | integer subset and scalar SSE (`ss`/`sd`): see the corpora below | yes, absolute and PC-relative tables, including `sub`-based bounds checks | Linux, Windows |
| x86-32 | yes | yes | smaller subset (cdecl stack arguments are not recovered) | yes | no |
| AArch64 | yes | yes, with ADRP folding | integer subset and scalar floating point (`s` and `d` registers): see the corpora below | yes for the GCC and Clang forms; other shapes are reported as unresolved indirect branches | Linux; macOS (partial, G14-T3; the applicable native debugger subset passes on macos-15 under `sudo`, package-job evidence pending; worker-thread breakpoints are not reported) |
| 32-bit ARM (A32 and Thumb) | yes, little-endian; A32 matches llvm-objdump on the test image (55 instructions). Thumb (16- and 32-bit) decodes, and the state is chosen per address from ELF mapping symbols ($t/$a/$x/$d), the entry point's low bit and Thumb function symbols (`DecodeIsa.ThumbSixteenAndThirtyTwoBitFormsDecode`, `DecodeIsa.ElfMappingSymbolsSelectTheArmStatePerRange`, `DecodeIsa.ElfEntryPointLowBitSelectsThumb`, `DecodeIsa.ElfThumbFunctionSymbolKeepsItsRealAddress`). `.ARM.attributes` is not read, and a Mach-O, PE or raw ARM image without these hints decodes as A32 | not measured | Unsupported (`lift.unsupported_architecture`) | no | no |
| RISC-V 64 (RV64GC) | yes, little-endian; matches llvm-objdump on the test image (56 instructions, compressed included) | not measured | Unsupported (`lift.unsupported_architecture`) | no | no |
| MIPS32 (little- and big-endian) | yes; matches llvm-objdump on both byte orders of the test image (23 instructions each). The CFG keeps each branch's, call's and return's delay slot in its block, and the fall-through starts after it (`DecodeIsa.MipsDelaySlotsStayWithTheirBranchesInTheGraph`). Branch-likely forms (`beql` and kin) run their slot only when taken, which is not modelled: the graph is Partial with `analysis.mips_branch_likely`. microMIPS and MIPS16 images (their e_flags) are refused as Unknown with `elf.mips_isa_extension`; they are not read as MIPS32. 64-bit MIPS is decoded in its 64-bit mode and matches llvm-objdump on the test image (27 instructions, the padding excluded) | yes for the test image, with no unmodelled branch form; not checked against another disassembler's CFG | Unsupported (`lift.unsupported_architecture`) | no | no |
| PowerPC32 (big- and little-endian) | yes; matches llvm-objdump on both byte orders of the test image (25 instructions each). VLE (variable-length) code is not detected and is read as 32-bit PowerPC. 64-bit PowerPC is decoded in its 64-bit mode and matches llvm-objdump on the test image (31 instructions) | not measured | Unsupported (`lift.unsupported_architecture`) | no | no |

## Real programs (R1, G20)

R1 is the reference corpus of real programs (`tools/r1/README.md`): zlib 1.3.1, Lua 5.4.7 and SQLite 3.46.1,
built by `tools/r1/build.cmake` on Ubuntu 24.04 with GCC 13.3 and the distribution defaults. There are 13
builds, at -O0 and -O2, for x86-64 and AArch64, plus a static `lua` linked with musl 1.2.4; each is also kept
as a stripped copy. Every function was decompiled, not a sample, with `tools/r1/decompile.cmake`
(`donkey-cli decompile --json --no-pseudocode`), and counted with `donkey-r1 measure` (G20-T2). The decompiler
was that of `main` at `3530b46` (after the init and fini seeds of G24 and the Mach-O header fix); the change that
adds the measurement adds JSON fields only. The AArch64 counts and the table below are measured again with AArch64
call resolution (G21-T1/T2 for AAPCS64), then with the C library models on AArch64 (G21-T7 for AAPCS64); the
x86-64 counts and the starts did not change. The AArch64 builds are decompiled with `--sysroot
/usr/aarch64-linux-gnu`, the glibc they were linked against (Ubuntu's `libc6-arm64-cross`, named in
`tools/r1/r1.json`), so their imports bind as that system's loader would bind them (G24-T3).

These are counted results, not verified ones: a Complete function here has not been executed. The execution
comparison on R1 is G20-T4.

No run stopped at an analysis limit (`measure` refuses such an output, which may miss functions). The analysis
of every `libz.so` build is Partial for one reason, `analysis.no_return_unverified`: which library an import binds
to, and so whether it returns, cannot be shown for a shared library without the program that loads it (G24-T3).
Before the AArch64 builds were given their sysroot, their analysis was Partial for the same reason. That diagnostic leaves
function discovery whole. `measure` marks a binary whose analysis gave any other diagnostic (an unreadable
`.eh_frame`, `.pdata`, start table or init array, for example) as one whose starts may be missing; no R1 binary
is marked.

The counts are ratcheted (G20-T3). `tools/r1/baseline.json` records, for each binary, Complete, Unsupported,
InvalidIR, errors and the missed starts of the stripped copies. The `r1` CI job measures R1 again on every push
and pull request. It fails when any of these gets worse than the base commit's baseline (`R1Ratchet.*`, and
`tools/r1/ci-check.sh` on both of its paths, run locally).

Unstripped builds, totals:

- x86-64: 1,349 of 8,406 functions are Complete (16.0%). It was 1,323 before sign-only models for strcmp,
  strncmp and memcmp (G21-T7; a caller that only tests the result against zero), 1,273 before the stack-protector canary
  (`fs:0x28`, ELF) was modelled as one opaque value (G21-T8), and 1,269 before calls of no-return imports
  stopped keeping their callers Partial (G21-T5).
- AArch64: 1,182 of 7,450 functions are Complete (15.9%). It was 839 (11.3%) before AArch64 calls to
  same-image callees resolved (G21-T1/T2 for AAPCS64, measured on `main` at `c655bdf` with that change),
  1,086 (14.6%) before the C library models applied on AArch64 (G21-T7 for AAPCS64), and 1,130 (15.2%)
  before G21-T5.
- No function is Unsupported or InvalidIR, and no run failed.
- Every Partial function of an unstripped build names at least one reason. One Partial function of the stripped
  static musl build names none.

Stripped builds, against the function symbols of their unstripped twins (`STT_FUNC` and `STT_GNU_IFUNC`):

- 14,816 of 14,887 starts are found.
- The 71 missed starts:
  - each glibc x86-64 build misses `register_tm_clones`, which `frame_dummy` reaches by a tail jump (6 builds);
  - the glibc AArch64 builds miss none;
  - static musl misses 65 assembly functions that have no unwind entry.
- 966 further starts found are import stubs (`.plt`, `.plt.sec`, `.plt.got`), which have no symbol.
- 3 extra starts are found, all in static musl: `_start`, `_init` and `_fini`, whose symbols musl's assembly
  makes `NOTYPE`, so the `FUNC`-only ground truth does not count them.

| Binary | Functions | Complete | Partial | Unsupported or InvalidIR | Partial, no reason | Starts found (stripped) |
|---|---|---|---|---|---|---|
| `libz-x86_64-glibc-O0.so` | 207 | 58 | 149 | 0 | 0 |  |
| `libz-x86_64-glibc-O0.so.stripped` | 206 | 58 | 148 | 0 | 0 | 157 of 158 (1 missed; 49 stubs, 0 extra) |
| `libz-x86_64-glibc-O2.so` | 185 | 40 | 145 | 0 | 0 |  |
| `libz-x86_64-glibc-O2.so.stripped` | 184 | 40 | 144 | 0 | 0 | 135 of 136 (1 missed; 49 stubs, 0 extra) |
| `libz-aarch64-glibc-O0.so` | 208 | 58 | 150 | 0 | 0 |  |
| `libz-aarch64-glibc-O0.so.stripped` | 208 | 58 | 150 | 0 | 0 | 159 of 159 (0 missed; 49 stubs, 0 extra) |
| `libz-aarch64-glibc-O2.so` | 186 | 31 | 155 | 0 | 0 |  |
| `libz-aarch64-glibc-O2.so.stripped` | 186 | 31 | 155 | 0 | 0 | 137 of 137 (0 missed; 49 stubs, 0 extra) |
| `lua-x86_64-glibc-O0` | 1178 | 181 | 997 | 0 | 0 |  |
| `lua-x86_64-glibc-O0.stripped` | 1177 | 181 | 996 | 0 | 0 | 1086 of 1087 (1 missed; 91 stubs, 0 extra) |
| `lua-x86_64-glibc-O2` | 794 | 80 | 714 | 0 | 0 |  |
| `lua-x86_64-glibc-O2.stripped` | 793 | 80 | 713 | 0 | 0 | 703 of 704 (1 missed; 90 stubs, 0 extra) |
| `lua-aarch64-glibc-O0` | 1180 | 191 | 989 | 0 | 0 |  |
| `lua-aarch64-glibc-O0.stripped` | 1180 | 191 | 989 | 0 | 0 | 1088 of 1088 (0 missed; 92 stubs, 0 extra) |
| `lua-aarch64-glibc-O2` | 790 | 60 | 730 | 0 | 0 |  |
| `lua-aarch64-glibc-O2.stripped` | 790 | 60 | 730 | 0 | 0 | 699 of 699 (0 missed; 91 stubs, 0 extra) |
| `lua-static-musl-x86_64-musl-O2` | 988 | 125 | 863 | 0 | 0 |  |
| `lua-static-musl-x86_64-musl-O2.stripped` | 923 | 113 | 810 | 0 | 1 | 920 of 985 (65 missed; 0 stubs, 3 extra) |
| `sqlite3-x86_64-glibc-O0` | 3067 | 615 | 2452 | 0 | 0 |  |
| `sqlite3-x86_64-glibc-O0.stripped` | 3066 | 615 | 2451 | 0 | 0 | 2974 of 2975 (1 missed; 92 stubs, 0 extra) |
| `sqlite3-x86_64-glibc-O2` | 1987 | 224 | 1763 | 0 | 0 |  |
| `sqlite3-x86_64-glibc-O2.stripped` | 1986 | 224 | 1762 | 0 | 0 | 1893 of 1894 (1 missed; 93 stubs, 0 extra) |
| `sqlite3-aarch64-glibc-O0` | 3097 | 649 | 2448 | 0 | 0 |  |
| `sqlite3-aarch64-glibc-O0.stripped` | 3097 | 649 | 2448 | 0 | 0 | 2987 of 2987 (0 missed; 110 stubs, 0 extra) |
| `sqlite3-aarch64-glibc-O2` | 1989 | 193 | 1796 | 0 | 0 |  |
| `sqlite3-aarch64-glibc-O2.stripped` | 1989 | 193 | 1796 | 0 | 0 | 1878 of 1878 (0 missed; 111 stubs, 0 extra) |

The 20 most frequent first reasons of Partial functions, over the unstripped builds. A reason is the first
note that is not one every function carries; when the lifter gave none, it is the first instruction that was
not lifted.

| Partial functions | First reason |
|---|---|
| 10858 | outgoing call arguments and return values follow no modelled ABI |
| 1937 | jump leaves the function; treated as a tail call |
| 149 | the returned register is not determined by the definitions that reach the return; rax is assumed |
| 103 | the returned register is not determined by the definitions that reach the return; x0 is assumed |
| 87 | floating-point results assume the MXCSR rounding mode is round to nearest; a caller may set another mode, which is not modelled |
| 33 | floating-point results assume the FPCR rounding mode is round to nearest; a caller may set another mode, which is not modelled |
| 31 | conditional branch depends on flags this lifter does not model |
| 20 | unsupported instruction 'syscall' |
| 19 | both x0 and v0 are written on a path to this return; which one carries the return value is not determined, so x0 is assumed |
| 19 | conditional branch depends on flags not set by a modelled cmp/tst/subs/ands in the same block |
| 15 | no path returns: every path ends in a call that does not return, so nothing is compared |
| 14 | both rax and xmm0 are written on a path to this return; which one carries the return value is not determined, so rax is assumed |
| 14 | fs- or gs-relative memory (thread-local storage) is not modelled |
| 11 | unsupported instruction 'ldurb' |
| 7 | conditional select depends on flags not set by a modelled cmp/tst/subs/ands in the same block |
| 4 | a return does not see the entry x30, so it may not return to the caller |
| 4 | unsupported instruction 'rep' |
| 2 | bsf and bsr with a zero source leave the destination undefined; that case is not modelled |
| 2 | integer and floating-point parameters are both present; their order in the source is not recoverable from the registers, so the signature is Partial |
| 2 | unsupported instruction 'ldurh' |

### Call census (G21)

`decompile --json` lists each call it left without arguments and a result, with the kind of its target, and
`donkey-r1 measure` counts them (`R1.CountsUnresolvedCalls`, `cli.decompile_json_lists_unresolved_calls`,
`cli.decompile_json_lists_aarch64_calls`, `cli.decompile_json_lists_aarch64_tail_calls`,
`Ir.UnresolvedTailCallsAreInTheCallCensus`). A tail call (a jump to another function, conditional or not)
is a call site too; the jump of an import stub through its own slot is not. The kinds:

- `import`: a direct call of an import stub with no C library model or library prototype (a stub of a
  function the image defines itself, such as libc's `free@plt`, is `same_image`);
- `import_slot`: a call through an import's GOT or IAT slot;
- `same_image`: a direct call of a function of the image whose call summary did not resolve (it is Partial,
  reads a stack argument it cannot prove, is on a cycle, or is deeper than eight levels);
- `indirect`: a call through a register or memory that is no import slot;
- `unknown_target`: a direct call of an address that is no function;
- on AArch64, `aarch64_import` for an unresolved call of an import stub with no C library model, and `aarch64_other` for any other unresolved call (a same-image callee whose summary did not
  resolve, for the reasons above, or a call through a register). This is an output from before G21-T6-S1, which classifies an AArch64 call by target kind as x86-64 does.

A call through a register or memory also carries its operand class (G21-T6-S1), the evidence that
would resolve it:

- `import_slot`: the address is an import's GOT or IAT slot; the import paths own it;
- `bounded_table`: the CFG proved the targets of a bounded table (G24-T7). `targets` lists the proven
  targets that are function starts, and `dropped_targets` counts the ones that are not;
- `vtable_slot`: the RTTI pass named the slot (G10-T3); display only, the call stays indirect;
- `data_slot`: a fixed data address that is no import slot;
- `register`: the operand is a register;
- `other`: memory through registers, with no proof.

A Partial function counts as Partial only because of calls when every specific reason it gives comes from an
unresolved call: the call note, a tail call's note, or the clobber check's read of a register after a call that
does not define it. Measured with AArch64 calls resolved (G21-T1/T2 for AAPCS64) and the C library models on AArch64 (G21-T7 for
AAPCS64), with the AArch64 sysroot. Before AArch64 calls resolved, on the same bytes and without the sysroot,
4,452 functions were Partial only because of calls, 2,471 of them AArch64; with them, 4,310.

Unresolved calls by kind of target (unstripped binaries):

| Calls | Kind of target |
|---|---|
| 31616 | same_image |
| 31614 | aarch64_other |
| 1787 | aarch64_import |
| 1765 | indirect |
| 1686 | import |
| 4 | import_slot |
| 1 | unknown_target |

4727 Partial functions have an unresolved call as their only reason. By the kinds of target they call:

| Functions | Kinds of target |
|---|---|
| 2394 | aarch64_other |
| 1584 | same_image |
| 276 | aarch64_import+aarch64_other |
| 122 | import+same_image |
| 116 | indirect+same_image |
| 81 | aarch64_import |
| 68 | import |
| 59 | indirect |
| 19 | import+indirect |
| 8 | import+indirect+same_image |

The 20 imports those functions call most (a function counted once per import):

| Functions | Import |
|---|---|
| 74 | `strcmp` |
| 67 | `memcmp` |
| 64 | `__errno_location` |
| 52 | `__ctype_b_loc` |
| 47 | `memcpy` |
| 38 | `free` |
| 24 | `fflush` |
| 23 | `malloc` |
| 22 | `fopen64` |
| 20 | `memset` |
| 20 | `strerror` |
| 17 | `fwrite` |
| 16 | `fclose` |
| 16 | `fread` |
| 16 | `getenv` |
| 15 | `realloc` |
| 12 | `fprintf` |
| 12 | `strncmp` |
| 11 | `__fprintf_chk` |
| 11 | `lseek64` |

#### Unresolved calls by class and each class's upper bound (G21-T6-S1)

`donkey-r1 measure` also counts every unresolved call by operand class and computes, for each
class, how many functions could become Complete if it resolved: a function with at least one
unresolved call counts when every specific note it carries is one a resolved call would remove,
and every call it makes is of the class or goes to a function that is Complete or would become so
(a fixpoint; the +666 method of the G21 section of the ledger). It is an upper bound: nothing is
lifted or executed for it. `R1.CountsIndirectCallsByClass` checks the counting and the fixpoint on
a synthetic output.

Measured on 2026-12-11 for this table: R1's x86-64 glibc builds only (libz, lua and sqlite3 at
-O0 and -O2), rebuilt on the measuring host with WSL gcc 15.2, because the host has no ELF cross
toolchain for R1's pinned gcc-13 or for the AArch64 and musl builds. The six unstripped binaries
have 7,448 functions, 1,106 Complete. These are not the pinned R1 bytes, so the counts are not
comparable with the ones above, and the AArch64 classes are not measured.

| Class | Sites | With proven targets | Proven targets | Dropped targets | Functions that could become Complete |
|---|---|---|---|---|---|
| `same_image` | 30330 | 0 | 0 | 0 | +2846 |
| `import` | 4513 | 0 | 0 | 0 | +373 |
| `register` | 695 | 0 | 0 | 0 | +394 |
| `data_slot` | 506 | 0 | 0 | 0 | +105 |
| `other` | 438 | 0 | 0 | 0 | +38 |
| `import_slot` | 4 | 0 | 0 | 0 | +0 |

No `bounded_table` or `vtable_slot` site was measured here: the CFG proved no indirect call
target on these binaries, and no vtable call was named. Among the indirect operand classes,
`register` is the largest (695 sites, +394), then `data_slot` (506, +105) and `other` (438, +38),
which sets T6-S2's first shape: the value set of a register. The finer reasons a value set can
give (an unbounded index, a join, disagreeing targets, a non-function value) need T6-S2's
resolver; this step records only the class, the targets G24-T7 proves, and the targets it drops.

With the AArch64 sysroot, the no-return imports of the AArch64 builds bind (G24-T3): their blocks end at the
call, which turns 483 more functions into ones Partial only because of calls (4,793), and Complete is unchanged.
The C library models on AArch64 then make 44 more functions Complete and leave 4,780. Calls of no-return
imports with a fixed prototype (`__stack_chk_fail`, `abort`, `exit`, `__assert_fail` and the like, G21-T5) no
longer keep their callers Partial: 56 more functions are Complete, and 4,727 are left. 2,751 are AArch64: 2,394
call only functions of the image whose summaries do not resolve, because a callee is Partial for a reason of its
own, and 357 call an import. 1,976 are x86-64: 1,584 call only a same-image callee that does not resolve, and
the rest call an unresolved import or through a register.

## Decompiler corpus

Loop structuring (G04-T3, partial): a loop whose body is one block that repeats
itself is printed as `do { ... } while (...)`, and a branch to the next block is a
fall-through. A function with an early return therefore prints an if/else around the
loop instead of labelled blocks with `goto`. Counted `while` loops (including `-O0`
counters in memory) and guarded `do-while` loops from `-O2`/`-O3` print as
`for (init; cond; step)` when the entry guard matches the latch test (folded into
the `for`) or provably implies it on entry (guard kept outside), with a constant
non-zero `add`/`sub` step, no `continue` skipping the step, and no body write to
the counter outside the step. On Windows MinGW GCC 16.2 (`donkey_corpus_O0`/`O2`/`O3`,
exported `c_*` functions), `for` counts move 4→4 at `-O0`, 0→7 (of 10 `do-while`
loops, including `c_sum_array`) at `-O2`, and 0→3 (of 5 `do-while` loops) at `-O3`,
with 0 `oracle_rejections`; `-O3` auto-vectorised `while (1)` loops with `goto`
scalar tails, `c_lib_memcpy_sum` (step read in body), `c_popcount` and
`c_lib_count_words` stay non-`for`. `break` and `continue` are done (the 1,986-function
Ubuntu sample was not re-measured on Windows). Shapes the structurer does not recognise
are printed with `goto` for the edges that have no structured form (G04-T5), with a note
that counts them; a structured function with no goto has no note. The printed control
flow of every corpus function is checked against the IR (`DecompilerCorpus.EveryPrintedFunctionPassesTheControlFlowCheck`).

`tests/corpus/corpus.c` has 59 integer functions: arithmetic, branches,
loops, arrays, structs, dense and sparse switches, stack arguments, narrow
types, carry-propagating 128-bit arithmetic (`adc`, `sbb`), double-width
multiply and divide (`mul`, `imul`, `div`, `idiv`), and bit operations
(population count, guarded bit scans, byte swap, bit test and bit set, reset
and complement, `movbe`). The test suite builds it at -O0, -O2 and -O3 with
the host's C compiler, and on x86-64 hosts also at -O3 with
`-march=x86-64-v2` (which adds POPCNT). `DecompilerCorpus.CompleteResultsAgreeWithTheCompiledCode` lifts
every function from the built library and runs the IR in an interpreter on
48 input vectors. It calls the compiled function itself with the same inputs
and compares return values and memory written through pointers.

A function the decompiler reports **Complete** that computes anything
different fails the test. **Partial** results are run too and recorded. The
full outcome table is `tests/decompiler-corpus-report.json` in the build
tree.

The call section also has four indirect dispatches (G21-T6-S6):
`c_call_table` (a read-only three-entry table with a masked, then bounded
index), `c_call_choice` (a conditional function pointer), `c_call_unbounded`
(a masked index with no bound) and `c_call_mixed` (targets whose signatures
disagree). `DecompilerCorpus.IndirectCallsAgreeWithTheCompiledCode` requires
that a target set the analysis proves is the set the lifted call claims, that
the function is then Complete, that the target the IR resolves at runtime is
the one the compiled code called (identified by the targets' distinct
results) on every vector, and that every proven target is executed by some
vector; a dispatch whose set is not proven must stay Partial. Measured on
Windows x86-64 with MinGW GCC 16.2.0: `c_call_table` is Complete and verified
at -O2, -O3 and -O3-x86-64-v2 with its three targets all executed, and Partial
at -O0 (the pointer comes from a stack slot); `c_call_choice` is Complete and
verified at -O2, -O3 and -O3-x86-64-v2 with both targets executed (via `cmov*`,
G21-T6-S2), and Partial at -O0 (stack slot); `c_call_unbounded` and
`c_call_mixed` are Partial at every level.

`tests/corpus/jump_table.c` is a separate library, so the counts above stay as
they are. It has one function, `jt_dispatch16`, a 16-case switch built at -O2
whose cases compute from the second argument (a case that returns a constant
becomes a lookup, not a jump). `DecompilerCorpus.JumpTableFixtureAgreesWithTheCompiledCode`
requires it to lift Complete and agree with the compiled code on all 48 vectors.
On GCC it is built without hot/cold partitioning, see the known limitations.

`tests/corpus/corpus_fp.c` is a third library, on x86-64 and AArch64 hosts: 26 scalar
floating-point functions, each `double f(double, double, double, double)`, built
at -O0 with `-fno-math-errno -ffp-contract=off` so that `sqrt` is one instruction.
Its arguments arrive in xmm0 to xmm3, which the IR reads as parameters. It covers
arithmetic, comparisons that select a value, `int`/`double` and `float`/`double`
conversions, single-precision arithmetic, loops over a local array, and branches.
`DecompilerCorpus.FloatResultsAgreeWithTheCompiledCode` compares every Complete
result with the compiled code on 48 vectors. NaN equals NaN; otherwise the bits
must match, so the sign of a zero is checked. Partial functions are not compared.
Results at -O0 on x86-64, GCC 13.3: 6 of 26 Complete, none wrong. The other 20 are Partial. Every scalar SSE arithmetic operation and every integer-to-float conversion depends on the MXCSR rounding mode. The caller may set a mode other than round to nearest, and this lifter does not model MXCSR, so each function that rounds is Partial with that assumption written in its notes (review of #39). Before this rule the count was 18 of 26: three functions copied a register with `movapd`, and five wrote both `rax` and `xmm0` on a path to the return, which the return rule now keeps Partial. Every Partial function is still compared with the compiled code on all 48 vectors.
Clang 18.1 at -O0 (measured by the former FreeBSD job, dropped 2026-12-07, which built the corpus with clang): 6 of 26 Complete, none wrong, checked by the same test on the clang-built corpus. The count reaches 6 because the lifter models both 64-bit lanes of an XMM register (`xmm0` and `xmm0_hi`) for `movaps`/`movapd`, the packed logical operations (`andps`/`andpd`/`andnps`/`andnpd`/`orps`/`orpd`/`xorps`/`xorpd`/`pxor`), the zeroing idioms and the memory loads; it lowers `cmpltsd` as a masked select with the flags it does not keep; and it carries `ucomisd`/`comisd` with a memory operand across a block boundary when nothing after the compare touches memory.

On AArch64, GCC 13.3 at -O0 gives 20 of 26 Complete, none wrong, run under
qemu-aarch64 against the native AArch64 code (48 vectors each). The six Partial functions
(`fp_truncate_int`, `fp_scale_by_int`, `fp_sum_array`, `fp_dot3`, `fp_loop_reduce`,
`fp_int_quotient`) write both `x0` and `v0` on a path to the return, the same ambiguity
rule as on x86-64. Before that rule the count was 26 of 26. CI runs the same test on
`ubuntu-24.04-arm` and `macos-15`; Apple Clang is not yet measured.

Each cell counts functions reported **Complete** whose IR, run in the
interpreter, agreed with the compiled code on all 48 vectors. CI prints the
counts in each job's "Decompiler corpus results" step. Partial causes are
listed where the per-function report was read.

| Compiler, target | Where measured | -O0 | -O2 | -O3 | Partial causes |
|---|---|---|---|---|---|
| GCC 13.3, x86-64 Linux | CI ubuntu-24.04 (before G02-T1, 39 functions) | 39/39 | 38/39 | 32/39 | SIMD vectorisation |
| GCC 13.3, x86-64 Linux | locally, after G02-T1 (42 functions) | 42/42 | 41/42 | 35/42 | SIMD vectorisation |
| GCC 13.3, x86-64 Linux | locally, after G02-T2 (53 functions) | 53/53 | 52/53 | 46/53 | SIMD vectorisation |
| GCC 13.3, x86-64 Linux | locally, after G02-T3 (59 functions) | 57/59 | 56/59 | 50/59 | SIMD vectorisation, calls to `__popcountdi2` (no `-mpopcnt`), `bsr` |
| GCC 13.3, x86-64 Linux, `-march=x86-64-v2` | locally, after G02-T3 (59 functions) | not built | not built | 51/59 | SIMD vectorisation, `bsr`; `c_switch_sparse` Partial (cause not itemised); `c_popcount` Complete |
| Clang 18.1, x86-64 Linux | locally (before G02-T1, 39 functions) | 39/39 | 33/39 | 33/39 | SIMD, `adc` |
| Clang 18.1, x86-64 Linux | locally, after G02-T1 (42 functions) | 42/42 | 37/42 | 37/42 | SIMD vectorisation |
| Clang 18.1, x86-64 Linux | locally, after G02-T2 (53 functions) | 53/53 | 48/53 | 48/53 | SIMD vectorisation |
| Clang 18.1, x86-64 Linux | locally, after G02-T3 (59 functions) | 58/59 | 53/59 | 53/59 | SIMD vectorisation, `bsr` |
| Clang 18.1, x86-64 Linux, `-march=x86-64-v2` | locally, after G02-T3 (59 functions) | not built | not built | 52/59 | SIMD vectorisation, `bsr`, `shld` (`c_rotl5`, not lifted) |
| MinGW-w64 GCC 14.2, x64 Windows | CI windows-2022 | 39/39 | 36/39 | 30/39 | not itemised |
| MinGW-w64 GCC 16.2, x64 Windows | locally, after G21-T2 for Win64 (86 functions per level) | 80/86 | 74/86 | 69/86 | SIMD forms not lifted (`pshufd`, `punpckhbw`, `psrldq`, `pmulld`, ...), sign-only comparison results used beyond their sign, `c_popcount64` and `c_clz64_guarded` (inferred signature); at -O3-x86-64-v2, 70/86. Every `c_call_*` function is Complete and verified at every level |
| MinGW-w64 GCC 16.2, x64 Windows | locally, after G08-T2 shuffle slice (`pshufd`, `punpckl*`/`punpckh*`, 90 functions per level) | 80/90 | 75/90 | 70/90 | Complete unchanged vs `10ff667`; `Partial/not-evaluated` drops O2 5->4 (`c_bytes_sum`), O3 10->4 (zero `ir.eval_unsupported` left; remaining 4 are `ir.eval_call`), O3-x86-64-v2 8->4 (`c_bytes_sum` blocked on `pmovzxbw`); at -O3-x86-64-v2, 71/90 Complete. All 26 static shuffle/unpack instructions in `libdonkey_corpus_O3.dll` (3,270 insns) lift |
| GCC 13.3, AArch64 Linux | CI ubuntu-24.04-arm | 39/39 | 36/39 | 30/39 | SIMD, `ccmp` |
| GCC 13.3, AArch64 Linux | locally, after G02-T1 (42 functions), under qemu-aarch64 | 40/42 | 36/42 | 30/42 | SIMD, `ccmp`, `adc`/`sbc`/`cmn` (not lifted yet) |
| GCC 13.3, AArch64 Linux | locally, after G02-T2 (53 functions), under qemu-aarch64 | 40/53 | 36/53 | 30/53 | SIMD, `ccmp`, `adc`/`sbc`/`cmn`, `umulh`/`smulh`, `udiv`/`sdiv` (not lifted yet) |
| GCC 13.3, AArch64 Linux | locally, after G03-T2 (59 functions), under qemu-aarch64 | 52/59 | 48/59 | 42/59 | SIMD, `ccmp`/`ccmn` (G03-T1), `cmn`/`adc`/`sbc` (G03-T4; `sdiv`/`srem` need `cmn`), `fmov`/`ldr d` (popcount) |
| GCC 13.3, AArch64 Linux | locally, after G03-T1 (59 functions), under qemu-aarch64 | 52/59 | 54/59 | 48/59 | SIMD (`movi`, `dup`, `fmov`, `ldr d`), `cmn`/`adc`/`sbc` (G03-T4; `sdiv`/`srem` need `cmn`), `c_switch_sparse` Partial (cause not itemised) |
| GCC 13.3, AArch64 Linux | locally, after G03-T4 (59 functions), under qemu-aarch64 | 58/59 | 57/59 | 51/59 | SIMD (`ldr d`, `fmov`, `movi`, `dup`); `c_switch_sparse` Partial at O2 and O3 (agrees; cause not itemised) |
| GCC 13.3, AArch64 Linux | locally, after G03-T3 (59 functions), under qemu-aarch64 | 58/59 | 57/59 | 51/59 | the same as after G03-T4: SIMD (`ldr d`, `fmov`, `movi`, `dup`); `c_switch_sparse` Partial at O2 and O3 (agrees; cause not itemised) |
| GCC 13.3, AArch64 Linux | locally, after G03-T4 with `adcs`/`sbcs` and cross-block flags (59 functions), under qemu-aarch64 | 58/59 | 58/59 | 52/59 | SIMD and FP only (`ldr d`, `fmov`, `movi`, `dup`); `c_switch_sparse` is Complete and verified at O0, O2 and O3 |
| GCC 13.3, AArch64 Linux | locally, on `main` at `c655bdf` (77 functions: the integer corpus with the call and C library sections), under qemu-aarch64 | 58/77 | 56/77 | 51/77 | every `c_call_*` and `c_lib_*` function (calls are not resolved on AArch64), SIMD (`cnt`, `movi`, `dup`) |
| GCC 13.3, AArch64 Linux | locally, after G21-T1/T2 for AAPCS64 (77 functions), under qemu-aarch64 | 65/77 | 62/77 | 57/77 | every `c_lib_*` function (no C library model applies on AArch64 yet), SIMD (`cnt`, `movi`, `dup`); every `c_call_*` function is Complete and verified at every level |
| GCC 13.3, AArch64 Linux | locally, after G21-T7 for AAPCS64 (77 functions), under qemu-aarch64 | 76/77 | 73/77 | 68/77 | SIMD (`cnt`, `movi`, `dup`); `c_store_pair`, `c_fill` and `c_point_move` Partial at -O2 (agree); every `c_call_*` and `c_lib_*` function is Complete and verified at every level |
| Clang 18.1, AArch64 Linux | locally, after G03-T3 (59 functions), under qemu-aarch64 | 56/59 | 52/59 | 52/59 | SIMD and FP register moves (`fmov`, `movi`, `mov v`), `umull` (not lifted) |
| Clang 18.1, AArch64 Linux | locally, after G03-T2 widening multiply (59 functions), under qemu-aarch64 | 56/59 | 53/59 | 53/59 | SIMD and FP register moves (`fmov`, `movi`, `mov v`) only |
| Clang 18.1, AArch64 Linux | locally, after G03-T4 with `adcs`/`sbcs` and cross-block flags (59 functions), under qemu-aarch64 | 56/59 | 53/59 | 53/59 | the same as after G02-T2: SIMD and FP register moves (`fmov`, `movi`, `mov v`); `c_switch_sparse` is Complete on both |
| Apple Clang 17, arm64 macOS | CI macos-15 | 39/39 | 32/39 | 32/39 | not itemised |
| Clang 18.1, AArch64 Linux | locally, under qemu-aarch64 | 39/39 | 32/39 | 32/39 | SIMD, `ccmp` |
| llvm-mingw Clang 23, arm64 Windows | CI windows-11-arm (package job) | 38/39 | 32/39 | 32/39 | not itemised |

Floating-point results that round (AArch64 `fadd`, `fsub`, `fmul`, `fdiv`, `fsqrt`, `fmadd`, `fmsub`, `scvtf`, `ucvtf` and narrowing `fcvt`) depend on the FPCR rounding mode, which the caller may set. Those functions are Partial, with the assumption written in their notes. A row above is current only if it was measured after that rule. The rows with a CI or local measurement before the rule are kept as measured; CI re-measures on every run, and the local rows are not re-measured here.

On every row, no Complete result disagrees with the compiled code.

The passes that run after lifting (signature inference and pointer-structure
recovery) are checked separately. `DecompilerCorpus.EveryPassPreservesSemantics`
interprets the IR before and after each pass on all 48 vectors, for every
function at every level, and requires identical results. These passes only
annotate the function, so the table above does not change.

### Fixed by this corpus

Each of these was reported **Complete** and computed the wrong value:

- three-operand `imul` lost its immediate
- `js`/`jns`/`jo`/`jno` were unmapped
- AArch64 `sxtb` read the whole register, and extended operands lost
  their extension

Since fixing them, the lifter also models `neg`, `not`, sign-widening
(`cdqe` and friends), rotates, `cmov`/`setcc`, and exact flags after
arithmetic on x86. On AArch64 it tracks NZCV within a block: a branch or
conditional select is exact when the block's last flag writer is `cmp`,
`tst`, `subs` or `ands`, and Partial otherwise. It also models the `csel`
family, register-offset addressing, `ldpsw`, `ror`, `ubfiz`/`sbfiz`/
`ubfx`/`sbfx` and `mvn`. It also lifts `udiv`/`sdiv` with the architecture's
results (division by zero gives 0, and `INT_MIN / -1` gives `INT_MIN`, with no
fault), `umulh`/`smulh`, `clz`, `cls`, `rbit`, `rev`/`rev16`/`rev32`, `extr`,
`bfi` and `bfxil`, `umull`, `smull`, `umaddl`, `smaddl`, `umsubl`, `smsubl`, `umnegl`
and `smnegl` (each 32-bit source is extended to 64 bits first), `ccmp`/`ccmn`, `cmn`
and `adds`, `adc`/`sbc` and `adcs`/`sbcs` when the flags before them are exact (`adc`/`sbc`
without S do not write NZCV, so several of them in a block read the same carry; the carry out
of `adcs`/`sbcs` is modelled as their NZCV). On
x86 it also lifts `popcnt`, `tzcnt`, `lzcnt`,
`bswap`, `bt`, `bts`, `btr`, `btc` with a register destination, and `movbe`
with a register and a memory operand.

Jump tables are recovered on x86-64 and AArch64 from the bounds check and the
table bytes, and the decompiler shows a `switch`. A recovered table's bytes in
executable code are data: they are not decoded and no function starts in them
(G24-T5). On AArch64 the bounds check
is a `cmp` directly before a `b.cond`, and the path must follow its in-range
side. Two forms are recognised: GCC's (`b.ls` into the table, byte offsets read
with `ldrb` and applied with `add ... sxtb #2`) and Clang's (`b.hi` falling
into the table, `uxtb ... lsl #2`). Each entry must be a code address that
starts an instruction; one bad entry leaves the whole table unresolved. The
switch selects on a copy of the compared register taken right after the
compare, because GCC's table code overwrites `x0`.

### Known unsupported classes

- Floating point and SIMD: scalar `ss`/`sd` arithmetic, moves, conversions and
  comparisons are lifted on x86-64 (G01-T2) and the scalar `s`/`d` forms on AArch64
  (G01-T3), including the fused `fmadd`/`fmsub`. Packed single/double arithmetic
  (`addps`/`addpd`/`subps`/`subpd`/`mulps`/`mulpd`/`divps`/`divpd`) and packed moves
  (`movaps`/`movapd`/`movups`/`movupd`, register and memory forms) lift as whole
  16-byte values on x86-64 since G08-T3 stage 3 (lane-wise before it, G08-T1): the
  interpreter applies the scalar operation of each lane inside the one statement,
  checked bit for
  bit against the compiled code (`DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`;
  `Ir.PackedSingleArithmeticMatchesNativeLanes`, `Ir.PackedDoubleArithmeticMatchesNativeLanes`),
  NaN payloads included. Packed arithmetic functions are Partial for the MXCSR rounding
  reason, as scalar FP is; the packed-IR moves alone can be Complete. Packed integer
  moves (`movdqa`/`movdqu`) and wrap-around add/subtract at 8/16/32/64-bit lanes
  (`paddb`/`paddw`/`paddd`/`paddq`, `psubb`/`psubw`/`psubd`/`psubq`) also lift as whole
  16-byte values at their lane width on x86-64 since G08-T3 stage 3 (lane-wise
  before it, G08-T2) and are Complete: wrap-around is exact in the IR's
  integer ops (`Ir.PackedIntegerArithmeticMatchesNativeLanes`,
  `Ir.PackedIntegerMovesCopyAllBytes`). The `movq`/`movd` lane moves between an XMM
  register and a 64/32-bit memory operand or GP register (a `movq` load zeroes the high
  lane, a `movd` load zeroes bits 127:32), the `movlps`/`movhps`/`movlpd`/`movhpd` half
  moves and `movlhps`/`movhlps` also lift lane-wise: MSVC emits the `movq` forms for the
  packed corpus copies at /Od where GCC/Clang emit `movups`/`movdqu`, and they are
  checked by hand-encoded unit tests (`Ir.PackedMovqLaneMovesMatchNativeBytes`,
  `Ir.PackedMovdLaneMovesMatchNativeBytes`, `Ir.PackedMovlpsMovhpsKeepTheOtherLane`);
  the MSVC corpus run in CI is the final proof for those functions (the MinGW host
  cannot reproduce that codegen). Measured on the
  Windows x86-64 GCC host, the -O3 integer corpus build contains no packed FP arithmetic,
  42 packed moves (29 of them `movdqa`), 36 packed integer arithmetic instructions and
  28 shuffle/unpack/compare instructions; G08-T2 lifts 35 of the moves and 32 of the
  integer arithmetic instructions (`paddd`/`psubd`), and the G08-T2 remainder
  slice lifts the 4 `pmuludq` and 2 `pcmpeqd` (re-counted on this host: the -O3
  build has 3,340 instructions and no saturating, low-multiply,
  `pcmpeqb`/`pcmpeqw` or `pand`/`por` instruction), so all 36 packed
  integer arithmetic instructions there lift and the vectorised loops stayed
  Partial on `psrldq`/`psrlq` shifts (lifted by the shifts slice below) and
  on horizontal/reduction operations (the rest of G08-T2 and T5), not on FP
  or on wrap-around integer arithmetic.
  Stage 1 of G08-T3 also lets the verifier and the
  interpreter carry a true 16-byte move (`assign`/`load`/`store` at width 16,
  through `IrEvalMemory::read_wide`/`write_wide`): a hand-built 16-byte
  load/assign/store copies all 16 bytes, checked against the native `movdqu`
  copy (`Ir.Wide16LoadAssignStoreCopiesSixteenBytes`,
  `Ir.WideMemoryAccess16RoundTripsAndChecksBounds`), while every other
  width-16 statement then (stage 3 below admits packed arithmetic with a lane
  width) and a 16-byte constant stay rejected or unsupported, while a
  16-byte parameter on an XMM register and a 16-byte return operand are
  admitted since stage 4 (`Ir.Wide16OutsideLoadAssignStoreStaysRejected`).
  Stage 2 of G08-T3 (the register file) holds a 16-byte register whole in the
  interpreter: one 128-bit cell whose 8-byte views are its halves (`xmm0`
  low, `xmm0_hi` high), with the passes tracking both halves at width 16 and
  signature inference keeping a width-16-read register an 8-byte `Partial`
  parameter until vector arguments were seeded whole in stage 4
  (`Ir.Wide16RegisterFile*`; the stage-2 parameter expectation is now
  `Ir.Wide16ArgumentReadIsSeededWholeAsVectorParameter`).
  At stage 2 no lifter emitted width 16, so no corpus result changed then.
  Stage 3 of G08-T3 (printing) lifts the packed FP arithmetic, the packed
  integer wrap-around add/subtract and the packed moves as whole width-16
  statements (a `lane_width` on the statement: 4 or 8 for FP, 1/2/4/8 for
  integer lanes), the interpreter applies each lane's scalar rule inside the
  one statement, and the printer shows intrinsic forms over a `__m128`
  vector type (`xmm0 = v_add_ps(xmm0, xmm1);`, `v_add_epi32(...)`), with no
  per-lane lines for those forms
  (`Ir.Wide16PackedArithmeticPrintsIntrinsicForms`,
  `DecompilerCorpus.PackedResultsAgreeWithTheCompiledCode`); every other
  width-16 arithmetic form, a lane width on any other statement, a 16-byte
  constant operand and a memory operand in packed FP arithmetic stay
  rejected (`Ir.Wide16PackedArithmeticBoundariesStayRejected`), and the
  shuffled/unpacked/logical forms still lift lane-wise. No corpus
  Complete/Partial result changes: FP arithmetic stays Partial (MXCSR),
  integer forms stay Complete, and the frame check's conservative 64-bit
  following accepts a width-16 pointer copy callee and rejects an entry-XMM
  result stored to memory (`Ir.Wide16FrameCheckFollowsTheLowHalfConservatively`).
  Stage 3 narrowed one case (a bare packed copy from an unwritten XMM
  argument was Partial under the stage-2 wide-argument rule, its high lane
  not seeded whole); stage 4 lifts that narrowing, below. Stage 4 of
  G08-T3 (VEX 256-bit forms and whole vector arguments/results) lifts the
  VEX-encoded three-operand forms of the same packed FP arithmetic and
  packed integer wrap-around add/subtract, and the VEX packed moves
  (`vmovaps`/`vmovapd`/`vmovups`/`vmovupd`/`vmovdqa`/`vmovdqu`), at YMM
  width 32 (two 128-bit lanes, one 32-byte statement, one region-checked
  32-byte memory access through `read_wide32`/`write_wide32`) and at XMM
  width 16, printing over a `__m256` type at width 32; every other
  statement kind at width 32 stays rejected
  (`Ir.Wide32BoundariesStayRejected`, `Ir.WideMemoryAccess32RoundTripsAndChecksBounds`).
  A VEX.128 write zeroes bits 255:128 of its destination (a width-16 write
  zeroes the cell's upper quarters when `IrStatement::preserve_upper_lane`
  is false), whereas a legacy SSE width-16 write sets
  `IrStatement::preserve_upper_lane` and preserves bits 255:128, checked
  against the native instructions bit for bit
  (`Ir.Wide32VexPackedFormsMatchNativeLanes`,
  `Ir.Wide32Vex128WritesZeroTheUpperLane`,
  `SimdShuffle.LegacySsePreservesUpperLaneBeforeVex256Read`), FP forms Partial for MXCSR as
  before and the integer forms Complete. `vzeroupper` lifts as a no-op on
  values, as compiled code emits it after the last 256-bit use; a 256-bit
  read after one without a rewrite is not modelled. `__m128` and `__m256`
  arguments and results by value are seeded and read back whole:
  signature inference keeps a register read at its whole vector width a
  whole parameter (16 bytes on XMM/`v`, 32 on YMM; any other register
  keeps the 8-byte Partial parameter), the evaluator seeds it from one
  64-bit chunk per 8 bytes of parameter and returns a vector result whole
  (`Ir.Wide32VectorArgumentsAndResultsSeedAndReadBackWhole`,
  `Ir.Wide16ArgumentReadIsSeededWholeAsVectorParameter`,
  `Ir.X86MovapsCopiesBothLanesFromAVectorArgument`, now Complete), and
  the 26 packed corpus functions keep their stage 3 statuses on the
  Windows GCC host. Resolved calls passing vector arguments or results
  are not modelled (call arguments stay at most 8 bytes, and the frame
  check follows only the low 64 bits,
  `Ir.Wide32FrameCheckFollowsTheLowHalfConservatively`), nor are vector
  arguments past the ABI model's eight System V vector registers
  (`xmm0`-`xmm7`/`ymm0`-`ymm7`) or the four Win64 position registers.
  The G08-T2 remainder slice lifts, on x86-64 at widths 16 and 32 as whole
  values (legacy forms at width 16 and VEX forms at both since the VEX
  remainder slice): saturating
  `paddsb`/`paddsw`/`paddusb`/`paddusw` and `psubsb`/`psubsw`/`psubusb`/`psubusw`
  (their own saturating IR operations, clamped per lane), `pmullw` and
  `pmulld` (the scalar `Mul` at lane widths 2/4, low product bits kept),
  `pmuludq` (its own widening operation over the even 32-bit lanes),
  `pcmpeqb`/`pcmpeqw`/`pcmpeqd` (an all-ones mask lane per equal lane),
  and `pand`/`por`/`pxor` with a 128-bit memory source through the
  existing per-half logical lowering (their register forms lift there
  too); all Complete, checked lane for lane against a native intrinsics
  program on the Windows GCC host, re-derived independently from the
  Intel rules (`Ir.PackedSaturatingArithmeticMatchesNativeLanes`,
  `Ir.PackedMultiplyFormsMatchNativeLanes`,
  `Ir.PackedCompareEqualMasksMatchNativeLanes`,
  `Ir.PackedLogicalMemoryFormsMatchNativeBytes`, and sixteen more
  `simd_*` corpus functions, 42 packed corpus functions in all;
  `pmulld` is proved hand-encoded only, the corpus building at `-msse2`).
  The VEX forms of the same instructions (three-operand `vpaddsb` and the
  other saturating forms, `vpmullw`/`vpmulld`/`vpmuludq`,
  `vpcmpeqb`/`vpcmpeqw`/`vpcmpeqd` and `vpand`/`vpor`/`vpxor`) lift at
  width 16 (XMM) and 32 (YMM, two 128-bit lanes), the integer logicals as a
  wide bitwise `And`/`Or`/`Xor`; a VEX.128 write zeroes bits 255:128.
  Checked against a native AVX2 intrinsics program on the Windows GCC host,
  re-derived independently from the Intel per-lane rules, and the exact
  hand-encoded bytes executed natively
  (`Ir.PackedVexRemainderFormsMatchNativeLanes`).
  The high-multiply slice lifts the remaining integer forms: the high
  multiplies `pmulhw`/`pmulhuw` (signed and unsigned high halves of each
  16-bit product), the paired multiply-add `pmaddwd` (adjacent signed
  products summed into 32-bit lanes, wrapping), the 64-bit compare
  `pcmpeqq` (compare-to-mask at lane width 8), the and-not
  `pandn`/`vpandn` (a wide and-not statement) and the horizontal
  add/subtract `phaddw`/`phaddd`/`phsubw`/`phsubd` (adjacent lanes paired
  within each operand's 128-bit lane), legacy and VEX forms, all Complete,
  checked against a native AVX2 intrinsics program, re-derived from the
  Intel rules, and the exact hand-encoded bytes executed natively
  (`Ir.PackedRemainingIntegerFormsMatchNativeLanes`; four more `simd_*`
  corpus functions, 52 packed corpus functions in all; `pcmpeqq` and the
  horizontal forms are proved hand-encoded only, being SSE4.1/SSSE3).
  The G08-T2 shifts slice lifts, on x86-64 at widths 16 and 32 as whole
  values (legacy and VEX forms): the packed shifts `psrlw`/`psllw`/`psraw`,
  `psrld`/`pslld`/`psrad`, `psrlq`/`psllq` (immediate counts and variable
  counts from the low 64 bits of a 128-bit XMM register or memory operand;
  their own packed-shift IR operations at lane widths 2/4/8, arithmetic
  right at 2/4 only since no `psraq` exists), the byte shifts
  `psrldq`/`pslldq` (immediate byte counts at lane width 16, each 128-bit
  lane of a 256-bit value shifting within itself), and `pshufb`
  (`PackedShuffleBytes` at lane width 1: bytes from the same 128-bit lane,
  zero when the index high bit is set). Counts are never masked to the
  lane width: at or past it a logical or left lane shifts to zero and an
  arithmetic lane to its sign fill (checked against a native intrinsics
  program on counts 0, 1, 15, 16, 31, 32, 63, 64, 255, 2^63 and 2^64-1);
  all Complete (`Ir.PackedShiftImmediateFormsMatchNativeLanes`,
  `Ir.PackedShiftVariableCountFormsMatchNativeLanes`,
  `Ir.PackedShuffleBytesMatchNativeLanes`,
  `Ir.PackedShiftVexFormsMatchNativeLanes`, and thirteen more `simd_*`
  shift corpus functions, 55 packed corpus functions in all; `pshufb` is
  proved hand-encoded only, the corpus building at `-msse2`). Re-counted
  on this host, the -O3 integer corpus (3,340 instructions, unchanged)
  still contains its 19 packed shifts (`psrldq` 13, `psrlq` 5, `psrld` 1)
  and now all of them lift; its five vectorised loops have no Unsupported
  instruction left and stay Partial only for their undetermined return
  register. The G08-T2 shuffle slice lifts legacy SSE2 `pshufd` and
  `punpcklbw`/`punpcklwd`/`punpckldq`/`punpcklqdq`,
  `punpckhbw`/`punpckhwd`/`punpckhdq`/`punpckhqdq` as whole 16-byte values
  (`PackedShuffleDwords` at lane width 4 with a 1-byte immediate,
  `PackedUnpackLow`/`PackedUnpackHigh` at lane widths 1/2/4/8; printing
  `v_shuffle_epi32`, `v_unpacklo_epi*`, `v_unpackhi_epi*`; plus VEX.128 and
  VEX.256 `vpshufd`/`vpunpckl*`/`vpunpckh*` at widths 16/32 per 128-bit lane
  with VEX.128 zeroing bits 255:128 and legacy SSE preserving them, EVEX
  broadcasts rejected, tested via hand-encoded sequences; MMX forms, other
  shuffles/broadcasts, FP logicals and NEON remain unimplemented),
  checked bit-for-bit against Intel SDM formulas and compiled SSE2 intrinsics
  on MinGW-w64 GCC 16.2.0 (`SimdShuffle.*`). Re-counted on this host, all 26
  static shuffle/unpack instructions in `libdonkey_corpus_O3.dll` (3,270
  instructions: `pshufd` 12, `punpcklwd` 6, `punpcklbw` 3, `punpckhwd` 2,
  `punpckldq` 2, `punpckhbw` 1) now lift, moving `Partial/not-evaluated` from
  5->4 at O2, 10->4 at O3 (zero `ir.eval_unsupported` left), and 8->4 at
  O3-x86-64-v2 (Complete counts unchanged: 80/75/70/71).
  being seeded whole (`Ir.X86MovapsCopiesBothLanesFromAVectorArgument`).  Anything else is Partial: saturating and widening packed integer forms, packed logicals
  with a memory source (register forms are modelled), other packed forms, the VEX forms
  stage 4 does not lift (shuffles, unpacks, logicals, broadcasts and the like), NEON, x87,  `fcvtzu` (the IR has no unsigned float-to-integer conversion), and the negated  fused forms `fnmadd`/`fnmsub`. An XMM register is modelled as two 64-bit lanes (`xmm0` and  `xmm0_hi`): scalar instructions write the low lane, and `movaps`/`movapd`/`movups`/`movupd`/
  `movdqa`/`movdqu`, the packed arithmetic (FP and integer), the packed logical
  operations, the zeroing idioms and the memory loads write both lanes (a
  width-16 move reads and writes the whole register cell, G08-T3 stage 2). A vector argument  by value is not seeded above its low lane by the evaluator, so a packed store of an  unwritten high lane is Partial. The scalar view of a  SIMD&FP register is modelled on AArch64. The IR's IEEE operations are tested against
  native execution (G01-T1, and the packed lanes in G08-T1).
- Calls: a function that calls is Partial. Its call is rendered, and the
  callee's effects on registers and memory are not modelled.
- `bsf`/`bsr`: the result is undefined for a zero source, so they are
  Unsupported until a zero-flag state exists.
- Memory forms of `bt`, `bts`, `btr` and `btc`: the bit can lie outside the
  operand, so they are Unsupported.
- Flags read across basic blocks, except into a fall-through block with one
  predecessor: there the cmp or test that set them is repeated (G02-T4 on x86-64,
  G03-T4 on AArch64). Any other flag writer is not repeated, so a branch on its
  flags in another block stays Partial. An AArch64 `ccmp`/`ccmn` whose flags before
  are not exact is Partial.
- AArch64 jump tables outside the GCC and Clang forms above; 32-bit ARM.
- Functions with a cold block below their entry (GCC's -O2 hot/cold split can
  place the default path there on x86-64). The lifter keeps blocks in address
  order and the verifier starts from the first one, so the IR is rejected
  (`ir.unreachable_block`) and the function is never shown as Complete.
- Varargs and struct passing by value.

## Emulation (G27-T1, G27-T2, G27-T3 and G27-T4a partial)

`donkey-cli emulate <binary> --function A [--arg N]... [--register NAME=VALUE]...
[--map ADDRESS=HEXBYTES]... [--max-steps N] [--stack-size N] [--writable-image]
[--heap-size N] [--import-return NAME_OR_ADDRESS=VALUE]... [--max-instructions N]
[--json]` interprets one function's lifted, verified IR
over a copy of the image's bytes (`emulate_ir` in `donkey/ir/eval.h`, the same
machine as the corpus oracle `evaluate_ir`). It never executes native code and
never writes the file. Arguments are placed by the image's convention (AAPCS64
for AArch64, Win64 for PE x86-64, cdecl for x86-32, System V otherwise);
presets apply after them and win. Resolved direct calls run the callee's IR
(lifted on demand, verified), and C library models run as they do for the
oracle. Evidence: `Emulation.*` (x86-64 and AArch64 preset runs against
`evaluate_ir`, stopped runs reporting their registers, a caller-provided stack
left untouched), `DecompilerCorpus.EmulationMatchesTheOracle` (every corpus
vector: same return value, steps and output regions as the oracle, or the same
stop code), and `cli.emulate_*` (the calls fixture's `caller_add(40, 2)`
returns 43; the tiny ELF `_start` stops at its unmodelled call). G27-T2
evidence: `Emulation.WritableImageWritesStayInTheCopy` (a store lands in the
writable copy and loads back, the file bytes and the read-only default are
unchanged), `Emulation.ImportHookSuppliesResultAndMemory` and
`Emulation.DeclinedHookStopsAsIrEvalCall` (the hook sees the target, name and
arguments, its return value, register writes and memory writes flow back, and
a declined or absent hook stops with `ir.eval_call`),
`Emulation.HeapAllocatesInsideItsRegionAndStopsPastIt` (deterministic bump
addresses across two runs; allocation past the heap end stops with
`emulation.heap_exhausted`), `Emulation.HookStepsAreChargedToTheBudget`, and
`cli.emulate_writable_image_json` (the check script hashes the raw fixture
before and after), `cli.emulate_readonly_image_stops`,
`cli.emulate_import_return_json` and
`cli.emulate_import_return_unknown_rejected`.

Bounds: `--max-steps` 1 to 100,000,000 (default 1,000,000 statements, calls and
models charged to the same budget); `--stack-size` 4 KiB to 16 MiB (default
64 KiB); `--map` at most 16 MiB in total and 1 MiB per region, overlapping maps,
image sections or the stack refused as a usage error; an image section over
256 MiB refused by name (`emulation.section_too_large`) and the mapped total
over 512 MiB refused, both computed before copying
(`emulation_memory_bounds`, which also refuses a heap over 64 MiB as
`emulation.heap_too_large` and counts it in the mapped total). G27-T2
memory: `--writable-image` makes the image copies writable (the file span is
copied, never written; without it a store to the image stops with
`ir.eval_memory`); the stub heap (`--heap-size`, default 1 MiB, 0 to 64 MiB)
is zero-filled, placed deterministically at or after the end of the highest
mapped region (`emulation.no_heap_space` when nothing fits), and allocated
bump-only by import hooks (free-less by design; the base, size and used bytes
are in the outcome and the CLI's `inputs`). Import hooks run only after a
no-return check, a C library model and same-image callee IR; the CLI's hook
is `--import-return NAME_OR_ADDRESS=VALUE` (repeatable), matched against the
lifted function's `call_names`/unresolved calls and the analysis's import
names and addresses, with an unmatched or duplicated spec refused before
running. A run that starts and stops prints its outcome
registers and changed bytes (at most 64 KiB, flagged when truncated) and exits
1; precondition failures (an unknown register, two presets of one canonical
register, a width outside 1/2/4/8, a preset of `__stack_chk_guard`, arguments
past the registers with a caller-provided stack) are refused before anything
runs.

Desktop (G27-T3, partial): the Decompiler view's Emulate panel (and the
Navigate-menu and command-palette "Emulate selected function" entries,
enabled only with a document and a selected function) runs the selected
function -- a selection inside it, from its entry -- on a scheduler thread,
never the render thread. The worker lifts with a shared summary cache,
refuses unverified IR (`verify_ir`, reported as `emulation.invalid_ir`),
resolves same-image callees lifted and verified on demand as the CLI does,
and runs `emulate_ir` over a copy of the image bytes. Panel inputs:
`name=value` register preset lines (unlisted registers zero, no positional
arguments and no `--map` inputs; preset widths from the register name as in
the CLI), a step cap (1 to 100,000,000, default 1,000,000), a fixed 64 KiB
stack, the opt-in writable image copy, and the stub heap (checkbox, default
1 MiB, 0 to 64 MiB). A newer run supersedes an older one (its stale result
is discarded); a run in flight is not cancellable -- the step cap bounds it,
stated in the panel. The outcome (return value, or stop code/message and
location, steps, final registers, changed bytes) is shown in the panel.
"Store as comment" writes the provenance `emulation: returned
return=0x.. steps=N` (or `emulation: stopped code=.. steps=N`) as one
comment at the function's entry through `Session::set_annotation`;
"Define written data" writes `1:<count>` at the writes' start only when the
file-backed writes form one range (stack/heap scratch does not count; a
truncated write list never qualifies). Both are ordinary undoable
annotations persisted by the project (a data range re-runs analysis through
the existing path), and a run over one document is never stored into
another's. Evidence: `ui.script_emulate` (x86-64 hosts: the debuggee's
`donkey_debuggee_tick` with `rdi=7` preset and a writable image returns --
the preset register is asserted in the outcome -- and its comment is stored
and asserted; read-only the same run stops with `ir.eval_memory` and that
comment is stored too). Partial because the script proves the comment
round-trip only (the debuggee's written global is in `.bss`, so the
file-backed data definition is implemented but not script-proven) and the
panel has no positional arguments, mapped inputs or import returns.

Debugger-stop start (G27-T4a, partial; library and CLI): `emulate_from_stop`
and `capture_emulation_from_stop` in `donkey/debug/emulate_start.h` convert a
stopped target into `emulate_ir` inputs: registers canonicalized through the
evaluator's own preset tables (`canonical_emulation_register`), the
instruction pointer to a start address, `rflags` (accepted at size 4 or 8,
the low 32 bits; the Linux adapter reports 8) or `pstate` to preset flag
bits (`IrFlagBits`, consulted until the first flag-setting statement; the
outcome exports the live bits), and a bounded copy of the stack range around
the stack pointer (at most 16 MiB, default 64 KiB: grown outward from the
pointer in chunks of at most 256 bytes, a refused chunk retried halved down
to 8 bytes, trimmed to the contiguous readable run containing the pointer).
Segment registers, the other architecture's flag register and unknown names
are not preset but are named in `refused_registers`. The target is only
read, while stopped: never written, never resumed, and the emulation runs
over a copy of the image bytes plus the captured stack, with the caller's
stack taken from the stop. A mid-function start is accepted only at a
statement boundary (`emulation.start_not_at_statement_boundary`,
`emulation.ambiguous_start` when several statements share the address), and
nested callees still start at their own entries. Address spaces (M6): at a
zero ASLR delta the run is over the static image; at a non-zero delta a
function whose lifted IR contains an absolute in-image operand (a
base/index-free memory operand at an in-image address, as the lifter folds
RIP-relative operands, or a constant in-image operand) is refused with
`emulation.address_space` -- operands are never guess-adjusted -- while
register/stack code with no such operand runs in the runtime address space
over image memory built at runtime bases. The CLI form is
`donkey-cli debug launch <binary> [--emulate-at-stop] [--run] [--break ...]
[--mock] [--json]`: at the entry stop and at each recorded breakpoint stop
the first whose static PC is a statement boundary of a lifted, verified
function is emulated (a stop in no function or at no boundary is passed
over), and the outcome -- returned, stopped, refused, or no boundary stop --
is nested under `emulation` in the debug document (with the refused
registers, captured stack base/size, final registers, flags `cf`/`zf`/`sf`/
`of`/`pf`/`nzcv`, and changed bytes); the target's lifecycle is exactly as
without the flag. Evidence: `Emulation.StartsAtAStatementBoundaryWithPresetFlags`,
`Emulation.RefusesAmbiguousAndNonBoundaryStarts`,
`Emulation.FlagBitsAgreeWithConditionHolds` (random compare/test operands:
exported bits reproduce every condition), `Emulation.FromMockStop` (the
mock adapter's registers and planted stack qword return the hand-computed
42, a direct `emulate_ir` over the same inputs agrees register for register,
and the live mock is untouched), `Emulation.AddressSpaceRefusalAndRuntimeSpaceUnderDelta`
(the M6 probe: fabricated delta, absolute operand refused, register-only
code runs), `cli.debug_launch_emulate_mock_json` (the hand-built
`debug-stop-x86_64.elf` fixture returns `0x706050403020100` from the mock
entry stop), `cli.debug_native_emulate_at_stop_json` and
`NativeDebug.EmulatesFromARealStopWithoutTouchingTheTarget` (a real
breakpoint stop on the debuggee, behind the existing native host gating;
under ASLR the run is the named `emulation.address_space` refusal and the
target still exits 42). The desktop form (G27-T4b) is the Debugger panel's
"Emulate from stop" button (Navigate-menu and palette entries carry the same
rule), enabled only while the target is stopped: the capture is T4a's
verbatim on the emulation scheduler -- registers from the controller's
published snapshot, stack bytes through `DebugController::read_memory`
round-trips on the controller thread -- starting the function containing the
stop's static PC at that PC, with every refusal (`emulation.target_not_stopped`
when not stopped, a PC in no function, `emulation.address_space` under a
delta) shown as the core's diagnostic, including the refused registers and
the runtime-space flag on a completed run; a from-stop result stores through
the T3 comment/data paths with `from stop` provenance. Evidence:
`ui.script_emulate_stop` (the not-stopped refusal asserted on every host;
behind `require_native_debugger`, a real `donkey_debuggee_tick` breakpoint
stop emulated from with its static PC asserted and the target still stopped
afterwards, verified on Windows x64, where that stop's core outcome is the
`emulation.address_space` refusal the script accepts beside a completed
outcome). Partial because the from-stop comment store is not script-proven
(no outcome exists to store at that ASLR stop; the store paths are T3's and
script-proven there) and, under a non-zero delta, functions with absolute
in-image operands are refused rather than rebased (a lifter change, not an
emulation guess). G27-T2 is partial in that
the CLI hook answers a fixed return value only (general host callbacks are
library-level `IrImportHook`s), and the heap has no free. The library also has
`make_standard_import_stubs` (`malloc`, `calloc`, `free`, `strcpy`, `strncpy`,
`strdup`, `strcmp`, `strncmp`, `memcmp`, `getpid`, `GetCurrentProcessId`,
`getenv`; `EmuStubs.*`): it answers imports only, reads arguments from the call or
from System V, Win64 or AAPCS64 registers (32-bit cdecl stack arguments are not
read), is bounded by a string and an allocation limit and the step budget, and the
CLI and the desktop app do not install it.

Library-only analyst aids, none with a CLI or desktop caller: `DecompilerOverrideStore`
keeps call-signature, no-return and indirect-target overrides in memory and does not
apply them to decompilation or save them; `recover_stack_strings` finds printable
ASCII runs and UTF-16LE runs of ASCII-range characters only, in a buffer the caller
supplies; `search_decompiled_text` searches the documents the caller supplies for a
literal.

## Debugger

| Capability | Linux x86-64 | Linux AArch64 | Windows x64 | Other |
|---|---|---|---|---|
| Software breakpoints, stepping, memory and registers | yes (ptrace) | yes (ptrace) | yes (Win32 debug API) | Unsupported |
| Hardware watchpoints (`set_watchpoint`, library API) | yes: up to four write or read-or-write watches of 1, 2, 4 or 8 bytes (DR0-DR3, DR7), set while stopped | not implemented (DBGWVR) | not implemented | Unsupported |
| Hardware watchpoints in the CLI (`donkey-cli debug launch --watch`) | yes (`cli.debug_native_watch_json`) | not implemented | not implemented | Unsupported |
| Conditional hardware watchpoints (`set_conditional_watchpoint`, `--watch-if`) | yes: a hit stops only where `<operand> <op> <value>` holds, evaluated after the access; a passed-over hit is not counted (`NativeDebug.ConditionalWatchpoint*`, `cli.debug_native_watch_if_json`). Not done: more than one comparison, a condition on a register of another thread | not implemented | not implemented | Unsupported |
| Conditional software breakpoints (`set_conditional_breakpoint`, `--break-if`) | yes (`NativeDebug.Conditional*`) | yes (`NativeDebug.Conditional*` ran on `ubuntu-24.04-arm` in CI, run 42468469673) | not implemented | Unsupported |
| GDB remote targets (`GdbRemoteAdapter`: gdbserver, qemu -g or lldb-server over TCP; library API only, not in the CLI or GUI) | not run | not run | yes: mock-server tests (including `p`/`G` register packets, `Z2`-`Z4`/`z2`-`z4` hardware watchpoints with validated `watch:`/`rwatch:`/`awatch:` stop replies and best-effort disarm on detach/terminate, and acknowledgement/output flood deadlines) and `GdbRemote.RealGdbserverSession` against the Mingw gdbserver (`GdbRemote.*`); watchpoints verified on loopback mock only (no live `gdbserver`/`qemu -g`/`lldb-server` watchpoint trap test yet); `can_hardware_watchpoints` stays false until the stub accepts a watchpoint packet with `OK`; the socket code has POSIX and Windows paths | not run |
| Hardware watchpoints in the GUI | not yet | not yet | not yet | not yet |

## Library function signatures (G09)

| Capability | Status | Evidence |
|---|---|---|
| Generate a set from x86-64 and AArch64 ELF relocatable and shared objects, x86-64 PE COFF objects, and archives of them, PE import libraries included (`donkey-cli sig make`) | Done for functions with an extent, global, weak and local. An import library's stubs are reported, not signed. Mach-O, 32-bit objects and COFF for other machines are not read | `SignatureGen.*`, `cli.sig_make_*`, `fuzz_sig_object` |
| Match a set against a binary (`identify_functions`, `identify_at_starts`, `donkey-cli sig match`) | Partial: CLI runs `identify_at_starts` over analyzed function starts and 16-byte executable boundaries (16 MiB JSON cap, 1,000,000 candidate-start cap, refuses architecture mismatch before analysis). Byte-identical aliases are reported ambiguous and named nothing. No `--project` user-name filter in the CLI and no desktop UI yet | `Signatures.*`, `SignatureGen.AMatchInTheLinkedProgram*`, `cli.sig_match_musl_json`, `cli.sig_match_refuses_wrong_arch`, `cli.sig_match_refuses_bad_inputs` |
| Shipped signature sets | musl 1.2.4 (`signatures/musl-1.2.4.json`, MIT). On a static musl program, 34 of 67 known functions are named, 28 are ambiguous aliases, 5 are not matched, and none is named wrongly | `Signatures.IdentifyMuslFunctionsInAStaticBinary`, `cli.sig_match_musl_json` |

## Automation

| Surface | Status | Notes |
|---|---|---|
| `donkey-cli serve` (JSON-RPC 2.0, `donkey.rpc.v1`, stdin and stdout) | Implemented (G11-T1, G31-T1; `ir` G31-T3) | Read methods `hello`, `open`, `info`, `functions`, `strings`, `xrefs`, `disasm`, `callgraph`, `decompile`, `ir` (the verified IR as `donkey.ir.v1` JSON: stable op/condition/kind names, hex-string 64-bit values, conditional per-op fields, verified before emission), `bytes`, `search.bytes`, `search.immediate`, `search.text`, `types.list`, `type.applications`, `analyze`, `annotations.list` and `local_types.list` (with `--project`), and the write methods `rename`, `comment`, `bookmark`, `type.apply`, `make_code`, `make_data`, `define_string`, `define_string16`, `undefine`, `function_edit`, `local_rename`, `local_type`, `patch.stage`, `patch.list` (read) and `patch.export` (with `--project` and `--allow-write`; the patch methods keep session state and export writes only the destination file) are tested (`cli.serve_session`, `cli.serve_project`, `IrJson.*`, `RpcBackend.*`) and fuzzed (`fuzz_rpc`). Boundary writes invalidate the cached analysis and the next read re-analyses with the project's annotations, so a write is observable in the same session. Navigation (`ui.*`) and debugger (`debug.*`) methods are live-only (G31-T2) and return `rpc.method_not_found` here. See `docs/RPC.md` for the per-action coverage table |
| Desktop Script Console (same JSON-RPC dispatch, live session) | Partial (G31-T2) | The dispatch is shared (`donkey_rpc`) between this transport and the app's Script Console panel: request lines run on a scheduler worker against the live session (writes are undoable session edits, dirty until Save Project), `ui.*` navigation and enqueue-only `debug.*` queue to the render thread, and `debug.launch` only raises the consent modal. Checked by `RpcBackend.*`/`ScriptRunner.*` unit tests (backend equivalence including the `ir` method, session writes, stop-drops-result) and `ui.script_script_console`. Not done live: the type-store methods refuse `rpc.no_project` (no in-memory type store), and script-staged patches are local to the script session, not the Hex editor's |
| `donkey-cli batch <script.json>` | Implemented | Runs a JSON array of the same requests in one session (`cli.batch_script`) |
| `donkey-cli batch <directory> --before <requests.json> --after <requests.json>` (G31-T4) | Partial | Per file, in sorted path order over at most 10,000 files: fresh session, `open`, before script, forced analysis, after script, through the same `donkey_rpc` dispatch; one JSON object per file (`path`, `sha256`, `before`, `after`, first `error`) in a single array, a bad file or script error recorded and continued, exit 1 if any file errored. Writes need `--project --allow-write` and persist to that project (`cli.batch_script`). Not done: per-file timeouts (the sequential dispatch runs to completion; bounds are the file count, the loader size limit and the 16 MiB script cap) and any desktop surface |
| `donkey-cli project local-name` / `local-names` and `decompile --project` (local names, G12-T3) | Partial | Names a parameter (`arg:<index>`), a frame slot (`frame:<base>:<offset>`) or a register (`reg:<register>`: the whole register family, wherever it appears as a value operand; memory bases and indexes keep the register name) in a project, lists them, and shows them in the decompiler output (`cli.local_names`; over RPC the `local_rename` write method and `decompile`, `cli.serve_project`, G31-T1). A slot the decompiler did not recover gets a local from its accesses. The desktop Decompiler lists the lifted function's parameters and frame slots and renames them with F2, a row menu or a double click, undoable through the session (`ui.script_rename`). A register cannot be typed (`project.local_type_unsupported`). Not done: a per-live-range key (the variable number is allocation order and a defining address is not unique, so neither is sound), and DWARF register variables (GCC -O2 emits `.debug_loclists`, which no reader handles) |
| `donkey-cli project local-type` / `local-types`, `serve` `local_type` / `local_types.list` and `decompile --project` (local types, G12-T3) | Partial | Types a parameter or frame slot in a project (schema v10), by a type-store name or a declaration snippet (`char *`, `struct point *`) resolved through the type store and the bounded C declaration parser; unknown, function, `void` and incomplete-by-value types are refused. The decompiler prints the type in the signature and declaration lines with the local's final name (`cli.local_types`, `cli.serve_project`); untyped locals are unchanged. A slot the decompiler did not recover gets a local. The desktop Decompiler shows a Type column and types a local from the palette or a row menu, undoable through the session (`ui.script_localtype`); the Types panel lists a project's type store with declarations and ABI sizes, sets a chosen type on a local by id (`ui.script_types`), and adds/edits/removes user-defined types with located parse-error refusal, undo/redo and `save_project()` persistence via `Project::replace_types` (`Session.TypeStoreAddEditRemoveUndoRedoAndPersist`, `Session.TypeStoreRefusesNonUserAndAppliedTypesAndNoProject`, `ui.script_types_edit`; non-`User` types refuse edits and removals, in-use and applied types refuse removals honestly, and edits are rejected when a `FunctionPrototype` application would stop naming a function). Snippet-declared local types are not added to the store. Not done: register locals, the definition address in the key, snippet syntax for array/function-pointer declarators |
| Python client (`bindings/python`, optional) | Implemented (optional) | Typed wrappers for every `serve` method, including the G31-T1 write methods against a `--project --allow-write` server, tested against the built tool (`python.rpc_client`) |
| MCP stdio server adapter (`bindings/python/donkey/mcp_server.py`, optional, G37 #259) | Partial (optional) | Dependency-free stdlib Python 3 MCP stdio adapter (`initialize`, notifications, `ping`, `tools/list`, `tools/call`) wrapping all 35 `donkey-cli serve` methods (21 read-only including `emulate` / `donkey_emulate`, 14 write-gated requiring `--project --allow-write`, read-only by default, no `shell=True`, 16 MiB line/result caps, 64-level depth cap, duplicate-key/NaN/batch/UTF-8 rejection, `Complete`/`Partial`/`notes` preserved verbatim, no `debug.*`/`ui.*`, no LLM pseudocode). Tested end-to-end against the built CLI in `python.rpc_client` (`test_mcp_server.py`); Linux/macOS/AArch64 CI pending; MCP resources/prompts, mapped inputs/import hooks/debugger-stop start in `donkey_emulate`, and any native C++ entrypoint are not implemented |

## UI

Command palette (Ctrl/Cmd+Shift+P, G17-T1): the commands the menus run and a Show command per view, filtered by the words typed; a disabled command is listed but does not run. Checked by `ui.script_command_palette`.

Search window (G17-T2): byte patterns with `??` wildcards, an immediate number (decimal or 0x hex) and an ECMAScript regular expression over each instruction's "mnemonic operands" text. Searches run in the background, keep the newest result, cap the hits at 10,000 and can be cancelled. An immediate search reads every number in the operand text, so a displacement or an address can match as well. Checked by `search.*` (core) and `ui.script_search`.

Symbols window (G17-T3): every symbol of the image with its kind, binding and size, the readable name of each (raw name as the tooltip), and a case-insensitive word filter. Checked by `ui.script_symbols`.

Xref Graph window (G17-T4): the call neighbourhood of the selected function, callers on the left and callees on the right, one column per call depth (1 or 2), at most 64 functions. Built from the analysis's direct calls only: indirect calls are not drawn. Clicking a node navigates to it. Checked by `ui.script_xref_graph` against the CLI's call graph. Not yet: synchronised views (G17).

Theme window (G17): edits the seven colour tokens the built-in dark theme derived its palette from (accent, accent dim, window background, surface, surface highlight, text, dim text) and the font scale (0.5 to 2 times the display scale), through the shared colour and slider components (`components::color_field`, `components::float_field`). Changes apply live; a finished edit or Reset saves them to `theme.ini` in the configuration directory beside the dock `layout.ini` (`--config-dir` or the per-user preference path), loaded at startup, and a malformed file falls back per token to the built-in values. Reset restores the built-in tokens. Not editable: the remaining derived style colours and sizes that were not tokens of the built-in theme, and named theme presets. Checked by `ui.script_theme_save`/`_restore` (open, change the font scale through the window's apply-and-save path, assert the live style, reopen with the same config directory, reset).

Covered by the scripted UI tests (`docs/UI_TESTING.md`) on every platform
whose package job runs them: keyboard-only navigation, IME commit and
composition, focus changes, display-scale changes, display removal (where
the window manager allows an off-screen window), graphics device loss and
recreation, layout persistence, inline data/array/string/undefined rows in
Disassembly (`ui.script_data_inline`, `ui.script_utf16`; bounded 16-byte hex
preview, `(unmapped)` safe, Linux/macOS UI legs pending), and a 1,000,000-row
virtualised table. On
the former FreeBSD aarch64 job (dropped 2026-12-07), whose CI VM was emulated,
timing limits were not enforced and the two timing-only scripts (1,000,000-row
table, input latency under load) were not run.
Screen readers are not supported: Dear ImGui exposes no accessibility tree.

Data ranges (G12-T2, partial): `A` defines a NUL-terminated byte string, `W` a NUL-terminated
UTF-16LE string (both as data of their bytes, terminator included), and `Shift+D` an array. The
Data window lists and previews them. Covered by the scripted tests `data` and `utf16`. Not done:
the listing draws no data rows, and the decompiler does not print string literals.

## Type libraries (G22)

| What | Status | Evidence | Not done |
|---|---|---|---|
| Format and reader (T1) | Done | `TypeLib.*`, `fuzz_typelib` | |
| Generator (T2) | Done for musl | `TypeLibMake.*`, `cli.typelib_show_musl`; `tools/typelib/make-musl.sh` regenerates `typelibs/musl-1.2.4-x86_64-linux.dtl` byte for byte with `CREATED=2026-11-18`, `musl-dev` 1.2.4-2 and GCC 13.3.0 (checked on Ubuntu 24.04 x86-64 on 2026-11-20 by regenerating and comparing with the committed file using `cmp`) | FreeBSD and MinGW-w64 libraries; `.winmd`; function pointers (40 of the 223 musl declarations listed as skipped are refused for a parenthesised declarator, `pthread_create` among them; the others include variables, function definitions, names declared again, `__builtin_va_list` users, `_Complex` types, arrays without a size and what depends on them; the library lists every skipped declaration with its reason) |
| Applying a library to code (T3) | Done for import stubs of ELF x86-64 programs whose imports bind to a file the library provides (musl programs), and of PE x64 images (tested with a Win64 test library) | `TypeLib.AppliesALibraryPrototypeToAnImportedName` (a musl-linked fixture), `TypeLib.AppliesAWin64LibraryToPeImportThunks` (the MinGW fixture's msvcrt thunks), `TypeLib.ALibraryDoesNotApplyToAnotherCLibrary`, `TypeLib.AnUnshownProviderAppliesNothing`, `TypeLib.AUserPrototypeWinsOverTheLibraryInBothOrders`, `TypeLib.ALoadStoresItsTypesAndRecordTogether`, `TypeLibApply.*`, `cli.project_type_library_*`, `cli.decompile_notes_a_library_prototype`; on six Alpine 3.18 programs (musl 1.2.4) 727 of 2,428 stubs get a musl prototype, and on the seven glibc audit binaries none does (their imports bind to `libc.so.6`) | calls take a prototype's arguments only in the T4 subset below (x86-64 System V, through a stub, integer and pointer arguments); GOT/IAT calls without a stub; ordinal imports not seen on a fixture; Mach-O refused (its stubs are not bound); a library for glibc; no desktop UI |
| Typed arguments at calls (T4) | Partial: x86-64 System V calls through an import stub that a library prototype applies to, up to six integer, enum and pointer arguments and the result; on AArch64, direct calls and tail calls given a prototype, up to the eight argument registers, with a variadic call showing its fixed arguments only (`Ir.AArch64LibraryPrototype*`); a printf- or scanf-family variadic call also shows the integer arguments of a constant format string (G21-T4) | `TypeLibApply.RegisterPrototypeFollowsTypedefs`, `Ir.APrototypeWithoutASourceIsNotUsed`, `Ir.LibraryPrototypeSuppliesTheArgumentsOfAnImportCall`, `Ir.VariadicPrototypeLeavesTheCallPartial`, `Ir.VariadicCallCountsItsArgumentsFromAConstantFormatString`, `FormatString.*`, `Ir.UnreadArgumentRegisterWriteIsReportedAsAPossibleMismatch`, `Ir.ArgumentRegisterWithinThePrototypeIsNotAMismatch`, `Ir.CallerReadOfAnArgumentRegisterIsNotAnExtraArgument`, `Ir.APeCallTakesNoLibraryPrototype`, `Ir.APrototypeWithANonIntegerParameterIsNotUsed`, `Ir.VerifierAcceptsLibraryArgumentsAndRefusesUnsourcedOnes`, `cli.decompile_prints_library_call_arguments` (the musl program); 14,656 calls in 3,795 of 13,407 functions of six Alpine 3.18 (musl 1.2.4) programs, with 80 possible-mismatch notes | the caller stays Partial (an import is not executed); a call with an executable C library model (G21-T7) is run instead; GOT calls without a stub, AArch64 arguments past x7, Windows x64, floating-point, struct and stack arguments (a seventh integer parameter); a variadic call's floating-point and stack arguments, and a format that is not a constant of the block |