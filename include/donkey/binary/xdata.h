#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

/// One decoded entry of a UNWIND_INFO's unwind code array (the UWOP_ operations of the x64
/// exception handling specification).
struct UnwindCode {
  std::uint8_t prolog_offset = 0;  ///< offset in the prolog (the code's first byte)
  std::uint8_t operation = 0;      ///< UWOP_* operation (0-6 and 8-10; 6 is the version 2 epilog)
  std::uint8_t info = 0;           ///< the operation's 4-bit info field
  /// What the operation describes: a register number (PUSH_NONVOL, SAVE_NONVOL, ...), a stack
  /// allocation size in bytes (ALLOC_SMALL, ALLOC_LARGE), or a frame offset (SET_FPREG).
  std::uint64_t operand = 0;
};

/// One scope-table record of a __C_specific_handler (SEH) exception handler, in virtual
/// addresses. It protects [begin, end): a fault there runs `handler` (the __except filter
/// expression) and then `jump_target` (the __except body).
struct SehScope {
  std::uint64_t begin = 0;
  std::uint64_t end = 0;
  std::uint64_t handler = 0;
  std::uint64_t jump_target = 0;
};

/// One catch clause of a __CxxFrameHandler3 or __CxxFrameHandler4 FuncInfo.
struct CxxCatch {
  std::uint32_t adjectives = 0;  ///< 1 const, 2 volatile, 4 reference, 8 by-reference-only
  /// Virtual address of the TypeDescriptor, 0 for catch(...).
  std::uint64_t type_descriptor = 0;
  /// The decorated name the TypeDescriptor holds (".?AVMyError@@"), empty for catch(...) or
  /// when it cannot be read. G10's MSVC RTTI reader names the same descriptor.
  std::string type_name;
  /// Displacement of the catch object from the establisher frame (not an address).
  std::uint32_t catch_object_offset = 0;
  std::uint64_t handler = 0;  ///< virtual address of the catch funclet
  /// Displacement of the frame from the establisher frame (not an address; 0 for FH4, which omits
  /// it from HandlerType4).
  std::uint32_t frame_offset = 0;
};

/// One try block of a FuncInfo and its catches.
struct CxxTryBlock {
  std::uint32_t try_low = 0;     ///< first state of the try body
  std::uint32_t try_high = 0;    ///< last state of the try body
  std::uint32_t catch_high = 0;  ///< last state of the catches
  std::vector<CxxCatch> catches;
};

/// One entry of a FuncInfo's IP-to-state map: the state of the code at `ip` (a virtual address)
/// until the next entry. It says which calls are inside a try block.
struct CxxIpState {
  std::uint64_t ip = 0;
  std::int32_t state = 0;
};

/// The language-specific data of a UNWIND_INFO's exception handler (the ExceptionData that
/// follows the handler RVA).
struct ExceptionData {
  enum class Kind : std::uint8_t {
    None = 0,
    SehScopeTable,  ///< __C_specific_handler: a scope table
    CxxFrameInfo3,  ///< __CxxFrameHandler3: a FuncInfo (magic 0x19930520/21/22)
    CxxFrameInfo4,  ///< __CxxFrameHandler4: a compressed FuncInfo4
    Unknown,  ///< a handler whose data is none of these (for example GCC's LSDA), or a FuncInfo
              ///< known only by the FH3/FH4-shared magic 0x19930522, which is not decoded
  };
  Kind kind = Kind::None;
  /// The handler's name, when the image imports it (the thunk at the handler address jumps
  /// through an import slot).
  std::string handler_name;
  /// The language data's RVA: the scope table's (it starts at the handler data field itself) or
  /// the FuncInfo's (the field holds a pointer to it, shared by a function and its funclets).
  std::uint32_t rva = 0;
  /// The scope table of a SEH handler. Records whose ranges or targets are invalid are left out
  /// and counted in `invalid_records`.
  std::vector<SehScope> seh_scopes;
  /// The try blocks and catches of a __CxxFrameHandler3 or __CxxFrameHandler4 FuncInfo.
  std::vector<CxxTryBlock> try_blocks;
  /// The FuncInfo's IP-to-state map, sorted by ip.
  std::vector<CxxIpState> ip_states;
  /// The FuncInfo's magic number (0 when there is none).
  std::uint32_t func_info_magic = 0;
  /// The handler's data was found but not decoded in full: a count, pointer or name ran past
  /// what could be read. `kind` is then still the recognised form, with what was read filled in.
  bool incomplete = false;
  /// Records of the scope table, or catches of a try block, that were rejected.
  std::size_t invalid_records = 0;
};

/// One function's unwind record and exception handler, read from .pdata and .xdata (G23-T5).
struct XdataFunction {
  std::uint64_t start = 0;
  std::uint64_t size = 0;
  /// The RUNTIME_FUNCTION's UNWIND_INFO RVA.
  std::uint32_t unwind_rva = 0;
  std::uint8_t version = 0;
  /// UNW_FLAG_EHANDLER (1), UNW_FLAG_UHANDLER (2), UNW_FLAG_CHAININFO (4).
  std::uint8_t flags = 0;
  std::uint8_t prolog_size = 0;
  std::uint8_t frame_register = 0;
  std::uint8_t frame_offset = 0;
  /// The unwind codes of the record and of the records it chains to, in chain order.
  std::vector<UnwindCode> codes;
  /// The RVA of each record chained to, in the order followed (empty without chain info).
  std::vector<std::uint32_t> chained_rvas;
  std::uint32_t handler_rva = 0;
  ExceptionData exception;
};

struct XdataReadResult {
  /// One entry per .pdata RUNTIME_FUNCTION that describes a function (a range that is not empty
  /// and an UNWIND_INFO that could be read), in directory order.
  std::vector<XdataFunction> functions;
  /// RUNTIME_FUNCTION entries in the exception directory.
  std::size_t entries = 0;
  /// Entries whose UNWIND_INFO is chained to another record (UNW_FLAG_CHAININFO).
  std::size_t chained = 0;
  /// Entries whose UNWIND_INFO or chain is unreadable, or whose chain loops.
  std::size_t malformed = 0;
  /// Functions with an exception handler.
  std::size_t handlers = 0;
  /// Handlers whose language-specific data was decoded (SEH scope tables, FuncInfo).
  std::size_t exception_data = 0;
  /// Handlers whose data was recognised but not decoded (an unknown handler, an ambiguous
  /// 0x19930522 magic without a handler name, or a truncated/incomplete structure).
  std::size_t undecoded_handlers = 0;
  /// The exception directory held more entries than `max_entries`, or the total unwind code
  /// count reached its cap: the rest is not read.
  bool truncated = false;
};

inline constexpr std::size_t kXdataMaxEntries = std::size_t{1} << 20;

/// Reads the UNWIND_INFO records and the language-specific exception data of an x64 PE image
/// (G23-T5): every .pdata RUNTIME_FUNCTION's unwind codes, chained records, handler flags, SEH
/// scope tables (__C_specific_handler), and C++ FuncInfo try blocks, catches and IP-to-state maps
/// (__CxxFrameHandler3 and __CxxFrameHandler4 when named by its handler). An unnamed FuncInfo
/// carrying only the FH3/FH4-shared magic 0x19930522 stays undecoded. The data is read, never
/// executed; handler code is described, not run. An image that is not PE32+ x86-64 yields an empty
/// result. The only error is a PE header that cannot be read.
[[nodiscard]] Result<XdataReadResult> read_xdata_of_image(
    const BinaryImage& image, std::span<const std::byte> file,
    std::size_t max_entries = kXdataMaxEntries);

/// Every handler target one function's exception data names (SEH filter and body funclets, C++
/// catch handlers), in .xdata order, without duplicates.
[[nodiscard]] std::vector<std::uint64_t> handler_targets(const XdataFunction& function);

}  // namespace donkey
