#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "donkey/core/ids.h"
#include "donkey/core/status.h"
#include "donkey/decode/decode.h"

namespace donkey {

/// One protected range of a function, from its Itanium LSDA (G23-T4): the calls in
/// [start, end) may unwind to `landing_pad`, with the entry's action index. Exception handling
/// is not modelled in the IR, so a function with one is always Partial; the range is what the
/// CFG's LandingPad edges and the decompiler's note are made from.
struct ExceptionRange {
  std::uint64_t start = 0;
  std::uint64_t end = 0;
  std::uint64_t landing_pad = 0;
  std::uint64_t action = 0;
};

/// A seeded function. Extents are derived from reachable basic blocks, so they
/// are estimates: unresolved indirect jumps, overlapping code and analysis
/// limits make a function's true end unknowable without runtime information.
struct Function {
  FunctionId id;
  std::string name;
  std::uint64_t address = 0;
  /// Exclusive end address of the last reachable block. Only meaningful when
  /// `has_extent` is true.
  std::uint64_t end_address = 0;
  std::uint32_t block_count = 0;
  bool has_extent = false;
  bool exported = false;
  bool from_symbol = false;
  /// The start is an FDE of the image's `.eh_frame` (G23-T1): the compiler's unwind table names it.
  bool from_unwind = false;
  /// The start is a landing pad named by an Itanium LSDA call-site table (G23-T4): exception
  /// handler code that no ordinary branch reaches.
  bool from_exception_handler = false;
  /// The start is in the Mach-O LC_FUNCTION_STARTS table (G23-T3): the linker lists it.
  bool from_function_starts = false;
  /// The start is an entry of the Go pclntab (G25-T1): `.gopclntab` (ELF) or
  /// `__TEXT,__gopclntab` (Mach-O) names it, with the table's name when one was read.
  bool from_gopclntab = false;
  /// The start is an ELF initialisation or termination function (G24): DT_INIT, DT_FINI, an entry
  /// of an init, fini or preinit array, or the start of `.init` or `.fini`.
  bool from_init_fini = false;
  /// The start was found in a gap (G24): code no other function reaches, after a return, trap
  /// or padding, that no jump targets and that decodes to a terminator. No table or symbol names
  /// it, so it is a guess checked only by the measurement in docs/IDA_GAP_LEDGER.md.
  bool from_gap = false;
  /// The start is a code address stored in data (G24-T2): a relocation of a data section names
  /// it, or a pointer-sized word there lands on a decoded instruction boundary outside every
  /// known function. `data_pointer_evidence` says which and where.
  bool from_data_pointer = false;
  /// The evidence for `from_data_pointer`: `<source> at <hex place>`, for example
  /// `relocation at 0x2008` or `word at 0x2010`. Empty otherwise.
  std::string data_pointer_evidence;
  /// The start is the target of a direct jump out of another function (G24-T2): the target lay
  /// outside every known function and is laid out like a start, so the jump is a tail call and
  /// the code it reaches is a function of its own. `tail_call_site` is the jumping instruction.
  bool from_tail_call = false;
  std::uint64_t tail_call_site = 0;
  /// The start is a method `imp` of the Mach-O Objective-C metadata (G25-T3): a class-list
  /// method list names it. `name` is then `-[Class selector]` or `+[Class selector]`, unless
  /// a symbol or stub name at the same address wins.
  bool from_objc = false;
  /// The start was proven as the first (`main`) argument passed to `__libc_start_main` from the
  /// ELF entry point (`_start`).
  bool from_entry_main = false;
  bool estimated = true;
  /// The function is an import stub (G24-T4): a PLT entry (`.plt`, `.plt.sec`, `.plt.got`) whose
  /// relocation names the import it jumps to. `name` is then `<import>@plt`, and this field holds
  /// the import's own name, which the pseudocode prints as the call target.
  std::string import_name;
  /// For any PLT stub, the name its relocation names (G24-T4): the import, or, for a stub of an
  /// interposable function the image defines itself (libc's `free@plt`), that function's name.
  /// The pseudocode prints a call to the stub by it. Only `import_name` marks an import.
  std::string stub_target;
  /// For a stub that jumps through an import's slot (a PE IAT slot, or an ELF GOT slot named by a
  /// relocation), that slot's address; 0 for a PLT stub found by its relocation.
  std::uint64_t import_slot = 0;
  /// The function is a thunk (G24-T4): its only instruction is an unconditional direct jump to
  /// another function's start. `name` is then `j_` and the target's name, unless a symbol names it.
  bool thunk = false;
  std::uint64_t thunk_target = 0;
  /// A call to this function does not return (G24-T3): an import on the fixed list bound to a
  /// runtime library, or a function of the image whose every path ends in such a call or in an
  /// instruction that never falls through. `no_return_reason` is the evidence, for example
  /// `known-name:abort version:GLIBC_2.2.5 file:libc.so.6` or `propagated:every path calls abort`.
  bool no_return = false;
  std::string no_return_reason;
  /// The Itanium LSDA call-site ranges of this function (G23-T4), from the LSDA its FDE names.
  /// Each names a protected range and the landing pad its calls may unwind to. The handler code
  /// is seeded as its own function (`from_exception_handler`); this function is Partial because
  /// exception handling is not modelled.
  std::vector<ExceptionRange> exception_ranges;
};

struct BasicBlock {
  BasicBlockId id;
  FunctionId function;
  std::uint64_t address = 0;
  /// Exclusive end address.
  std::uint64_t end_address = 0;
  /// Index into AnalysisResult::instructions of the first instruction.
  std::uint32_t first_instruction = 0;
  std::uint32_t instruction_count = 0;
};

enum class CfgEdgeKind : std::uint8_t {
  Unknown = 0,
  Jump,
  ConditionalTrue,
  ConditionalFalse,
  Indirect,
  Call,
  JumpTable,  ///< one recovered target of a jump table
  /// An unconditional direct jump to another function's start or to an import stub (G24-T4): the
  /// target is not followed, because its code belongs to that function.
  TailCall,
  /// A call inside a region an exception table protects may transfer to this handler funclet
  /// (G23-T5): a SEH filter or body, or a C++ catch. The target is another function.
  ExceptionHandler,
  /// A call inside an Itanium LSDA protected range may unwind to this landing pad (G23-T4). The
  /// edge is not ordinary control flow: the handler runs only when the call throws, and the IR
  /// does not model exceptions, so the function stays Partial.
  LandingPad,
};

const char* cfg_edge_kind_name(CfgEdgeKind kind) noexcept;

struct CfgEdge {
  /// Address of the instruction that creates the edge.
  std::uint64_t from = 0;
  /// Target address, or 0 when the target is unknown (indirect branch).
  std::uint64_t to = 0;
  CfgEdgeKind kind = CfgEdgeKind::Unknown;
};

/// A jump table recovered from the code that indexes it: the bounds check
/// `cmp selector, N` + `ja/jae default`, then straight-line code that loads
/// a target from a table in the image and jumps to it. Every target was
/// computed by evaluating that code for each index with the table's bytes and
/// lands on a decoded instruction in executable code.
struct JumpTable {
  std::uint64_t jump_address = 0;    ///< the indirect jmp
  std::uint64_t check_address = 0;   ///< the cmp that bounds the selector
  std::uint64_t default_target = 0;  ///< where an out-of-range selector goes
  /// The compared operand (register or memory) as the decoder reported it;
  /// nothing between the check and the jump writes it.
  Operand selector;
  std::vector<std::uint64_t> targets;  ///< targets[i] for selector == i
  /// First byte of the table in the image and the size of one entry, when the entries the
  /// dispatch read are one contiguous block of equal-sized entries (G24-T5). 0 when the bytes
  /// the table covers could not be proven. The table covers `entry_size * targets.size()`
  /// bytes from `table_address`.
  std::uint64_t table_address = 0;
  std::uint8_t entry_size = 0;
};

/// The proven target set of one indirect call site (G21-T6-S2), joined over the paths that reach
/// it. The state says what the set is worth: an entry that could not be read, a value that is not
/// a function start, a path with no value, a loop or the path cap all keep the record incomplete.
/// An incomplete record is a lower bound and never resolves an edge.
struct IndirectCallTargets {
  enum class State : std::uint8_t {
    NoInformation = 0,  ///< no path proved a value set
    Empty,              ///< every path proved a finite set, and their union is empty
    Single,             ///< exactly one target, proved by every path
    Agreed,             ///< several targets, and every path proved the same set
    /// A union over paths that disagree, a path that proved no value, or a capped set (a loop,
    /// the path cap, or an unreadable entry): `targets` is then a lower bound, never the set.
    Joined,
  };
  std::uint64_t site = 0;
  /// Sorted and unique. A lower bound unless complete().
  std::vector<std::uint64_t> targets;
  State state = State::NoInformation;

  /// The record proves the whole target set: non-empty, every path agreed, no cap. Only then may
  /// a consumer read it for a signature (G21-T6-S3).
  [[nodiscard]] bool complete() const noexcept {
    return (state == State::Single || state == State::Agreed) && !targets.empty();
  }
};

const char* indirect_call_targets_state_name(IndirectCallTargets::State state) noexcept;

/// A range of constant data embedded in executable code (G24-T5): bytes a decoded
/// instruction of a reached function read through an address it computed - an x86-64
/// rip-relative memory operand, an AArch64 literal load, or a load through a register set
/// from `lea`/`adr`/`adrp`/`add`. Every read word is bounded by the access width, the
/// whole read lies in the same section as the reading instruction, and the read does not
/// overlap code that supports it (the reading instruction or its function's start). Such
/// a range is excluded from decoding like declared data: no instruction is decoded from
/// it and no function starts inside it.
struct LiteralPool {
  std::uint64_t address = 0;  ///< first byte of the range
  std::uint64_t size = 0;     ///< bytes in the range
};

struct ControlFlowGraph {
  /// Seeded functions with estimated extents, in the order they were seeded.
  std::vector<Function> functions;
  std::vector<BasicBlock> blocks;
  std::vector<CfgEdge> edges;
  std::vector<JumpTable> jump_tables;
  /// Constant data read out of executable code (G24-T5), merged and in address order.
  std::vector<LiteralPool> literal_pools;
  /// The proven target set of every indirect call site (G21-T6-S2), sorted by site. A record is
  /// a lower bound unless complete(); a Call edge exists only for a complete record's targets.
  std::vector<IndirectCallTargets> indirect_calls;
  /// The record of the call at `site`, or nullptr.
  [[nodiscard]] const IndirectCallTargets* indirect_call_at(std::uint64_t site) const noexcept;
  /// True when a limit was hit, code overlapped, or an indirect branch left
  /// successors unknown. Extents are then lower bounds, never exact.
  bool partial = false;
  std::vector<Diagnostic> diagnostics;
};

}  // namespace donkey
