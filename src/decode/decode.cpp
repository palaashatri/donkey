#include "donkey/decode/decode.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
#include <string>
#include <utility>

#include <capstone/capstone.h>

#include "donkey/core/checked.h"

namespace donkey {
namespace {

// The RISC-V branches and jumps whose target is an offset from the instruction (`jal`, `j`, the
// conditional branches, their pseudo-instructions and compressed forms). `jalr`, `jr`, `c.jr` and
// `c.jalr` are indirect.
bool is_direct_riscv_branch(const std::string& mnemonic) {
  static const std::array<const char*, 22> kDirect = {
      "j",   "c.j",  "jal",  "c.jal", "beq",  "bne",  "blt",  "bge",  "bltu", "bgeu",   "bgt",
      "ble", "bgtu", "bleu", "beqz",  "bnez", "blez", "bgez", "bltz", "bgtz", "c.beqz", "c.bnez"};
  return std::find_if(kDirect.begin(), kDirect.end(),
                      [&mnemonic](const char* name) { return mnemonic == name; }) != kDirect.end();
}

// Capstone maps RISC-V `ret`, `j` and `jr` to CS_GRP_CALL (since they are aliases of `jalr`/`jal`)
// and leaves `c.jr ra` as CS_GRP_JUMP. Refine the class using the mnemonic and operands.
InstructionClass refine_riscv_class(const cs_insn& insn, const std::string& mnemonic,
                                    InstructionClass from_groups) {
  if (mnemonic == "ret") {
    return InstructionClass::Return;
  }
  const cs_riscv* detail = insn.detail != nullptr ? &insn.detail->riscv : nullptr;
  if (mnemonic == "c.jr") {
    if (detail != nullptr && detail->op_count == 1 && detail->operands[0].type == RISCV_OP_REG &&
        detail->operands[0].reg == RISCV_REG_RA) {
      return InstructionClass::Return;
    }
    return InstructionClass::Jump;
  }
  if (mnemonic == "c.jalr" || mnemonic == "c.jal") {
    return InstructionClass::Call;
  }
  if (mnemonic == "j" || mnemonic == "c.j" || mnemonic == "jr") {
    return InstructionClass::Jump;
  }
  if (mnemonic == "jal") {
    if (detail != nullptr && detail->op_count >= 2 && detail->operands[0].type == RISCV_OP_REG &&
        detail->operands[0].reg == RISCV_REG_ZERO) {
      return InstructionClass::Jump;
    }
    return InstructionClass::Call;
  }
  if (mnemonic == "jalr") {
    if (detail != nullptr && detail->op_count == 3 && detail->operands[0].type == RISCV_OP_REG &&
        detail->operands[0].reg == RISCV_REG_ZERO) {
      if (detail->operands[1].type == RISCV_OP_REG && detail->operands[1].reg == RISCV_REG_RA &&
          detail->operands[2].type == RISCV_OP_IMM && detail->operands[2].imm == 0) {
        return InstructionClass::Return;
      }
      return InstructionClass::Jump;
    }
    return InstructionClass::Call;
  }
  return from_groups;
}

// A32 and Thumb return forms that Capstone omits from CS_GRP_RET (`bx lr`, `pop {..., pc}`,
// `ldmfd/ldmia sp!, {..., pc}`, `mov pc, lr`). Conditional forms (e.g. `bxeq lr`) stay jumps so
// CFG fall-through is preserved.
InstructionClass refine_arm_class(const cs_insn& insn, const std::string& mnemonic,
                                  InstructionClass from_groups) {
  if (insn.detail == nullptr) {
    return from_groups;
  }
  const cs_arm& arm = insn.detail->arm;
  if (arm.cc != ARM_CC_AL && arm.cc != ARM_CC_INVALID) {
    return from_groups;
  }
  const auto has_pc_reg = [&arm](int start_index) {
    for (int i = start_index; i < arm.op_count; ++i) {
      if (arm.operands[i].type == ARM_OP_REG && arm.operands[i].reg == ARM_REG_PC) {
        return true;
      }
    }
    return false;
  };
  if (mnemonic == "bx" && arm.op_count == 1 && arm.operands[0].type == ARM_OP_REG &&
      arm.operands[0].reg == ARM_REG_LR) {
    return InstructionClass::Return;
  }
  if ((mnemonic == "pop" || mnemonic == "pop.w") && has_pc_reg(0)) {
    return InstructionClass::Return;
  }
  if ((mnemonic == "ldm" || mnemonic == "ldm.w" || mnemonic == "ldmia" || mnemonic == "ldmia.w" ||
       mnemonic == "ldmfd" || mnemonic == "ldmfd.w") &&
      arm.writeback && arm.op_count >= 2 && arm.operands[0].type == ARM_OP_REG &&
      arm.operands[0].reg == ARM_REG_SP && has_pc_reg(1)) {
    return InstructionClass::Return;
  }
  if (mnemonic == "mov" && arm.op_count == 2 && arm.operands[0].type == ARM_OP_REG &&
      arm.operands[0].reg == ARM_REG_PC && arm.operands[1].type == ARM_OP_REG &&
      arm.operands[1].reg == ARM_REG_LR) {
    return InstructionClass::Return;
  }
  return from_groups;
}

std::string safe_reg_name(csh handle, unsigned int reg) {
  const char* name = cs_reg_name(handle, reg);
  return name != nullptr ? std::string(name) : std::string();
}

/// The MIPS and PowerPC families, in their 32-bit and 64-bit forms (G13).
bool is_mips_family(Architecture architecture) {
  return architecture == Architecture::Mips32 || architecture == Architecture::Mips64;
}
bool is_ppc_family(Architecture architecture) {
  return architecture == Architecture::Ppc32 || architecture == Architecture::Ppc64;
}

// Capstone's group flags miss some MIPS32 and PowerPC32 control transfers: `jal` has none, `jr $ra`
// and `blr` are plain jumps, and PowerPC `bl` is a jump. For those two architectures the class is
// refined from the mnemonic and operands, and for PowerPC from the link bit (bit 0 of the
// instruction word), which `bl`, `bcl`, `bclrl` and `bcctrl` set.
InstructionClass refine_mips_or_ppc_class(const cs_insn& insn, Architecture architecture,
                                          Endian endian, const std::string& mnemonic,
                                          InstructionClass from_groups) {
  if (is_mips_family(architecture)) {
    static const std::array<const char*, 10> kLinking = {
        "jal", "jalx", "jalr", "jalr.hb", "bal", "balc", "bltzal", "bgezal", "bltzall", "bgezall"};
    for (const char* linking : kLinking) {
      if (mnemonic == linking) {
        return InstructionClass::Call;
      }
    }
    if (mnemonic == "jr" && insn.detail != nullptr && insn.detail->mips.op_count == 1 &&
        insn.detail->mips.operands[0].type == MIPS_OP_REG &&
        insn.detail->mips.operands[0].reg == MIPS_REG_RA) {
      return InstructionClass::Return;
    }
    return from_groups;
  }
  // PowerPC32: every instruction is 4 bytes, so the link bit is in the last byte when big-endian
  // and in the first when little-endian.
  if ((from_groups != InstructionClass::Jump && from_groups != InstructionClass::ConditionalJump) ||
      insn.size != 4) {
    return from_groups;
  }
  const std::uint8_t link_byte = endian == Endian::Big ? insn.bytes[3] : insn.bytes[0];
  if ((link_byte & 1U) != 0) {
    return InstructionClass::Call;
  }
  if (mnemonic == "blr") {
    return InstructionClass::Return;
  }
  return from_groups;
}

bool is_conditional_jump(Architecture architecture, const std::string& mnemonic) {
  if (is_mips_family(architecture)) {
    // `b`, `bal`, `bc`, `balc`, `j`, `jal`, `jalr` and `jr` always transfer control. The other
    // branch mnemonics test a register or a condition (`beq`, `bnez`, `bc1t`), so they fall
    // through.
    if (mnemonic == "b" || mnemonic == "bal" || mnemonic == "bc" || mnemonic == "balc" ||
        mnemonic == "j" || mnemonic == "jal" || mnemonic == "jalr" || mnemonic == "jr") {
      return false;
    }
    return !mnemonic.empty() && mnemonic.front() == 'b';
  }
  if (is_ppc_family(architecture)) {
    // `b`, `ba`, `bl`, `bla`, `bctr`, `bctrl`, `blr` and `blrl` always transfer control. The other
    // forms (`bc`, `bt`, `bf`, `bdnz`, and the conditional `bcctr`/`bclr`) can fall through.
    if (mnemonic == "b" || mnemonic == "ba" || mnemonic == "bl" || mnemonic == "bla" ||
        mnemonic == "bctr" || mnemonic == "bctrl" || mnemonic == "blr" || mnemonic == "blrl") {
      return false;
    }
    return !mnemonic.empty() && mnemonic.front() == 'b';
  }
  if (architecture == Architecture::X86 || architecture == Architecture::X86_64) {
    if (mnemonic == "jmp" || mnemonic == "call") {
      return false;
    }
    return !mnemonic.empty() && mnemonic.front() == 'j';
  }
  if (architecture == Architecture::AArch64) {
    if (mnemonic.rfind("b.", 0) == 0) {
      return true;
    }
    return mnemonic == "cbz" || mnemonic == "cbnz" || mnemonic == "tbz" || mnemonic == "tbnz";
  }
  if (architecture == Architecture::Arm) {
    // A32: `b`, `bl` and `bx` are unconditional. A condition code after the `b` makes the branch
    // conditional (`beq`, `blt`, `bhi`), and so does one after the link bit (`bleq`). The suffix
    // is tested whole first: `lt` is a condition, not a link bit followed by `t`. Thumb adds
    // `cbz`/`cbnz`, and spells wide branches with a `.w` suffix.
    static const std::array<const char*, 14> kConditions = {
        "eq", "ne", "cs", "cc", "mi", "pl", "vs", "vc", "hi", "ls", "ge", "lt", "gt", "le"};
    if (mnemonic == "cbz" || mnemonic == "cbnz") {
      return true;
    }
    if (mnemonic.empty() || mnemonic.front() != 'b') {
      return false;
    }
    const auto is_condition = [](const std::string& suffix) {
      return std::find_if(kConditions.begin(), kConditions.end(), [&suffix](const char* condition) {
               return suffix == condition;
             }) != kConditions.end();
    };
    std::string rest = mnemonic.substr(1);
    if (rest.size() > 2 && rest.compare(rest.size() - 2, 2, ".w") == 0) {
      rest.resize(rest.size() - 2);
    }
    if (is_condition(rest)) {
      return true;
    }
    // `bleq` links and `bxeq` exchanges; each falls through when the condition is false.
    return rest.size() > 1 && (rest.front() == 'l' || rest.front() == 'x') &&
           is_condition(rest.substr(1));
  }
  if (architecture == Architecture::RiscV64) {
    // The conditional branches of the base set, pseudo-instructions and compressed set.
    return mnemonic == "beq" || mnemonic == "bne" || mnemonic == "blt" || mnemonic == "bge" ||
           mnemonic == "bltu" || mnemonic == "bgeu" || mnemonic == "bgt" || mnemonic == "ble" ||
           mnemonic == "bgtu" || mnemonic == "bleu" || mnemonic == "beqz" || mnemonic == "bnez" ||
           mnemonic == "blez" || mnemonic == "bgez" || mnemonic == "bltz" || mnemonic == "bgtz" ||
           mnemonic == "c.beqz" || mnemonic == "c.bnez";
  }
  return false;
}

}  // namespace

const char* instruction_class_name(InstructionClass value) noexcept {
  switch (value) {
    case InstructionClass::Unknown:
      return "unknown";
    case InstructionClass::Call:
      return "call";
    case InstructionClass::Jump:
      return "jump";
    case InstructionClass::ConditionalJump:
      return "conditional_jump";
    case InstructionClass::Return:
      return "return";
    case InstructionClass::Interrupt:
      return "interrupt";
    case InstructionClass::Other:
      return "other";
  }
  return "unknown";
}

struct Decoder::Impl {
  csh handle = 0;
  Architecture architecture = Architecture::Unknown;
  Endian endian = Endian::Little;
  ArmMode arm_mode = ArmMode::Arm;
};

Decoder::Decoder(std::unique_ptr<Impl> impl) : impl_(std::move(impl)) {}

Decoder::~Decoder() {
  if (impl_ != nullptr && impl_->handle != 0) {
    cs_close(&impl_->handle);
  }
}

Decoder::Decoder(Decoder&& other) noexcept : impl_(std::move(other.impl_)) {}

Decoder& Decoder::operator=(Decoder&& other) noexcept {
  if (this != &other) {
    if (impl_ != nullptr && impl_->handle != 0) {
      cs_close(&impl_->handle);
    }
    impl_ = std::move(other.impl_);
  }
  return *this;
}

Result<Decoder> Decoder::create(Architecture architecture, Endian endian, ArmMode arm_mode) {
  cs_arch capstone_arch = CS_ARCH_ALL;
  cs_mode mode = CS_MODE_LITTLE_ENDIAN;
  switch (architecture) {
    case Architecture::X86:
      capstone_arch = CS_ARCH_X86;
      mode = CS_MODE_32;
      break;
    case Architecture::X86_64:
      capstone_arch = CS_ARCH_X86;
      mode = CS_MODE_64;
      break;
    case Architecture::AArch64:
      capstone_arch = CS_ARCH_ARM64;
      mode = CS_MODE_ARM;
      break;
    case Architecture::Arm:
      // A32 or Thumb, selected by the caller from the image's mode hints (G13).
      if (endian == Endian::Big) {
        return make_error<Decoder>(Status::Unsupported, "decode.big_endian_arm",
                                   "big-endian ARM images are not decoded");
      }
      capstone_arch = CS_ARCH_ARM;
      mode = arm_mode == ArmMode::Thumb ? CS_MODE_THUMB : CS_MODE_ARM;
      break;
    case Architecture::Mips32:
      // MIPS32 in either byte order. Branch delay slots are not modelled here (decoding only).
      capstone_arch = CS_ARCH_MIPS;
      mode = static_cast<cs_mode>(
          CS_MODE_MIPS32 | (endian == Endian::Big ? CS_MODE_BIG_ENDIAN : CS_MODE_LITTLE_ENDIAN));
      break;
    case Architecture::Ppc32:
      capstone_arch = CS_ARCH_PPC;
      mode = static_cast<cs_mode>(
          CS_MODE_32 | (endian == Endian::Big ? CS_MODE_BIG_ENDIAN : CS_MODE_LITTLE_ENDIAN));
      break;
    case Architecture::Mips64:
      capstone_arch = CS_ARCH_MIPS;
      mode = static_cast<cs_mode>(
          CS_MODE_MIPS64 | (endian == Endian::Big ? CS_MODE_BIG_ENDIAN : CS_MODE_LITTLE_ENDIAN));
      break;
    case Architecture::Ppc64:
      capstone_arch = CS_ARCH_PPC;
      mode = static_cast<cs_mode>(
          CS_MODE_64 | (endian == Endian::Big ? CS_MODE_BIG_ENDIAN : CS_MODE_LITTLE_ENDIAN));
      break;
    case Architecture::RiscV64:
      // With the compressed set, so the 16-bit instructions compilers emit by default decode too.
      if (endian == Endian::Big) {
        return make_error<Decoder>(Status::Unsupported, "decode.big_endian_riscv",
                                   "big-endian RISC-V images are not decoded");
      }
      capstone_arch = CS_ARCH_RISCV;
      mode = static_cast<cs_mode>(CS_MODE_RISCV64 | CS_MODE_RISCVC);
      break;
    default:
      return make_error<Decoder>(Status::Unsupported, "decode.unsupported_architecture",
                                 "no decoder is available for this architecture");
  }
  if (endian == Endian::Big && architecture == Architecture::AArch64) {
    mode = static_cast<cs_mode>(mode | CS_MODE_BIG_ENDIAN);
  } else if (endian == Endian::Big &&
             (architecture == Architecture::X86 || architecture == Architecture::X86_64)) {
    return make_error<Decoder>(Status::Unsupported, "decode.big_endian_x86",
                               "x86 images are always little-endian");
  }

  csh handle = 0;
  const cs_err opened = cs_open(capstone_arch, mode, &handle);
  if (opened != CS_ERR_OK) {
    return make_error<Decoder>(Status::Unsupported, "decode.capstone_open_failed",
                               cs_strerror(opened));
  }
  if (cs_option(handle, CS_OPT_DETAIL, CS_OPT_ON) != CS_ERR_OK) {
    cs_close(&handle);
    return make_error<Decoder>(Status::InternalError, "decode.capstone_detail_failed",
                               "could not enable instruction details");
  }

  auto impl = std::make_unique<Impl>();
  impl->handle = handle;
  impl->architecture = architecture;
  impl->endian = endian;
  impl->arm_mode = architecture == Architecture::Arm ? arm_mode : ArmMode::Arm;
  return Decoder(std::move(impl));
}

Architecture Decoder::architecture() const noexcept {
  return impl_ != nullptr ? impl_->architecture : Architecture::Unknown;
}

Endian Decoder::endian() const noexcept {
  return impl_ != nullptr ? impl_->endian : Endian::Little;
}

ArmMode Decoder::arm_mode() const noexcept {
  return impl_ != nullptr ? impl_->arm_mode : ArmMode::Arm;
}

Result<Instruction> Decoder::decode_one(std::span<const std::byte> bytes,
                                        std::uint64_t address) const {
  if (impl_ == nullptr || impl_->handle == 0) {
    return make_error<Instruction>(Status::InternalError, "decode.invalid_decoder",
                                   "decoder is not initialized", address);
  }
  if (bytes.empty()) {
    return make_error<Instruction>(Status::InvalidInput, "decode.empty_input",
                                   "no bytes available to decode", address);
  }
  const std::size_t available = std::min<std::size_t>(bytes.size(), 16);
  cs_insn* instruction = nullptr;
  const std::size_t count =
      cs_disasm(impl_->handle, reinterpret_cast<const std::uint8_t*>(bytes.data()), available,
                address, 1, &instruction);
  if (count == 0 || instruction == nullptr) {
    return make_error<Instruction>(
        Status::InvalidInput, "decode.invalid_instruction",
        std::string("invalid instruction: ") + cs_strerror(cs_errno(impl_->handle)), address);
  }

  Instruction result;
  result.address = instruction->address;
  result.length = static_cast<std::uint8_t>(instruction->size);
  std::memcpy(result.bytes.data(), instruction->bytes,
              std::min<std::size_t>(instruction->size, result.bytes.size()));
  result.mnemonic = instruction->mnemonic;
  result.operands = instruction->op_str;
  result.classification = InstructionClass::Other;

  if (cs_insn_group(impl_->handle, instruction, CS_GRP_CALL)) {
    result.classification = InstructionClass::Call;
  } else if (cs_insn_group(impl_->handle, instruction, CS_GRP_RET) ||
             cs_insn_group(impl_->handle, instruction, CS_GRP_IRET)) {
    result.classification = InstructionClass::Return;
  } else if (cs_insn_group(impl_->handle, instruction, CS_GRP_INT)) {
    result.classification = InstructionClass::Interrupt;
  } else if (cs_insn_group(impl_->handle, instruction, CS_GRP_JUMP)) {
    result.classification = is_conditional_jump(impl_->architecture, result.mnemonic)
                                ? InstructionClass::ConditionalJump
                                : InstructionClass::Jump;
  }

  if ((is_mips_family(impl_->architecture) || is_ppc_family(impl_->architecture)) &&
      instruction->detail != nullptr) {
    result.classification = refine_mips_or_ppc_class(
        *instruction, impl_->architecture, impl_->endian, result.mnemonic, result.classification);
  }

  if (impl_->architecture == Architecture::RiscV64) {
    result.classification =
        refine_riscv_class(*instruction, result.mnemonic, result.classification);
  }

  if (impl_->architecture == Architecture::Arm) {
    result.classification = refine_arm_class(*instruction, result.mnemonic, result.classification);
  }

  if ((impl_->architecture == Architecture::X86 || impl_->architecture == Architecture::X86_64) &&
      instruction->detail != nullptr) {
    const cs_x86_encoding& encoding = instruction->detail->x86.encoding;
    result.disp_offset = encoding.disp_offset;
    result.disp_size = encoding.disp_size;
    result.imm_offset = encoding.imm_offset;
    result.imm_size = encoding.imm_size;
  }

  if (result.classification == InstructionClass::Call ||
      result.classification == InstructionClass::Jump ||
      result.classification == InstructionClass::ConditionalJump) {
    const bool x86 =
        impl_->architecture == Architecture::X86 || impl_->architecture == Architecture::X86_64;
    if (x86 && instruction->detail != nullptr && instruction->detail->x86.op_count > 0) {
      const cs_x86_op& operand = instruction->detail->x86.operands[0];
      if (operand.type == X86_OP_IMM) {
        result.direct_target = static_cast<std::uint64_t>(operand.imm);
      }
    } else if (impl_->architecture == Architecture::Arm && instruction->detail != nullptr &&
               instruction->detail->arm.op_count > 0) {
      // A32 branches take their target as the immediate operand (`b #0x...`).
      for (int i = instruction->detail->arm.op_count - 1; i >= 0; --i) {
        const cs_arm_op& operand = instruction->detail->arm.operands[i];
        if (operand.type == ARM_OP_IMM) {
          result.direct_target = static_cast<std::uint64_t>(operand.imm);
          break;
        }
      }
    } else if ((is_mips_family(impl_->architecture) || is_ppc_family(impl_->architecture)) &&
               instruction->detail != nullptr) {
      // The target is the last immediate operand, and Capstone gives it as an address.
      const bool mips = is_mips_family(impl_->architecture);
      const std::uint8_t operand_count =
          mips ? instruction->detail->mips.op_count : instruction->detail->ppc.op_count;
      for (int i = static_cast<int>(operand_count) - 1; i >= 0; --i) {
        if (mips) {
          const cs_mips_op& operand = instruction->detail->mips.operands[i];
          if (operand.type == MIPS_OP_IMM) {
            result.direct_target = static_cast<std::uint64_t>(operand.imm);
            break;
          }
        } else {
          const cs_ppc_op& operand = instruction->detail->ppc.operands[i];
          if (operand.type == PPC_OP_IMM) {
            result.direct_target = static_cast<std::uint64_t>(operand.imm);
            break;
          }
        }
      }
    } else if (impl_->architecture == Architecture::RiscV64 && instruction->detail != nullptr &&
               instruction->detail->riscv.op_count > 0 && is_direct_riscv_branch(result.mnemonic)) {
      // RISC-V gives a branch's immediate as an offset from the instruction, not an address.
      // Only the direct forms have one: `jalr` takes its immediate from a register.
      for (int i = instruction->detail->riscv.op_count - 1; i >= 0; --i) {
        const cs_riscv_op& operand = instruction->detail->riscv.operands[i];
        if (operand.type == RISCV_OP_IMM) {
          result.direct_target = instruction->address + static_cast<std::uint64_t>(operand.imm);
          break;
        }
      }
    } else if (impl_->architecture == Architecture::AArch64 && instruction->detail != nullptr &&
               instruction->detail->arm64.op_count > 0) {
      // Direct branch targets are the trailing immediate operand: `b.eq target`,
      // `cbz x, target`, `tbz x, #bit, target`. Reading operands[0] would miss
      // cbz/cbnz/tbz/tbnz, whose first operand is the tested register.
      const int branch_operand_count = instruction->detail->arm64.op_count;
      const cs_arm64_op& branch_operand =
          instruction->detail->arm64.operands[branch_operand_count - 1];
      if (branch_operand.type == ARM64_OP_IMM) {
        result.direct_target = static_cast<std::uint64_t>(branch_operand.imm);
      }
    }
  }

  if (impl_->architecture == Architecture::X86 || impl_->architecture == Architecture::X86_64) {
    if (instruction->detail != nullptr) {
      for (int i = 0; i < instruction->detail->x86.op_count; ++i) {
        const cs_x86_op& operand = instruction->detail->x86.operands[i];
        Operand parsed;
        switch (operand.type) {
          case X86_OP_REG:
            parsed.kind = OperandKind::Register;
            parsed.reg = cs_reg_name(impl_->handle, operand.reg);
            parsed.size = static_cast<std::uint8_t>(operand.size);
            break;
          case X86_OP_IMM:
            parsed.kind = OperandKind::Immediate;
            parsed.immediate = operand.imm;
            parsed.size = static_cast<std::uint8_t>(operand.size);
            break;
          case X86_OP_MEM:
            parsed.kind = OperandKind::Memory;
            parsed.size = static_cast<std::uint8_t>(operand.size);
            if (operand.mem.base != X86_REG_INVALID) {
              parsed.memory.base = cs_reg_name(impl_->handle, operand.mem.base);
            }
            if (operand.mem.index != X86_REG_INVALID) {
              parsed.memory.index = cs_reg_name(impl_->handle, operand.mem.index);
            }
            parsed.memory.scale = operand.mem.scale;
            parsed.memory.displacement = operand.mem.disp;
            parsed.memory.size = parsed.size;
            if (operand.mem.segment == X86_REG_FS) {
              parsed.memory.segment = "fs";
            } else if (operand.mem.segment == X86_REG_GS) {
              parsed.memory.segment = "gs";
            }
            break;
          default:
            break;
        }
        result.structured_operands.push_back(std::move(parsed));

        if (operand.type != X86_OP_MEM) {
          continue;
        }
        if ((operand.mem.segment == X86_REG_FS || operand.mem.segment == X86_REG_GS) &&
            instruction->id != X86_INS_LEA) {
          // The displacement is an offset into the thread block, not an address. `lea`
          // ignores the segment, so its effective address is still a reference.
          continue;
        }
        if (operand.mem.base == X86_REG_RIP) {
          const std::uint64_t resolved =
              address + instruction->size + static_cast<std::uint64_t>(operand.mem.disp);
          result.data_references.push_back(resolved);
        } else if (impl_->architecture == Architecture::X86 &&
                   operand.mem.base == X86_REG_INVALID && operand.mem.index == X86_REG_INVALID) {
          result.data_references.push_back(static_cast<std::uint64_t>(operand.mem.disp));
        }
      }
    }
  } else if (impl_->architecture == Architecture::AArch64 && instruction->detail != nullptr) {
    for (int i = 0; i < instruction->detail->arm64.op_count; ++i) {
      const cs_arm64_op& operand = instruction->detail->arm64.operands[i];
      Operand parsed;
      switch (operand.shift.type) {
        case ARM64_SFT_LSL:
          parsed.shift = ShiftKind::Lsl;
          break;
        case ARM64_SFT_LSR:
          parsed.shift = ShiftKind::Lsr;
          break;
        case ARM64_SFT_ASR:
          parsed.shift = ShiftKind::Asr;
          break;
        case ARM64_SFT_ROR:
          parsed.shift = ShiftKind::Ror;
          break;
        default:
          break;
      }
      parsed.shift_amount = static_cast<std::uint8_t>(operand.shift.value & 0xFFU);
      switch (operand.ext) {
        case ARM64_EXT_UXTB:
          parsed.extend = ExtendKind::Uxtb;
          break;
        case ARM64_EXT_UXTH:
          parsed.extend = ExtendKind::Uxth;
          break;
        case ARM64_EXT_UXTW:
          parsed.extend = ExtendKind::Uxtw;
          break;
        case ARM64_EXT_UXTX:
          parsed.extend = ExtendKind::Uxtx;
          break;
        case ARM64_EXT_SXTB:
          parsed.extend = ExtendKind::Sxtb;
          break;
        case ARM64_EXT_SXTH:
          parsed.extend = ExtendKind::Sxth;
          break;
        case ARM64_EXT_SXTW:
          parsed.extend = ExtendKind::Sxtw;
          break;
        case ARM64_EXT_SXTX:
          parsed.extend = ExtendKind::Sxtx;
          break;
        default:
          break;
      }
      switch (operand.type) {
        case ARM64_OP_REG:
          parsed.kind = OperandKind::Register;
          parsed.reg = cs_reg_name(impl_->handle, operand.reg);
          // cs_arm64_op has no size field; the lifter infers width from the
          // register name (x0 = 64-bit, w0 = 32-bit).
          break;
        case ARM64_OP_IMM:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = operand.imm;
          break;
        case ARM64_OP_FP:
          // A floating-point immediate (fmov, fcmp with #0.0). The value is kept as
          // the bits of the double; the lifter converts it to the width it needs.
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = std::bit_cast<std::int64_t>(operand.fp);
          break;
        case ARM64_OP_MEM:
          parsed.kind = OperandKind::Memory;
          if (operand.mem.base != ARM64_REG_INVALID) {
            parsed.memory.base = cs_reg_name(impl_->handle, operand.mem.base);
          }
          if (operand.mem.index != ARM64_REG_INVALID) {
            parsed.memory.index = cs_reg_name(impl_->handle, operand.mem.index);
          }
          parsed.memory.displacement = operand.mem.disp;
          parsed.memory.size = parsed.size;
          parsed.memory.writeback = instruction->detail->arm64.writeback;
          parsed.memory.post_index = instruction->detail->arm64.post_index;
          break;
        default:
          break;
      }
      result.structured_operands.push_back(std::move(parsed));
    }
  } else if (impl_->architecture == Architecture::Arm && instruction->detail != nullptr) {
    const cs_arm& arm = instruction->detail->arm;
    for (int i = 0; i < arm.op_count; ++i) {
      const cs_arm_op& operand = arm.operands[i];
      Operand parsed;
      switch (operand.shift.type) {
        case ARM_SFT_LSL:
        case ARM_SFT_LSL_REG:
          parsed.shift = ShiftKind::Lsl;
          break;
        case ARM_SFT_LSR:
        case ARM_SFT_LSR_REG:
          parsed.shift = ShiftKind::Lsr;
          break;
        case ARM_SFT_ASR:
        case ARM_SFT_ASR_REG:
          parsed.shift = ShiftKind::Asr;
          break;
        case ARM_SFT_ROR:
        case ARM_SFT_ROR_REG:
          parsed.shift = ShiftKind::Ror;
          break;
        default:
          break;
      }
      // A `*_REG` shift takes its amount from a register, and `value` then names that
      // register: it is not an amount.
      if (operand.shift.type == ARM_SFT_LSL_REG || operand.shift.type == ARM_SFT_LSR_REG ||
          operand.shift.type == ARM_SFT_ASR_REG || operand.shift.type == ARM_SFT_ROR_REG) {
        parsed.shift_register = safe_reg_name(impl_->handle, operand.shift.value);
      } else {
        parsed.shift_amount = static_cast<std::uint8_t>(operand.shift.value & 0xFFU);
      }
      switch (operand.type) {
        case ARM_OP_REG:
          parsed.kind = OperandKind::Register;
          parsed.reg = safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.reg));
          break;
        case ARM_OP_IMM:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = operand.imm;
          break;
        case ARM_OP_FP:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = std::bit_cast<std::int64_t>(operand.fp);
          break;
        case ARM_OP_MEM: {
          parsed.kind = OperandKind::Memory;
          if (operand.mem.base != ARM_REG_INVALID) {
            parsed.memory.base =
                safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.mem.base));
          }
          if (operand.mem.index != ARM_REG_INVALID) {
            parsed.memory.index =
                safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.mem.index));
          }
          parsed.memory.scale = operand.mem.scale;
          // `[r1, -r2]` subtracts the index: a negative scale says so.
          if (operand.subtracted && operand.mem.index != ARM_REG_INVALID &&
              parsed.memory.scale > 0) {
            parsed.memory.scale = -parsed.memory.scale;
          }
          std::int64_t disp = operand.mem.disp;
          if (operand.subtracted && disp > 0) {
            disp = -disp;
          }
          parsed.memory.displacement = disp;
          parsed.memory.writeback = arm.writeback;
          parsed.memory.post_index = arm.post_index;
          if (operand.mem.base == ARM_REG_PC && operand.mem.index == ARM_REG_INVALID) {
            const std::uint64_t pc_base = impl_->arm_mode == ArmMode::Thumb
                                              ? ((address + 4U) & ~std::uint64_t{3})
                                              : (address + 8U);
            result.data_references.push_back(pc_base + static_cast<std::uint64_t>(disp));
          }
          break;
        }
        default:
          break;
      }
      result.structured_operands.push_back(std::move(parsed));
    }
  } else if (impl_->architecture == Architecture::RiscV64 && instruction->detail != nullptr) {
    const cs_riscv& rv = instruction->detail->riscv;
    for (int i = 0; i < rv.op_count; ++i) {
      const cs_riscv_op& operand = rv.operands[i];
      Operand parsed;
      switch (operand.type) {
        case RISCV_OP_REG:
          parsed.kind = OperandKind::Register;
          parsed.reg = safe_reg_name(impl_->handle, operand.reg);
          break;
        case RISCV_OP_IMM:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = operand.imm;
          break;
        case RISCV_OP_MEM:
          parsed.kind = OperandKind::Memory;
          if (operand.mem.base != RISCV_REG_INVALID) {
            parsed.memory.base = safe_reg_name(impl_->handle, operand.mem.base);
          }
          parsed.memory.displacement = operand.mem.disp;
          break;
        default:
          break;
      }
      result.structured_operands.push_back(std::move(parsed));
    }
  } else if (is_mips_family(impl_->architecture) && instruction->detail != nullptr) {
    const cs_mips& mips = instruction->detail->mips;
    for (int i = 0; i < mips.op_count; ++i) {
      const cs_mips_op& operand = mips.operands[i];
      Operand parsed;
      switch (operand.type) {
        case MIPS_OP_REG:
          parsed.kind = OperandKind::Register;
          parsed.reg = safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.reg));
          break;
        case MIPS_OP_IMM:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = operand.imm;
          break;
        case MIPS_OP_MEM:
          parsed.kind = OperandKind::Memory;
          if (operand.mem.base != MIPS_REG_INVALID) {
            parsed.memory.base =
                safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.mem.base));
          }
          parsed.memory.displacement = operand.mem.disp;
          break;
        default:
          break;
      }
      result.structured_operands.push_back(std::move(parsed));
    }
  } else if (is_ppc_family(impl_->architecture) && instruction->detail != nullptr) {
    const cs_ppc& ppc = instruction->detail->ppc;
    for (int i = 0; i < ppc.op_count; ++i) {
      const cs_ppc_op& operand = ppc.operands[i];
      Operand parsed;
      switch (operand.type) {
        case PPC_OP_REG:
          parsed.kind = OperandKind::Register;
          parsed.reg = safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.reg));
          break;
        case PPC_OP_IMM:
          parsed.kind = OperandKind::Immediate;
          parsed.immediate = operand.imm;
          break;
        case PPC_OP_MEM:
          parsed.kind = OperandKind::Memory;
          if (operand.mem.base != PPC_REG_INVALID) {
            parsed.memory.base =
                safe_reg_name(impl_->handle, static_cast<unsigned int>(operand.mem.base));
          }
          parsed.memory.displacement = operand.mem.disp;
          break;
        default:
          break;
      }
      result.structured_operands.push_back(std::move(parsed));
    }
  }

  cs_free(instruction, count);
  return result;
}

Result<DecodeStream> Decoder::decode(std::span<const std::byte> bytes, std::uint64_t address,
                                     std::size_t max_instructions) const {
  DecodeStream stream;
  // The smallest instruction slot: fixed 4-byte words on AArch64, A32, MIPS32 and PowerPC32,
  // 2 for Thumb and compressed RISC-V, 1 byte for variable-length x86.
  std::size_t slot = 1;
  if (impl_ != nullptr) {
    switch (impl_->architecture) {
      case Architecture::AArch64:
      case Architecture::Mips32:
      case Architecture::Ppc32:
      case Architecture::Mips64:
      case Architecture::Ppc64:
        slot = 4;
        break;
      case Architecture::Arm:
        slot = impl_->arm_mode == ArmMode::Thumb ? 2 : 4;
        break;
      case Architecture::RiscV64:
        slot = 2;
        break;
      default:
        break;
    }
  }
  std::size_t offset = 0;
  while (offset < bytes.size() && stream.instructions.size() < max_instructions) {
    auto instruction = decode_one(bytes.subspan(offset), address + offset);
    if (!instruction) {
      if (instruction.diagnostic().code != "decode.invalid_instruction") {
        stream.truncated = true;
        stream.stop_reason = instruction.diagnostic().code;
        break;
      }
      const std::size_t skip = std::min(slot, bytes.size() - offset);
      if (stream.invalid_bytes == 0) {
        stream.first_invalid_address = address + offset;
      }
      stream.invalid_bytes += skip;
      offset += skip;
      continue;
    }
    offset += instruction.value().length;
    stream.instructions.push_back(std::move(instruction.value()));
  }
  if (offset < bytes.size() && stream.instructions.size() >= max_instructions) {
    stream.truncated = true;
    stream.stop_reason = "decode.instruction_limit";
  }
  return stream;
}

std::string instruction_bytes_hex(const Instruction& instruction) {
  constexpr char kHex[] = "0123456789abcdef";
  std::string out;
  out.reserve(static_cast<std::size_t>(instruction.length) * 2);
  for (std::uint8_t i = 0; i < instruction.length && i < instruction.bytes.size(); ++i) {
    out.push_back(kHex[instruction.bytes[i] >> 4U]);
    out.push_back(kHex[instruction.bytes[i] & 0x0FU]);
  }
  return out;
}

}  // namespace donkey
