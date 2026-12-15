// G24-T6: the stack-delta measurement.
//
// `stack_deltas()` proves the stack pointer's offset at a statement, or leaves it unknown. This
// test measures a binary corpus - every function of the unstripped R1 binaries, or the functions
// a fixed sample lists (an entry of binaries.json with `sample_addresses`) - counting how many
// statements are proven and why the others are not, so the subset the dataflow covers is a
// number and not a claim. It runs only when DONKEY_R1_DIR names a work directory (an R1 work
// directory, or one holding a sample's binaries and a binaries.json) and
// DONKEY_STACK_DELTA_MEASURE=1: it is a measurement, not a check, and the ordinary test runs and
// the r1 CI job do not pay for it.
//
//   DONKEY_R1_DIR=/path/to/r1 DONKEY_STACK_DELTA_MEASURE=1
//     donkey_unit_tests --gtest_filter=StackDeltaMeasurement.*
//
// The unstripped binaries are measured by default; DONKEY_STACK_DELTA_VARIANTS=all measures the
// stripped copies too.
//
// The reasons of an unknown offset are read off the dataflow's public result and the IR:
//  - unreachable: the block has no path from the entry (a Partial function may also have lost it);
//  - join: the predecessors reach the block with different offsets, or one of them is unknown;
//  - propagated: every predecessor is unknown already, so the statement inherits an earlier gap;
//  - unmodelled: the statement writes the stack or frame pointer in a way the transfer does not
//    model (an `and rsp, -16` alignment, a `pop rbp`, an indexed `lea rsp`, ...);
//  - call: a call statement that leaves the stack pointer unknown (no model of the callee).

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "donkey/analysis/analysis.h"
#include "donkey/binary/image.h"
#include "donkey/core/json.h"
#include "donkey/core/result.h"
#include "donkey/ir/ir.h"
#include "donkey/ir/lift.h"
#include "donkey/ir/stack_delta.h"

namespace {

using donkey::Architecture;
using donkey::IrFunction;
using donkey::IrOp;
using donkey::IrOperandKind;
using donkey::IrStatement;
using donkey::JsonValue;
using donkey::StackDelta;
using donkey::StackDeltas;

/// One binary of binaries.json: the file under out/, its architecture and variant, and an
/// optional list of function starts to measure (empty means every function).
struct BinaryEntry {
  std::string file;
  std::string build;
  std::string architecture;
  std::string level;
  std::string variant;
  std::vector<std::uint64_t> addresses;
};

/// Where an unknown offset comes from.
struct Reasons {
  std::size_t unreachable = 0;
  std::size_t join_different = 0;
  std::size_t join_unknown = 0;
  std::size_t propagated = 0;
  std::size_t unmodelled = 0;
  std::size_t call = 0;
  std::size_t other = 0;
};

/// Per binary and in total: statements and their stack pointer offsets.
struct Measure {
  std::size_t functions = 0;
  std::size_t lifted = 0;
  std::size_t lift_failed = 0;
  /// When the entry lists addresses: how many were listed and how many were found.
  std::size_t listed = 0;
  std::size_t missing = 0;
  std::size_t delta_complete = 0;
  std::size_t statements = 0;
  std::size_t before_known = 0;
  std::size_t fully_known = 0;
  std::size_t unknown = 0;
  Reasons reasons;
  /// The share of a function's statements whose offset is fully known, by bucket:
  /// 100%, >= 90%, >= 75%, >= 50%, > 0, 0.
  std::array<std::size_t, 6> function_share{};
  std::size_t calls = 0;
  std::size_t calls_with_offset = 0;
  std::size_t stack_memory_operands = 0;
  std::size_t stack_memory_known = 0;
  std::size_t frame_memory_operands = 0;
  std::size_t frame_memory_known = 0;
  /// Distinct entry-relative slots per function, summed: stack-based ones (all), the ones seen
  /// while the frame pointer is unknown (recovered without a frame pointer), and frame-based
  /// ones.
  std::size_t stack_slots = 0;
  std::size_t stack_slots_without_frame = 0;
  std::size_t frame_slots = 0;
  /// The statements that made a register family unknown, by `op family`: `Sub rsp`,
  /// `Load rbp`, `And rsp`, ...
  std::map<std::string, std::size_t> unmodelled;

  void add(const Measure& other) {
    functions += other.functions;
    lifted += other.lifted;
    lift_failed += other.lift_failed;
    listed += other.listed;
    missing += other.missing;
    delta_complete += other.delta_complete;
    statements += other.statements;
    before_known += other.before_known;
    fully_known += other.fully_known;
    unknown += other.unknown;
    reasons.unreachable += other.reasons.unreachable;
    reasons.join_different += other.reasons.join_different;
    reasons.join_unknown += other.reasons.join_unknown;
    reasons.propagated += other.reasons.propagated;
    reasons.unmodelled += other.reasons.unmodelled;
    reasons.call += other.reasons.call;
    reasons.other += other.reasons.other;
    for (std::size_t i = 0; i < function_share.size(); ++i) {
      function_share[i] += other.function_share[i];
    }
    calls += other.calls;
    calls_with_offset += other.calls_with_offset;
    stack_memory_operands += other.stack_memory_operands;
    stack_memory_known += other.stack_memory_known;
    frame_memory_operands += other.frame_memory_operands;
    frame_memory_known += other.frame_memory_known;
    stack_slots += other.stack_slots;
    stack_slots_without_frame += other.stack_slots_without_frame;
    frame_slots += other.frame_slots;
    for (const auto& [key, count] : other.unmodelled) {
      unmodelled[key] += count;
    }
  }
};

bool read_file(const std::string& path, std::string& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return false;
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  out = buffer.str();
  return static_cast<bool>(in) || in.eof();
}

donkey::Result<std::vector<BinaryEntry>> read_binaries(const std::string& path) {
  std::string text;
  if (!read_file(path, text)) {
    return donkey::make_error<std::vector<BinaryEntry>>(donkey::Status::InvalidInput,
                                                        "r1.no_binaries", "cannot read " + path);
  }
  donkey::JsonLimits limits;
  limits.max_bytes = std::max<std::size_t>(text.size(), 1);
  limits.max_nodes = std::max<std::size_t>(text.size(), 1);
  auto parsed = donkey::parse_json(text, limits);
  if (!parsed) {
    return donkey::make_error<std::vector<BinaryEntry>>(
        donkey::Status::InvalidInput, "r1.bad_binaries",
        "binaries.json is not JSON: " + parsed.diagnostic().message);
  }
  const JsonValue* binaries = parsed.value().find("binaries");
  if (binaries == nullptr || !binaries->is_array()) {
    return donkey::make_error<std::vector<BinaryEntry>>(
        donkey::Status::InvalidInput, "r1.bad_binaries", "binaries.json has no binaries array");
  }
  const auto member = [](const JsonValue& object, std::string_view key) -> std::string {
    const JsonValue* value = object.find(key);
    return value != nullptr && value->is_string() ? value->text : std::string();
  };
  std::vector<BinaryEntry> entries;
  for (const JsonValue& item : binaries->items) {
    if (!item.is_object()) {
      continue;
    }
    BinaryEntry entry;
    entry.file = member(item, "file");
    entry.build = member(item, "build");
    entry.architecture = member(item, "architecture");
    entry.level = member(item, "level");
    entry.variant = member(item, "variant");
    if (const JsonValue* addresses = item.find("sample_addresses");
        addresses != nullptr && addresses->is_array()) {
      for (const JsonValue& address : addresses->items) {
        if (address.is_number()) {
          entry.addresses.push_back(static_cast<std::uint64_t>(address.number));
        }
      }
    }
    if (!entry.file.empty()) {
      entries.push_back(std::move(entry));
    }
  }
  return entries;
}

/// The register family of a name for the two families the dataflow follows. It mirrors the
/// lifter's families (src/ir/registers.h) for these registers only: the aliases of rsp and rbp on
/// x86 (the 16-bit `sp` is its own family), sp and x29 on AArch64.
std::string family_of(const std::string& name, Architecture architecture) {
  if (architecture == Architecture::AArch64) {
    if (name == "sp" || name == "wsp") {
      return "sp";
    }
    if (name == "x29" || name == "w29") {
      return "x29";
    }
    return name;
  }
  if (name == "rsp" || name == "esp" || name == "spl") {
    return "rsp";
  }
  if (name == "rbp" || name == "ebp" || name == "bpl") {
    return "rbp";
  }
  return name;
}

struct Families {
  std::string stack;
  std::string frame;
};

Families families_of(Architecture architecture) {
  return architecture == Architecture::AArch64 ? Families{"sp", "x29"} : Families{"rsp", "rbp"};
}

/// The blocks a block's last statement continues into. The same shape as the dataflow's own
/// (src/ir/stack_delta.cpp): the measurement must read the CFG the dataflow walked.
std::vector<std::uint32_t> successors(const IrFunction& function, std::size_t block) {
  std::vector<std::uint32_t> out;
  const std::size_t next = block + 1;
  if (function.blocks[block].statements.empty()) {
    if (next < function.blocks.size()) {
      out.push_back(static_cast<std::uint32_t>(next));
    }
    return out;
  }
  const IrStatement& last = function.blocks[block].statements.back();
  switch (last.op) {
    case IrOp::Return:
      break;
    case IrOp::Branch:
      out.push_back(last.a.block);
      break;
    case IrOp::CondBranch:
      out.push_back(last.b.block);
      if (next < function.blocks.size()) {
        out.push_back(static_cast<std::uint32_t>(next));
      }
      break;
    case IrOp::Switch:
      out.push_back(last.a.block);
      for (const donkey::IrSwitchCase& switch_case : last.switch_cases) {
        out.push_back(switch_case.target_block);
      }
      break;
    default:
      if (next < function.blocks.size()) {
        out.push_back(static_cast<std::uint32_t>(next));
      }
      break;
  }
  return out;
}

/// How a block is entered, from its predecessors' exit offsets.
enum class Entry {
  Known,
  JoinDifferent,  ///< two predecessors with different offsets
  JoinUnknown,    ///< one predecessor known, another unknown
  Propagated,     ///< every predecessor unknown already
  Unreachable,
};

std::vector<Entry> entry_kinds(const IrFunction& function, const StackDeltas& deltas) {
  const std::size_t count = function.blocks.size();
  std::vector<std::vector<std::uint32_t>> predecessors(count);
  for (std::size_t block = 0; block < count; ++block) {
    for (const std::uint32_t successor : successors(function, block)) {
      if (successor < count) {
        predecessors[successor].push_back(static_cast<std::uint32_t>(block));
      }
    }
  }
  // Reachability of the function's graph, independent of the dataflow's own traversal.
  std::vector<bool> reachable(count, false);
  std::vector<std::uint32_t> work;
  if (count != 0) {
    reachable[0] = true;
    work.push_back(0);
  }
  while (!work.empty()) {
    const std::uint32_t block = work.back();
    work.pop_back();
    for (const std::uint32_t successor : successors(function, block)) {
      if (successor < count && !reachable[successor]) {
        reachable[successor] = true;
        work.push_back(successor);
      }
    }
  }
  std::vector<Entry> kinds(count, Entry::Unreachable);
  for (std::size_t block = 0; block < count; ++block) {
    if (!reachable[block]) {
      continue;
    }
    if (block == 0) {
      kinds[block] = Entry::Known;
      continue;
    }
    std::optional<std::int64_t> one;
    bool different = false;
    bool unknown = false;
    for (const std::uint32_t predecessor : predecessors[block]) {
      const auto& statements = deltas.blocks[predecessor];
      const std::optional<std::int64_t> exit =
          statements.empty() ? std::nullopt : statements.back().after;
      if (!exit) {
        unknown = true;
      } else if (!one) {
        one = exit;
      } else if (*one != *exit) {
        different = true;
      }
    }
    if (different) {
      kinds[block] = Entry::JoinDifferent;
    } else if (one && unknown) {
      kinds[block] = Entry::JoinUnknown;
    } else if (!one) {
      kinds[block] = Entry::Propagated;
    } else {
      kinds[block] = Entry::Known;
    }
  }
  return kinds;
}

/// The reason a statement leaves the stack pointer unknown. `family` is the family of the
/// register the statement writes, when it writes one.
void classify(const IrStatement& statement, const Families& families, Measure& measure) {
  if (statement.op == IrOp::Call) {
    ++measure.reasons.call;
    return;
  }
  if (statement.dest.kind == IrOperandKind::Register) {
    const std::string family = families.stack;
    const std::string written = statement.dest.reg;
    if (written == family || written == families.frame ||
        // The x86 aliases the dataflow folds into these families.
        (family == "rsp" && (written == "esp" || written == "spl")) ||
        (family == "rbp" && (written == "ebp" || written == "bpl")) ||
        (family == "sp" && written == "wsp") || (family == "x29" && written == "w29")) {
      ++measure.reasons.unmodelled;
      std::string key = std::string(donkey::ir_op_name(statement.op)) + " " + written;
      if (statement.a.kind == IrOperandKind::Memory) {
        key += " <- [" + statement.a.reg;
        if (!statement.a.index.empty()) {
          key += " + " + statement.a.index + "*" + std::to_string(statement.a.scale);
        }
        key += "]";
      } else if (statement.a.kind == IrOperandKind::Register) {
        key += " <- " + statement.a.reg;
      }
      ++measure.unmodelled[key];
      return;
    }
  }
  ++measure.reasons.other;
}

void measure_function(const IrFunction& function, Architecture architecture, Measure& measure) {
  const Families families = families_of(architecture);
  const StackDeltas deltas = donkey::stack_deltas(function, architecture);
  if (deltas.blocks.size() != function.blocks.size()) {
    return;
  }
  const std::vector<Entry> entries = entry_kinds(function, deltas);
  std::size_t function_statements = 0;
  std::size_t function_known = 0;
  std::set<std::int64_t> stack_slots;
  std::set<std::int64_t> stack_slots_without_frame;
  std::set<std::int64_t> frame_slots;
  for (std::size_t block = 0; block < function.blocks.size(); ++block) {
    const std::vector<IrStatement>& statements = function.blocks[block].statements;
    // The last statement of this block whose exit is unknown while its entry was known: the
    // statement that lost the offset for everything after it (one forward pass, not a scan back
    // from every unknown statement).
    std::optional<std::size_t> breaker;
    for (std::size_t index = 0; index < statements.size(); ++index) {
      const IrStatement& statement = statements[index];
      const StackDelta& delta = deltas.blocks[block][index];
      const bool frame_known = block < deltas.frame_pointer.size() &&
                               index < deltas.frame_pointer[block].size() &&
                               deltas.frame_pointer[block][index].has_value();
      ++function_statements;
      ++measure.statements;
      if (delta.call) {
        ++measure.calls;
        measure.calls_with_offset += delta.before.has_value();
      }
      for (const donkey::IrOperand* operand :
           {&statement.dest, &statement.a, &statement.b, &statement.c}) {
        if (operand->kind != IrOperandKind::Memory || operand->reg.empty() ||
            !operand->index.empty()) {
          continue;
        }
        if (family_of(operand->reg, architecture) == families.stack) {
          ++measure.stack_memory_operands;
          measure.stack_memory_known += delta.before.has_value();
          if (delta.before) {
            const auto slot = *delta.before + static_cast<std::int64_t>(operand->constant);
            stack_slots.insert(slot);
            if (!frame_known) {
              stack_slots_without_frame.insert(slot);
            }
          }
        } else if (family_of(operand->reg, architecture) == families.frame) {
          ++measure.frame_memory_operands;
          measure.frame_memory_known += frame_known;
          if (frame_known) {
            frame_slots.insert(*deltas.frame_pointer[block][index] +
                               static_cast<std::int64_t>(operand->constant));
          }
        }
      }
      if (delta.before) {
        ++measure.before_known;
      }
      if (delta.before && delta.after) {
        ++function_known;
        ++measure.fully_known;
        continue;
      }
      ++measure.unknown;
      if (!delta.before) {
        switch (entries[block]) {
          case Entry::Unreachable:
            ++measure.reasons.unreachable;
            break;
          case Entry::JoinDifferent:
            ++measure.reasons.join_different;
            break;
          case Entry::JoinUnknown:
            ++measure.reasons.join_unknown;
            break;
          case Entry::Propagated:
            ++measure.reasons.propagated;
            break;
          case Entry::Known:
            // The entry is known, so an earlier statement of this block lost it.
            if (breaker) {
              classify(statements[*breaker], families, measure);
            } else {
              ++measure.reasons.other;
            }
            break;
        }
      } else {
        classify(statement, families, measure);
      }
      if (delta.before && !delta.after) {
        breaker = index;
      }
    }
  }
  if (function_statements != 0) {
    const std::size_t share = function_known == function_statements              ? 0
                              : function_known * 100 >= function_statements * 90 ? 1
                              : function_known * 100 >= function_statements * 75 ? 2
                              : function_known * 100 >= function_statements * 50 ? 3
                              : function_known > 0                               ? 4
                                                                                 : 5;
    ++measure.function_share[share];
  }
  ++measure.functions;
  ++measure.lifted;
  measure.delta_complete += deltas.complete;
  measure.stack_slots += stack_slots.size();
  measure.stack_slots_without_frame += stack_slots_without_frame.size();
  measure.frame_slots += frame_slots.size();
}

std::string percent(std::size_t part, std::size_t whole) {
  if (whole == 0) {
    return "n/a";
  }
  char text[32];
  std::snprintf(text, sizeof(text), "%.1f%%",
                100.0 * static_cast<double>(part) / static_cast<double>(whole));
  return text;
}

std::string row(const std::string& name, const Measure& measure) {
  char text[512];
  std::snprintf(text, sizeof(text),
                "| `%s` | %zu/%zu | %zu | %zu (%s) | %zu | %zu | %zu | %zu | %zu | %zu | %zu | %zu "
                "|\n",
                name.c_str(), measure.delta_complete, measure.lifted, measure.statements,
                measure.fully_known, percent(measure.fully_known, measure.statements).c_str(),
                measure.before_known, measure.reasons.join_different, measure.reasons.join_unknown,
                measure.reasons.propagated, measure.reasons.unmodelled, measure.reasons.call,
                measure.reasons.unreachable, measure.reasons.other);
  return text;
}

}  // namespace

TEST(StackDeltaMeasurement, Corpus) {
  const char* directory = std::getenv("DONKEY_R1_DIR");
  const char* enabled = std::getenv("DONKEY_STACK_DELTA_MEASURE");
  if (directory == nullptr || *directory == '\0') {
    GTEST_SKIP() << "R1 is not built here: set DONKEY_R1_DIR to the R1 work directory";
  }
  if (enabled == nullptr || std::string_view(enabled) != "1") {
    GTEST_SKIP() << "set DONKEY_STACK_DELTA_MEASURE=1 to run the stack-delta measurement";
  }
  auto binaries = read_binaries(std::string(directory) + "/binaries.json");
  ASSERT_TRUE(binaries) << binaries.diagnostic().message;
  ASSERT_FALSE(binaries.value().empty());

  Measure total;
  std::printf(
      "| Binary | Delta complete/lifted | Statements | Fully known | Before known | Join, "
      "different | Join, unknown | Propagated | Unmodelled | Call | Unreachable | Other |\n"
      "|---|---|---|---|---|---|---|---|---|---|---|---|\n");
  std::fflush(stdout);
  const char* variants = std::getenv("DONKEY_STACK_DELTA_VARIANTS");
  const bool all_variants = variants != nullptr && std::string_view(variants) == "all";
  for (const BinaryEntry& binary : binaries.value()) {
    // The stripped copy has the same code; the unstripped one is measured by default, and
    // DONKEY_STACK_DELTA_VARIANTS=all measures both.
    if (!all_variants && binary.variant != "unstripped") {
      continue;
    }
    const std::string path = std::string(directory) + "/out/" + binary.file;
    auto loaded = donkey::load_binary(path);
    if (!loaded) {
      std::printf("[StackDelta] %s: cannot load: %s\n", binary.file.c_str(),
                  loaded.diagnostic().message.c_str());
      continue;
    }
    auto analysed = donkey::analyze(loaded.value().image, loaded.value().data);
    if (!analysed) {
      std::printf("[StackDelta] %s: analysis failed: %s\n", binary.file.c_str(),
                  analysed.diagnostic().message.c_str());
      continue;
    }
    const donkey::BinaryImage& image = loaded.value().image;
    Measure measure;
    std::printf("[StackDelta] measuring %s (%zu functions)...\n", binary.file.c_str(),
                analysed.value().functions.size());
    std::fflush(stdout);
    // With a listed sample, only its functions are measured, and the ones the analysis did not
    // find are counted: the fixed list of 1,986 may not match the image's discovery.
    const std::vector<std::uint64_t> listed = binary.addresses;
    std::vector<bool> found(listed.size(), false);
    measure.listed = listed.size();
    std::size_t progress = 0;
    for (const donkey::Function& function : analysed.value().functions) {
      if (++progress % 200 == 0) {
        std::printf("[StackDelta]   %s: %zu/%zu functions\n", binary.file.c_str(), progress,
                    analysed.value().functions.size());
        std::fflush(stdout);
      }
      if (!listed.empty()) {
        const auto at = std::lower_bound(listed.begin(), listed.end(), function.address);
        if (at == listed.end() || *at != function.address) {
          continue;
        }
        found[static_cast<std::size_t>(at - listed.begin())] = true;
      }
      donkey::LiftOptions options;
      options.file_bytes = loaded.value().data;
      auto lifted = donkey::lift_function(image, analysed.value(), function, options);
      if (!lifted) {
        ++measure.lift_failed;
        continue;
      }
      measure_function(lifted.value(), image.architecture, measure);
    }
    measure.missing = static_cast<std::size_t>(std::count(found.begin(), found.end(), false));
    std::printf("%s\n", row(binary.file, measure).c_str());
    std::fflush(stdout);
    total.add(measure);
  }
  std::printf("\n");
  std::printf(
      "[StackDelta] totals: %zu functions measured (%zu Delta complete, %zu failed to lift), "
      "%zu statements, %zu fully known (%s), %zu with a known before offset (%s), %zu unknown\n",
      total.lifted, total.delta_complete, total.lift_failed, total.statements, total.fully_known,
      percent(total.fully_known, total.statements).c_str(), total.before_known,
      percent(total.before_known, total.statements).c_str(), total.unknown);
  if (total.listed != 0) {
    std::printf("[StackDelta] the listed sample: %zu functions, %zu not found by the analysis\n",
                total.listed, total.missing);
  }
  std::printf(
      "[StackDelta] unknown by reason: join different %zu, join unknown %zu, propagated %zu, "
      "unmodelled %zu, call %zu, unreachable %zu, other %zu\n",
      total.reasons.join_different, total.reasons.join_unknown, total.reasons.propagated,
      total.reasons.unmodelled, total.reasons.call, total.reasons.unreachable, total.reasons.other);
  std::printf(
      "[StackDelta] calls: %zu, with a known stack pointer %zu; stack-based memory operands: "
      "%zu, with a known offset %zu; frame-based: %zu, with a known frame pointer %zu\n",
      total.calls, total.calls_with_offset, total.stack_memory_operands, total.stack_memory_known,
      total.frame_memory_operands, total.frame_memory_known);
  std::printf(
      "[StackDelta] distinct slots: stack-based %zu, of them while the frame pointer is unknown "
      "%zu; frame-based %zu\n",
      total.stack_slots, total.stack_slots_without_frame, total.frame_slots);
  std::printf(
      "[StackDelta] functions by share of fully known statements: 100%% %zu, >=90%% %zu, "
      ">=75%% %zu, >=50%% %zu, >0 %zu, none %zu\n",
      total.function_share[0], total.function_share[1], total.function_share[2],
      total.function_share[3], total.function_share[4], total.function_share[5]);
  std::printf("[StackDelta] the statements that lost a register family, by op and register:\n");
  for (const auto& [key, count] : total.unmodelled) {
    std::printf("[StackDelta]   %zu %s\n", count, key.c_str());
  }
  EXPECT_GT(total.statements, 0U);
}
