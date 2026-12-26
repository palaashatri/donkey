#include "donkey/analysis/link_calls.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "donkey/binary/plt.h"

namespace donkey {
namespace {

std::string lowercase(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
  return text;
}

}  // namespace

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
        inputs[importer].image->format == BinaryFormat::MachO
            ? macho_stub_imports(*inputs[importer].image, inputs[importer].data)
            : plt_stub_imports(*inputs[importer].image, inputs[importer].data);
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
    // Every binding of this importer, by name: one name can be imported from more than one DLL.
    std::map<std::string, std::vector<const ImportBinding*>> bound;
    for (const ImportBinding& binding : linked.bindings) {
      if (binding.importer == importer) {
        bound[binding.name].push_back(&binding);
      }
    }
    // The DLL each import slot belongs to, and the slot of each import thunk, so a call is
    // matched to the binding of its own import, not to the first binding of its name.
    std::map<std::uint64_t, std::string> slot_module;
    for (const Symbol& symbol : inputs[importer].image->symbols) {
      if (symbol.imported && symbol.address != 0 && !symbol.module.empty()) {
        slot_module.emplace(symbol.address, symbol.module);
      }
    }
    std::map<std::uint64_t, std::uint64_t> thunk_slot;
    for (const Function& function : analyses[importer].functions) {
      if (function.import_slot != 0) {
        thunk_slot.emplace(function.address, function.import_slot);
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
    const auto bind = [&bound, &slot_module, &thunk_slot](ImportCall& call) {
      const auto found = bound.find(call.name);
      if (found == bound.end()) {
        return;
      }
      // The DLL of the import this stub or slot is for, when the image records it.
      std::string module;
      if (const auto slot = slot_module.find(call.stub); slot != slot_module.end()) {
        module = slot->second;
      } else if (const auto thunk = thunk_slot.find(call.stub); thunk != thunk_slot.end()) {
        if (const auto thunk_import = slot_module.find(thunk->second);
            thunk_import != slot_module.end()) {
          module = thunk_import->second;
        }
      }
      // A name imported from several DLLs is never attributed to the first one. Only the binding
      // of the call's own DLL is used; with no DLL to tell them apart (an ELF stub), a name with
      // several bindings stays unbound. Two bound candidates are ambiguous too.
      const std::vector<const ImportBinding*>& candidates = found->second;
      const ImportBinding* chosen = nullptr;
      for (const ImportBinding* binding : candidates) {
        if (binding->provider == kUnboundImport) {
          continue;
        }
        if (!module.empty() && lowercase(binding->library) != lowercase(module)) {
          continue;
        }
        if (chosen != nullptr) {
          return;
        }
        chosen = binding;
      }
      if (chosen == nullptr || (module.empty() && candidates.size() > 1)) {
        return;
      }
      call.provider = chosen->provider;
      call.to = chosen->address;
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
