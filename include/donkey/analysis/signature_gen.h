#pragma once

// Signature generation (G09-T2): makes a `donkey.signatures.v1` set from the functions of
// ELF relocatable objects (`.o`), ELF shared objects (`.so`), PE COFF objects and static
// archives (`.a`, `.lib`, including PE import libraries), for x86-64 and AArch64 ELF and
// x86-64 COFF. The bytes a relocation patches become the function's wildcards, so a
// function that a build links at another address, or calls through another address, still
// matches (docs/SIGNATURES.md). The file is only read: nothing is laid out, relocated or
// run.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/analysis/signatures.h"
#include "donkey/core/result.h"

namespace donkey {

struct SignatureGenOptions {
  std::string library;  ///< required: the library's name, as the set's `library` field
  std::string version;  ///< required: the library's version
  std::string license;  ///< required: the licence of the library, as the set's `license` field
};

struct SignatureGenResult {
  SignatureSet set;                ///< the signatures, in member and then symbol order
  std::size_t functions = 0;       ///< function symbols examined
  std::size_t skipped = 0;         ///< functions, and members, left out; each has a note
  std::vector<std::string> notes;  ///< why each was left out, at most kMaxSignatureNotes of them
  bool partial = false;            ///< reading stopped early: a malformed or over-limit table
};

/// The most notes one generation keeps. Further skips are counted in `skipped` only.
inline constexpr std::size_t kMaxSignatureNotes = 64;

/// Signatures for the functions in `file`, which is one object file or a static archive:
/// an ELF relocatable object or shared object (x86-64 or AArch64), a PE COFF object, or an
/// archive of them (an import library included). Global, weak and local functions with an
/// extent are named; the set's architecture is the object's. Errors: `sig.options` (an
/// empty or over-long library, version or licence), `sig.input` (the file is none of these
/// formats), `sig.not_relocatable` (an ELF executable or PIE, or a PE image), `sig.machine`
/// (another architecture, or not 64-bit little-endian ELF), `sig.truncated` (a header or
/// table lies outside the file), and the archive reader's codes.
[[nodiscard]] Result<SignatureGenResult> generate_signatures(std::span<const std::byte> file,
                                                             const SignatureGenOptions& options);

}  // namespace donkey
