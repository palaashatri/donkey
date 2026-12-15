// libFuzzer entry point for the CMSIS-SVD subset reader (G30-T3). Every input
// is parsed as an SVD document; the harness asserts an accepted index stays
// within the reader's caps, every name fits the length cap, and every
// derivedFrom resolves to an earlier peripheral within the chain cap.
//
// Build: cmake --preset fuzz-macos
// Run:   build/fuzz-macos/fuzz_svd tests/fuzz/corpus/svd -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string>
#include <unordered_set>

#include "donkey/binary/svd.h"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::byte> bytes(reinterpret_cast<const std::byte*>(data), size);
  const donkey::SvdOptions options;
  const auto index = donkey::read_svd(bytes, options);
  if (!index) {
    if (index.diagnostic().code.empty()) {
      std::abort();
    }
    return 0;
  }
  const donkey::SvdIndex& svd = index.value();
  if (svd.peripherals.size() > options.max_peripherals ||
      svd.interrupts.size() > options.max_interrupts) {
    std::abort();
  }
  std::size_t registers = 0;
  for (std::size_t i = 0; i < svd.peripherals.size(); ++i) {
    const donkey::SvdPeripheral& peripheral = svd.peripherals[i];
    if (peripheral.name.size() > options.max_name_bytes) {
      std::abort();
    }
    registers += peripheral.registers.size();
    for (const donkey::SvdRegister& reg : peripheral.registers) {
      if (reg.name.size() > options.max_name_bytes) {
        std::abort();
      }
      for (const donkey::SvdField& field : reg.fields) {
        if (field.name.size() > options.max_name_bytes) {
          std::abort();
        }
      }
    }
    if (!peripheral.derived_from.empty()) {
      // Must resolve to a strictly earlier peripheral, chain within the cap.
      std::unordered_set<std::string> seen{peripheral.name};
      std::string cursor = peripheral.derived_from;
      bool resolved = false;
      for (std::size_t depth = 1; depth <= options.max_derived_chain; ++depth) {
        if (!seen.insert(cursor).second) {
          std::abort();  // a cycle must never survive the parser
        }
        const donkey::SvdPeripheral* source = svd.find_peripheral(cursor);
        if (source == nullptr) {
          break;
        }
        std::size_t source_index = 0;
        for (; source_index < svd.peripherals.size(); ++source_index) {
          if (&svd.peripherals[source_index] == source) {
            break;
          }
        }
        if (source_index >= i) {
          std::abort();  // derivedFrom must name an earlier peripheral
        }
        if (source->derived_from.empty()) {
          resolved = true;
          break;
        }
        cursor = source->derived_from;
      }
      if (!resolved) {
        std::abort();
      }
    }
  }
  if (registers > options.max_registers) {
    std::abort();
  }
  for (const donkey::SvdInterrupt& interrupt : svd.interrupts) {
    if (interrupt.name.size() > options.max_name_bytes) {
      std::abort();
    }
  }
  return 0;
}
