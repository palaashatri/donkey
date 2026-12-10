#pragma once

// CMSIS-SVD subset reader (G30-T3): peripheral, register, field and interrupt
// names from a user-supplied SVD file. The caller reads the file (the CLI caps
// it at 16 MiB) and parses that span with `read_svd`; the library never opens a
// vendor path itself and no SVD file is bundled with Donkey. A hand-written
// bounded scanner is used (there is no XML library in the build, and T3 adds
// none): unknown elements are skipped by subtree, nesting is capped, the five
// predefined entities are decoded, and CDATA / any other entity is refused
// with an `svd.` code rather than half-parsed.
//
// Read: `peripheral` (`name`, `baseAddress`, `addressBlock/size` recorded,
// `derivedFrom` resolved to an earlier peripheral with a chain cap and cycle
// refusal), its `register`s (`name`, `addressOffset`; `description` dropped)
// and `interrupt`s (`name`, `value`), and register `field`s (`name` and
// `bitOffset`/`bitWidth` or `bitRange`, normalised to offset/width).
// Not read: `enumeratedValues`, `dim`/`dimIndex` array expansion, clusters,
// `alternateRegister`, access/read/write enums. Those elements are skipped as
// unknown subtrees; no array/register is expanded from them.

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "donkey/core/result.h"

namespace donkey {

struct SvdField {
  std::string name;
  std::uint64_t bit_offset = 0;  ///< normalised: `bitRange` lsb becomes this
  std::uint64_t bit_width = 0;   ///< normalised: `bitRange` msb-lsb+1 becomes this
};

struct SvdRegister {
  std::string name;
  std::uint64_t address_offset = 0;
  std::vector<SvdField> fields;
};

struct SvdInterrupt {
  std::string name;
  std::uint64_t value = 0;  ///< IRQ number; the vector index is 16 + value
  std::string peripheral;   ///< name of the peripheral that declares it
};

struct SvdPeripheral {
  std::string name;
  std::uint64_t base_address = 0;
  bool has_base_address = false;
  std::uint64_t address_block_size = 0;  ///< `addressBlock/size`, recorded only
  bool has_address_block_size = false;
  /// The `derivedFrom` target as written, empty when the peripheral declares
  /// none. When present it names an earlier peripheral (see `read_svd`).
  std::string derived_from;
  std::vector<SvdRegister> registers;    ///< registers declared on this peripheral
  std::vector<SvdInterrupt> interrupts;  ///< interrupts declared on this peripheral
};

struct SvdIndex {
  std::vector<SvdPeripheral> peripherals;  ///< in declaration order
  std::vector<SvdInterrupt> interrupts;    ///< every declared interrupt, in order

  [[nodiscard]] const SvdPeripheral* find_peripheral(const std::string& name) const noexcept;
  /// The immediate `derivedFrom` source of `peripheral`, or nullptr when it
  /// has no `derivedFrom`, the target is undeclared, or it names itself. A
  /// parsed index additionally guarantees every `derivedFrom` named an
  /// earlier peripheral with a chain of at most the configured cap, which
  /// already excludes cycles; the chain-walking helpers guard again so a
  /// hand-built index cannot loop them.
  [[nodiscard]] const SvdPeripheral* derived_source(const SvdPeripheral& peripheral) const noexcept;
  /// The peripheral whose register list `peripheral` effectively uses: its own
  /// when it declares registers, else the source's (recursively). nullptr on a
  /// broken chain; `peripheral` itself when it declares registers or no source.
  [[nodiscard]] const SvdPeripheral* effective_registers_source(
      const SvdPeripheral& peripheral) const noexcept;
  /// `peripheral`'s own base address, or its source chain's first declared one.
  [[nodiscard]] bool effective_base_address(const SvdPeripheral& peripheral,
                                            std::uint64_t& out) const noexcept;
};

struct SvdOptions {
  std::size_t max_peripherals = 4096;
  std::size_t max_registers = 65536;
  std::size_t max_interrupts = 65536;
  std::size_t max_fields = 262144;
  std::size_t max_name_bytes = 128;
  std::size_t max_depth = 32;
  std::size_t max_elements = 1000000;
  std::size_t max_derived_chain = 8;
};

/// Parses `data` as the CMSIS-SVD subset above. Errors are `InvalidInput`
/// (or `ResourceLimit` for a cap) with a code under `svd.`: `svd.truncated`,
/// `svd.bad_document`, `svd.bad_markup`, `svd.bad_attribute`,
/// `svd.bad_entity`, `svd.cdata_refused`, `svd.mismatched_tag`, `svd.too_deep`,
/// `svd.too_many_elements`, `svd.too_many_peripherals`, `svd.too_many_registers`,
/// `svd.too_many_fields`, `svd.too_many_interrupts`, `svd.name_too_long`, `svd.bad_number`,
/// `svd.bad_peripheral`, `svd.bad_register`, `svd.bad_field`,
/// `svd.bad_interrupt`, `svd.duplicate_peripheral`,
/// `svd.unknown_derived_from`, `svd.derived_cycle`,
/// `svd.derived_chain_too_long`.
[[nodiscard]] Result<SvdIndex> read_svd(std::span<const std::byte> data,
                                        const SvdOptions& options = {});

}  // namespace donkey
