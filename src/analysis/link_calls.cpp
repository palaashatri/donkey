#include "donkey/analysis/link_calls.h"

#include <map>
#include <string>
#include <utility>

#include "donkey/binary/plt.h"

namespace donkey {

Result<std::vector<ImportCall>> resolve_import_calls(std::span<const LinkInput> inputs,
                                                     const LinkResult& linked,
                                                     std::span<const AnalysisResult> analyses) {
  if (analyses.size() != inputs.size()) {
    return make_error<std::vector<ImportCall>>(
        Status::InvalidInput, "link.analyses_mismatch",
        "one analysis is needed for each link input, in the same order");
  }
  std::vector<ImportCall> calls;
  for (std::size_t importer = 0; importer < inputs.size(); ++importer) {
    if (inputs[importer].image == nullptr) {
      continue;
    }
    std::map<std::uint64_t, std::string> stubs =
        plt_stub_imports(*inputs[importer].image, inputs[importer].data);
    // A PE import thunk (`jmp *slot(%rip)`) is a stub too: the analysis names it by its import.
    // A PLT stub is already in the map, so emplacing never renames one.
    for (const Function& function : analyses[importer].functions) {
      if (!function.import_name.empty()) {
        stubs.emplace(function.address, function.import_name);
      }
    }
    // The slots an indirect call or jump can read: a GOT slot of an ELF image, or an IAT slot of a
    // PE image. The analysis names both.
    const std::map<std::uint64_t, std::string>& slots = analyses[importer].import_slots;
    if (stubs.empty() && slots.empty()) {
      continue;
    }
    // The export each of this importer's imports is bound to, by name.
    std::map<std::string, const ImportBinding*> bound;
    for (const ImportBinding& binding : linked.bindings) {
      if (binding.importer == importer) {
        bound.emplace(binding.name, &binding);
      }
    }
    // Each indirect call or jump of this importer, by address, with its kind. A GOT or IAT slot is
    // reached by one of these: `call *slot(%rip)` is a call through the slot, and a plain load of
    // the slot (`mov slot(%rip), %rax`) is not a transfer of control, so it is not listed.
    std::map<std::uint64_t, XrefKind> indirect;
    for (const Instruction& instruction : analyses[importer].instructions) {
      if (instruction.direct_target.has_value()) {
        continue;
      }
      if (instruction.classification == InstructionClass::Call) {
        indirect.emplace(instruction.address, XrefKind::Call);
      } else if (instruction.classification == InstructionClass::Jump) {
        indirect.emplace(instruction.address, XrefKind::Jump);
      }
    }
    const auto bind = [&bound](ImportCall& call) {
      if (const auto found = bound.find(call.name); found != bound.end()) {
        if (found->second->provider != kUnboundImport) {
          call.provider = found->second->provider;
          call.to = found->second->address;
        }
      }
    };
    for (const Xref& xref : analyses[importer].xrefs) {
      if (xref.kind == XrefKind::Call || xref.kind == XrefKind::Jump) {
        const auto stub = stubs.find(xref.to);
        if (stub == stubs.end()) {
          continue;
        }
        ImportCall call;
        call.importer = importer;
        call.from = xref.from;
        call.kind = xref.kind;
        call.stub = xref.to;
        call.name = stub->second;
        bind(call);
        calls.push_back(std::move(call));
      } else if (xref.kind == XrefKind::Data) {
        const auto slot = slots.find(xref.to);
        if (slot == slots.end()) {
          continue;
        }
        const auto transfer = indirect.find(xref.from);
        if (transfer == indirect.end()) {
          continue;
        }
        ImportCall call;
        call.importer = importer;
        call.from = xref.from;
        call.kind = transfer->second;
        call.stub = xref.to;
        call.name = slot->second;
        bind(call);
        calls.push_back(std::move(call));
      }
    }
  }
  return calls;
}

}  // namespace donkey
