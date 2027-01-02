#pragma once

// The verified IR as versioned JSON (G31-T3): the machine-readable form of an
// `IrFunction` for scripts, over RPC (`ir` method, docs/RPC.md). The schema
// string is the version: bump `kIrJsonSchema` only with a documented schema
// change, and never emit enum ordinals -- op, condition and operand-kind
// fields carry the stable names from `ir_op_name`, `ir_condition_name` and
// `ir_operand_kind_name`. Addresses and 64-bit constants are hexadecimal
// strings, which a JSON number cannot hold past 2^53.

#include <string>
#include <string_view>

#include "donkey/core/result.h"
#include "donkey/ir/ir.h"

namespace donkey {

inline constexpr std::string_view kIrJsonSchema = "donkey.ir.v2";

/// Serializes `function` as one `donkey.ir.v2` JSON object (adding `structured_notes` with
/// machine-readable codes and optional hex instruction addresses alongside legacy `notes`). The
/// function is verified first: a verifier failure returns its diagnostic and emits nothing (never
/// a partial emission). A Partial function still yields its IR, with `partial`, `notes`, and
/// `structured_notes` verbatim.
[[nodiscard]] Result<std::string> ir_to_json(const IrFunction& function);

}  // namespace donkey
