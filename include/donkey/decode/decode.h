#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "donkey/binary/image.h"
#include "donkey/core/result.h"

namespace donkey {

enum class InstructionClass : std::uint8_t {
  Unknown = 0,
  Call,
  Jump,
  ConditionalJump,
  Return,
  Interrupt,
  Other,
};

const char* instruction_class_name(InstructionClass value) noexcept;

enum class OperandKind : std::uint8_t { Unknown = 0, Register, Immediate, Memory };

/// AArch64 operand shift/extend applied to the operand value. x86 leaves
/// `ShiftKind::None`. Only LSL/LSR/ASR are modelled by the lifter.
enum class ShiftKind : std::uint8_t { None = 0, Lsl, Lsr, Asr, Ror };

/// AArch64 extended-register operand (`w1, sxtw #2`): the low byte, half,
/// word or doubleword is zero- or sign-extended before the shift.
enum class ExtendKind : std::uint8_t { None = 0, Uxtb, Uxth, Uxtw, Uxtx, Sxtb, Sxth, Sxtw, Sxtx };

struct MemoryOperand {
  std::string base;
  std::string index;
  std::int32_t scale = 1;
  std::int64_t displacement = 0;
  /// Access width in bytes (1, 2, 4 or 8). 0 when unknown.
  std::uint8_t size = 0;
  /// AArch64 addressing writeback (`[sp, #-16]!` or `[sp], #16`). x86 leaves
  /// these false. A lifter must model the base update or not lift the access.
  bool writeback = false;
  /// True for post-index writeback (`[sp], #16`), false for pre-index (`!`).
  bool post_index = false;
  /// x86 only: segment override, "fs" or "gs" when the operand has one, empty
  /// otherwise. The displacement of an fs- or gs-relative operand is an offset
  /// into the thread block (thread-local storage, stack protector canary), not
  /// an address, so it must not be read as one. In 64-bit mode the CS, DS, ES
  /// and SS overrides have base 0 and are left empty. In 32-bit mode GS and FS
  /// are kept; the other overrides are left empty on the assumption of a flat
  /// model (Linux, Windows and the BSDs use one).
  std::string segment;
};

struct Operand {
  OperandKind kind = OperandKind::Unknown;
  /// Register name, lowercase (`rax`, `x0`); empty for immediates.
  std::string reg;
  std::int64_t immediate = 0;
  MemoryOperand memory;
  /// Operand width in bytes (1, 2, 4 or 8). 0 when unknown.
  std::uint8_t size = 0;
  /// AArch64 shift/extend applied to this operand. Ignored on x86.
  ShiftKind shift = ShiftKind::None;
  std::uint8_t shift_amount = 0;
  /// The register that holds the shift amount (`add r0, r1, r2, lsl r3`), else empty.
  std::string shift_register;
  ExtendKind extend = ExtendKind::None;
};

struct Instruction {
  std::uint64_t address = 0;
  std::uint8_t length = 0;
  std::array<std::uint8_t, 16> bytes{};
  std::string mnemonic;
  std::string operands;
  InstructionClass classification = InstructionClass::Unknown;
  std::optional<std::uint64_t> direct_target;
  /// Absolute addresses referenced through x86 RIP-relative or absolute memory
  /// operands, or folded AArch64 ADR/ADRP references.
  std::vector<std::uint64_t> data_references;
  /// Structured operands for the lifter. Empty when Capstone gave no detail.
  std::vector<Operand> structured_operands;
  /// x86 only: where the displacement and the immediate are encoded. A size of 0 means that the
  /// instruction encodes none; an encoded zero has a size.
  std::uint8_t disp_offset = 0;
  std::uint8_t disp_size = 0;
  std::uint8_t imm_offset = 0;
  std::uint8_t imm_size = 0;
};

struct DecodeStream {
  std::vector<Instruction> instructions;
  /// True when decoding stopped before the end of the input because of the
  /// caller's instruction limit. The reason is machine-readable.
  bool truncated = false;
  std::string stop_reason;
  /// Bytes that decode as no instruction (data in code, an encoding the
  /// decoder does not know). The sweep skips one instruction slot (4 bytes on
  /// AArch64, 1 on x86) and continues, so code after them is still found.
  std::uint64_t invalid_bytes = 0;
  std::uint64_t first_invalid_address = 0;
};

/// A single architecture decoder. Capstone handles are not thread-safe, so one
/// Decoder belongs to one worker thread; callers must not share instances.
class Decoder {
 public:
  ~Decoder();
  Decoder(Decoder&& other) noexcept;
  Decoder& operator=(Decoder&& other) noexcept;
  Decoder(const Decoder&) = delete;
  Decoder& operator=(const Decoder&) = delete;

  [[nodiscard]] static Result<Decoder> create(Architecture architecture, Endian endian,
                                              ArmMode arm_mode = ArmMode::Arm);

  [[nodiscard]] Result<Instruction> decode_one(std::span<const std::byte> bytes,
                                               std::uint64_t address) const;
  [[nodiscard]] Result<DecodeStream> decode(std::span<const std::byte> bytes, std::uint64_t address,
                                            std::size_t max_instructions) const;

  [[nodiscard]] Architecture architecture() const noexcept;
  [[nodiscard]] Endian endian() const noexcept;
  /// The ARM state the decoder was opened in (A32 or Thumb). Only meaningful for
  /// `Architecture::Arm`.
  [[nodiscard]] ArmMode arm_mode() const noexcept;

 private:
  struct Impl;
  explicit Decoder(std::unique_ptr<Impl> impl);

  std::unique_ptr<Impl> impl_;
};

/// Lowercase hex encoding of an instruction's bytes, without separators.
[[nodiscard]] std::string instruction_bytes_hex(const Instruction& instruction);

}  // namespace donkey
