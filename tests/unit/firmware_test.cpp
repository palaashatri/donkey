#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "donkey/binary/firmware.h"
#include "donkey/binary/image.h"
#include "donkey/binary/svd.h"

// Synthetic firmware (tests/fixtures/firmware/): flash 0x08000000 with a
// 0x100-byte vector-table slice then a code slice at +0x1000, RAM at
// 0x20000000 with no file bytes. The bytes are never asserted decoded
// (Thumb lifting is G13).
namespace {

constexpr std::uint64_t kFlash = 0x08000000;
constexpr std::uint64_t kRam = 0x20000000;
constexpr std::uint64_t kReset = kFlash + 0x1000;

std::string valid_map_text() {
  return "# synthetic map\n"
         "arch arm\n"
         "bits 32\n"
         "endian little\n"
         "region FLASH 0x08000000 0x10000 r-x\n"
         "region RAM 0x20000000 0x10000 rw-\n"
         "file 0x0000 0x08000000 0x100\n"
         "file 0x1000 0x08001000 0x1000\n"
         "vector-table 0x08000000\n";
}

std::array<std::uint32_t, 64> valid_words() {
  std::array<std::uint32_t, 64> words{};
  words[0] = 0x20008000;  // inside RAM, 8-byte aligned
  words[1] = static_cast<std::uint32_t>(kReset + 1);
  words[2] = static_cast<std::uint32_t>(kFlash + 0x1100 + 1);
  words[3] = 0;                                   // unused
  words[4] = static_cast<std::uint32_t>(kFlash);  // even: unused
  words[5] = 0xDEADBEF1;                          // odd, outside the image: unused
  words[15] = static_cast<std::uint32_t>(kFlash + 0x1200 + 1);
  words[16] = static_cast<std::uint32_t>(kFlash + 0x1300 + 1);  // IRQ 0
  words[17] = static_cast<std::uint32_t>(kFlash + 0x1400 + 1);  // IRQ 1
  return words;
}

std::vector<std::byte> firmware_bytes(const std::array<std::uint32_t, 64>& words) {
  std::vector<std::byte> bytes(0x2000, std::byte{0});
  for (std::size_t i = 0; i < words.size(); ++i) {
    for (unsigned b = 0; b < 4; ++b) {
      bytes[i * 4 + b] = static_cast<std::byte>((words[i] >> (8U * b)) & 0xFFU);
    }
  }
  return bytes;
}

std::span<const std::byte> as_bytes(std::string_view text) noexcept {
  return {reinterpret_cast<const std::byte*>(text.data()), text.size()};
}

std::string replaced(std::string text, std::string_view from, std::string_view to) {
  const std::size_t at = text.find(from);
  EXPECT_NE(at, std::string::npos) << "pattern not in map: " << from;
  text.replace(at, from.size(), to);
  return text;
}

donkey::Result<donkey::BinaryImage> load_firmware(
    const std::string& map_text, const std::vector<std::byte>& bytes,
    const std::optional<std::string>& svd_text = std::nullopt) {
  auto map = donkey::parse_memory_map(map_text);
  if (!map) {
    return map.diagnostic();
  }
  donkey::LoadOptions options;
  options.memory_map = std::move(map.value());
  if (svd_text.has_value()) {
    auto svd = donkey::read_svd(as_bytes(svd_text.value()));
    if (!svd) {
      return svd.diagnostic();
    }
    options.svd = std::move(svd.value());
  }
  return donkey::parse_binary(bytes, "firmware.bin", options);
}

const donkey::Symbol* find_symbol(const donkey::BinaryImage& image, const std::string& name) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.name == name) {
      return &symbol;
    }
  }
  return nullptr;
}

const donkey::Symbol* find_symbol(const donkey::BinaryImage& image, const std::string& name,
                                  const std::string& module) {
  for (const donkey::Symbol& symbol : image.symbols) {
    if (symbol.name == name && symbol.module == module) {
      return &symbol;
    }
  }
  return nullptr;
}

std::string fixture_path(const std::string& name) {
  return std::string(DONKEY_FIXTURE_DIR) + "/firmware/" + name;
}

std::vector<std::byte> read_fixture_bytes(const std::string& name) {
  std::ifstream file(fixture_path(name), std::ios::binary);
  EXPECT_TRUE(file.good()) << fixture_path(name);
  const std::vector<char> chars{std::istreambuf_iterator<char>(file),
                                std::istreambuf_iterator<char>()};
  std::vector<std::byte> bytes(chars.size());
  if (!chars.empty()) {
    std::memcpy(bytes.data(), chars.data(), chars.size());
  }
  return bytes;
}

void expect_map_error(const std::string& text, const char* code,
                      const donkey::MemoryMapOptions& options = {}) {
  const auto map = donkey::parse_memory_map(text, options);
  ASSERT_FALSE(map.has_value()) << text;
  EXPECT_EQ(map.diagnostic().code, code) << map.diagnostic().message;
}

}  // namespace

TEST(FirmwareMap, ParsesRegionsSlicesAndSingletons) {
  const auto map = donkey::parse_memory_map(valid_map_text());
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;
  EXPECT_EQ(map.value().architecture, donkey::Architecture::Arm);
  EXPECT_TRUE(map.value().has_bits);
  EXPECT_EQ(map.value().bits, 32U);
  EXPECT_EQ(map.value().endian, donkey::Endian::Little);
  ASSERT_EQ(map.value().regions.size(), 2U);
  EXPECT_EQ(map.value().regions[0].name, "FLASH");
  EXPECT_EQ(map.value().regions[0].address, kFlash);
  EXPECT_EQ(map.value().regions[0].size, 0x10000U);
  EXPECT_TRUE(map.value().regions[0].readable);
  EXPECT_FALSE(map.value().regions[0].writable);
  EXPECT_TRUE(map.value().regions[0].executable);
  EXPECT_EQ(map.value().regions[1].name, "RAM");
  EXPECT_TRUE(map.value().regions[1].writable);
  EXPECT_FALSE(map.value().regions[1].executable);
  ASSERT_EQ(map.value().file_slices.size(), 2U);
  EXPECT_EQ(map.value().file_slices[0].file_offset, 0U);
  EXPECT_EQ(map.value().file_slices[0].address, kFlash);
  EXPECT_EQ(map.value().file_slices[0].size, 0x100U);
  EXPECT_EQ(map.value().file_slices[0].region_index, 0U);
  EXPECT_EQ(map.value().file_slices[1].file_offset, 0x1000U);
  EXPECT_EQ(map.value().file_slices[1].region_index, 0U);
  ASSERT_TRUE(map.value().vector_table.has_value());
  EXPECT_EQ(map.value().vector_table.value(), kFlash);
  EXPECT_FALSE(map.value().entry.has_value());
}

TEST(FirmwareMap, RefusesOverlappingRegions) {
  const std::string text =
      replaced(valid_map_text(), "region RAM 0x20000000", "region RAM 0x08008000");
  const auto map = donkey::parse_memory_map(text);
  ASSERT_FALSE(map.has_value());
  EXPECT_EQ(map.diagnostic().code, "fwmap.overlapping_regions");
  EXPECT_EQ(map.diagnostic().message.rfind("line 6:", 0), 0U) << map.diagnostic().message;
}

TEST(FirmwareMap, RefusesASliceOutsideAnyRegion) {
  expect_map_error(replaced(valid_map_text(), "file 0x1000 0x08001000", "file 0x1000 0x10001000"),
                   "fwmap.slice_outside_region");
  // Straddling the end of RAM is not inside exactly one region either.
  expect_map_error(
      replaced(valid_map_text(), "file 0x1000 0x08001000 0x1000", "file 0x1000 0x2000F000 0x2000"),
      "fwmap.slice_outside_region");
}

TEST(FirmwareMap, RefusesASlicePastEndOfFile) {
  const std::string text = valid_map_text();
  const auto map = donkey::parse_memory_map(text);
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;  // the map alone is consistent

  const auto bytes = firmware_bytes(valid_words());
  const std::vector<std::byte> truncated(bytes.begin(), bytes.begin() + 0x500);
  const auto past = load_firmware(text, truncated);
  ASSERT_FALSE(past.has_value());
  EXPECT_EQ(past.diagnostic().code, "fwmap.slice_past_end_of_file");

  const std::vector<std::byte> partial(bytes.begin(), bytes.begin() + 0x1800);
  const auto half = load_firmware(text, partial);
  ASSERT_FALSE(half.has_value());
  EXPECT_EQ(half.diagnostic().code, "fwmap.slice_past_end_of_file");
}

TEST(FirmwareMap, RefusesDuplicatesUnknownDirectivesAndWrappingSizes) {
  const std::string valid = valid_map_text();
  expect_map_error(valid + "arch aarch64\n", "fwmap.duplicate_directive");
  expect_map_error(valid + "entry 0x08001000\nentry 0x08001000\n", "fwmap.duplicate_directive");
  expect_map_error(valid + "vector-table 0x08000000\n", "fwmap.duplicate_directive");
  expect_map_error(replaced(valid, "region RAM", "region FLASH"), "fwmap.duplicate_name");
  expect_map_error(valid + "frobnicate 0x1000\n", "fwmap.unknown_directive");
  expect_map_error(
      replaced(valid, "region RAM 0x20000000 0x10000", "region RAM 0xFFFFFFFFFFFFF000 0x2000"),
      "fwmap.wrapping_range");
  expect_map_error(replaced(valid, "0x20000000 0x10000", "0x20000000 0x0"), "fwmap.zero_size");
  expect_map_error(replaced(valid, "file 0x1000 0x08001000 0x1000", "file 0x1000 0x08001000 0x0"),
                   "fwmap.zero_size");
  expect_map_error(replaced(valid, "0x08000000 0x10000", "0xZZ 0x10000"), "fwmap.bad_number");
  expect_map_error(replaced(valid, "rw-", "rwxq"), "fwmap.bad_perms");
  expect_map_error(replaced(valid, "bits 32", "bits 12"), "fwmap.bad_bits");
  expect_map_error(replaced(valid, "endian little", "endian middle"), "fwmap.bad_endian");
  expect_map_error(replaced(valid, "arch arm", "arch sparc"), "fwmap.bad_arch");
  expect_map_error(
      replaced(valid, "region FLASH 0x08000000 0x10000 r-x", "region FLASH 0x08000000"),
      "fwmap.syntax");
  // Overlapping slices, in address space and then only in the file.
  expect_map_error(valid + "file 0x0200 0x08000000 0x100\n", "fwmap.overlapping_slices");
  expect_map_error(valid + "file 0x0080 0x08002000 0x100\n", "fwmap.overlapping_slices");
  // Caps.
  donkey::MemoryMapOptions one_region;
  one_region.max_regions = 1;
  expect_map_error(valid, "fwmap.too_many_regions", one_region);
  donkey::MemoryMapOptions two_lines;
  two_lines.max_lines = 2;
  expect_map_error(valid, "fwmap.too_many_lines", two_lines);
  donkey::MemoryMapOptions tiny_span;
  tiny_span.max_mapped_bytes = 0x1000;
  expect_map_error(valid, "fwmap.too_large", tiny_span);
  expect_map_error("arch arm\nbits 32\nendian little\n", "fwmap.no_regions");
  expect_map_error("arch arm\nregion FLASH 0x08000000 0x1000 r-x\n", "fwmap.no_file_slices");
}

TEST(FirmwareMap, RamWithoutFileBytesIsStillASegment) {
  const auto image = load_firmware(valid_map_text(), firmware_bytes(valid_words()));
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  EXPECT_EQ(image.value().format, donkey::BinaryFormat::Raw);
  EXPECT_EQ(image.value().format_detail, "firmware (user memory map)");
  ASSERT_EQ(image.value().segments.size(), 3U);
  EXPECT_EQ(image.value().segments.front().virtual_address, kFlash);
  const donkey::Segment* ram = nullptr;
  for (const donkey::Segment& segment : image.value().segments) {
    if (segment.name == "RAM") {
      ram = &segment;
    }
  }
  ASSERT_NE(ram, nullptr);
  EXPECT_EQ(ram->virtual_address, kRam);
  EXPECT_EQ(ram->virtual_size, 0x10000U);
  EXPECT_EQ(ram->file_size, 0U);
  EXPECT_TRUE(ram->writable);
  ASSERT_EQ(image.value().sections.size(), 2U);  // one per file slice, none for bare RAM
}

TEST(FirmwareMap, EntryComesFromVectorTableThenLowestSlice) {
  const auto bytes = firmware_bytes(valid_words());
  const auto from_table = load_firmware(valid_map_text(), bytes);
  ASSERT_TRUE(from_table.has_value()) << from_table.diagnostic().message;
  EXPECT_EQ(from_table.value().entry_point, kReset);

  const std::string no_table = replaced(valid_map_text(), "vector-table 0x08000000\n", "");
  const auto from_slice = load_firmware(no_table, bytes);
  ASSERT_TRUE(from_slice.has_value()) << from_slice.diagnostic().message;
  EXPECT_EQ(from_slice.value().entry_point, kFlash);

  const auto explicit_entry = load_firmware(valid_map_text() + "entry 0x08002000\n", bytes);
  ASSERT_TRUE(explicit_entry.has_value()) << explicit_entry.diagnostic().message;
  EXPECT_EQ(explicit_entry.value().entry_point, 0x08002000U);
}

TEST(VectorTable, ResetHandlerBecomesTheEntryPoint) {
  const auto bytes = firmware_bytes(valid_words());
  const auto map = donkey::parse_memory_map(valid_map_text());
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;
  const auto table = donkey::read_cortex_m_vector_table(bytes, map.value());
  ASSERT_TRUE(table.has_value()) << table.diagnostic().message;
  EXPECT_EQ(table.value().initial_stack_pointer, 0x20008000U);
  EXPECT_EQ(table.value().reset_handler, kReset);

  const auto image = load_firmware(valid_map_text(), bytes);
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  EXPECT_EQ(image.value().entry_point, kReset);
  const auto offset = image.value().va_to_file_offset(kReset);
  ASSERT_TRUE(offset.has_value()) << offset.diagnostic().message;
  EXPECT_EQ(offset.value(), 0x1000U);
}

TEST(VectorTable, RefusesAMisalignedOrNonRamStackPointer) {
  const auto refused = [](std::uint32_t stack_pointer) {
    auto words = valid_words();
    words[0] = stack_pointer;
    return load_firmware(valid_map_text(), firmware_bytes(words));
  };
  for (const std::uint32_t sp : {0x20008001U, 0x08008000U, 0U, 0x20010008U}) {
    const auto image = refused(sp);
    ASSERT_FALSE(image.has_value()) << std::hex << sp;
    EXPECT_EQ(image.diagnostic().code, "fw.bad_vector_table");
    EXPECT_NE(image.diagnostic().message.find("word 0"), std::string::npos)
        << image.diagnostic().message;
  }
  // The top of the RAM region is the top-of-stack pointer of a down-growing
  // stack, so it is accepted.
  const auto top = refused(0x20010000);
  ASSERT_TRUE(top.has_value()) << top.diagnostic().message;
}

TEST(VectorTable, RefusesANonThumbOrOutOfImageResetHandler) {
  const auto refused = [](std::uint32_t reset) {
    auto words = valid_words();
    words[1] = reset;
    return load_firmware(valid_map_text(), firmware_bytes(words));
  };
  for (const std::uint32_t reset :
       {static_cast<std::uint32_t>(kReset),           // even: no Thumb bit
        static_cast<std::uint32_t>(kFlash + 0x9001),  // in FLASH region, no file slice
        0x20001001U}) {                               // in RAM: not executable file bytes
    const auto image = refused(reset);
    ASSERT_FALSE(image.has_value()) << std::hex << reset;
    EXPECT_EQ(image.diagnostic().code, "fw.bad_vector_table");
    EXPECT_NE(image.diagnostic().message.find("word 1"), std::string::npos)
        << image.diagnostic().message;
  }

  // A table whose first 16 words cross out of its slice is refused at word 0.
  const std::string crossing =
      replaced(valid_map_text(), "vector-table 0x08000000", "vector-table 0x080000F0");
  const auto image = load_firmware(crossing, firmware_bytes(valid_words()));
  ASSERT_FALSE(image.has_value());
  EXPECT_EQ(image.diagnostic().code, "fw.bad_vector_table");
  EXPECT_NE(image.diagnostic().message.find("word 0"), std::string::npos)
      << image.diagnostic().message;
}

TEST(VectorTable, HandlersBecomeSymbolsAndUnusedSlotsDoNot) {
  const auto bytes = firmware_bytes(valid_words());
  const auto map = donkey::parse_memory_map(valid_map_text());
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;
  const auto table = donkey::read_cortex_m_vector_table(bytes, map.value());
  ASSERT_TRUE(table.has_value()) << table.diagnostic().message;
  ASSERT_EQ(table.value().handlers.size(), 4U);
  EXPECT_EQ(table.value().handlers[0].index, 2U);
  EXPECT_EQ(table.value().handlers[0].address, kFlash + 0x1100);
  EXPECT_EQ(table.value().handlers[1].index, 15U);
  EXPECT_EQ(table.value().handlers[2].index, 16U);
  EXPECT_EQ(table.value().handlers[3].index, 17U);

  const auto image = load_firmware(valid_map_text(), bytes);
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  const donkey::Symbol* nmi = find_symbol(image.value(), "handler_2");
  ASSERT_NE(nmi, nullptr);
  EXPECT_EQ(nmi->kind, donkey::SymbolKind::Function);
  EXPECT_EQ(nmi->address, kFlash + 0x1100);
  ASSERT_NE(find_symbol(image.value(), "handler_15"), nullptr);
  ASSERT_NE(find_symbol(image.value(), "handler_16"), nullptr);
  ASSERT_NE(find_symbol(image.value(), "handler_17"), nullptr);
  EXPECT_EQ(image.value().symbol_at(kReset), nullptr);  // reset is the entry, not a handler symbol
  EXPECT_EQ(image.value().symbol_at(kFlash), nullptr);  // even slot (word 4)
  EXPECT_EQ(image.value().symbol_at(0xDEADBEF0U), nullptr);  // out-of-image slot (word 5)
  std::size_t handlers = 0;
  for (const donkey::Symbol& symbol : image.value().symbols) {
    handlers += symbol.name.starts_with("handler_") ? 1U : 0U;
  }
  EXPECT_EQ(handlers, 4U);
}

TEST(Svd, ReadsPeripheralsRegistersFieldsAndInterrupts) {
  const auto index = donkey::read_svd(read_fixture_bytes("device.svd"));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  ASSERT_EQ(index.value().peripherals.size(), 2U);
  const donkey::SvdPeripheral& uart = index.value().peripherals[0];
  EXPECT_EQ(uart.name, "DEMO_UART");
  EXPECT_TRUE(uart.has_base_address);
  EXPECT_EQ(uart.base_address, 0x40011000U);
  ASSERT_TRUE(uart.has_address_block_size);
  EXPECT_EQ(uart.address_block_size, 0x1000U);
  ASSERT_EQ(uart.registers.size(), 2U);
  EXPECT_EQ(uart.registers[0].name, "DR");
  EXPECT_EQ(uart.registers[0].address_offset, 0U);
  ASSERT_EQ(uart.registers[0].fields.size(), 2U);
  EXPECT_EQ(uart.registers[0].fields[0].name, "DATA");
  EXPECT_EQ(uart.registers[0].fields[0].bit_offset, 0U);
  EXPECT_EQ(uart.registers[0].fields[0].bit_width, 8U);
  EXPECT_EQ(uart.registers[0].fields[1].name, "FLAGS");  // from bitRange lsb=8/msb=15
  EXPECT_EQ(uart.registers[0].fields[1].bit_offset, 8U);
  EXPECT_EQ(uart.registers[0].fields[1].bit_width, 8U);
  EXPECT_EQ(uart.registers[1].name, "CR");
  EXPECT_EQ(uart.registers[1].address_offset, 4U);
  ASSERT_EQ(uart.interrupts.size(), 1U);
  EXPECT_EQ(uart.interrupts[0].name, "DEMO_UART_IRQ");
  EXPECT_EQ(uart.interrupts[0].value, 0U);
  EXPECT_EQ(uart.interrupts[0].peripheral, "DEMO_UART");

  const donkey::SvdPeripheral& timer = index.value().peripherals[1];
  EXPECT_EQ(timer.name, "DEMO_TIMER");
  EXPECT_EQ(timer.derived_from, "DEMO_UART");
  EXPECT_EQ(timer.base_address, 0x40012000U);
  EXPECT_TRUE(timer.registers.empty());  // inherits DEMO_UART's
  ASSERT_EQ(timer.interrupts.size(), 1U);
  EXPECT_EQ(timer.interrupts[0].name, "DEMO_TIMER_IRQ");
  EXPECT_EQ(timer.interrupts[0].value, 1U);
  EXPECT_EQ(index.value().interrupts.size(), 2U);
}

TEST(Svd, ReadsBracketBitRangeAndDirectLsbMsbFields) {
  const std::string xml =
      "<device><peripherals><peripheral><name>P</name><baseAddress>0x40000000</baseAddress>"
      "<registers><register><name>R</name><addressOffset>0</addressOffset><fields>"
      "<field><name>BR</name><bitRange>[15:8]</bitRange></field>"
      "<field><name>ONE</name><bitRange>[0:0]</bitRange></field>"
      "<field><name>LM</name><lsb>4</lsb><msb>7</msb></field>"
      "</fields></register></registers></peripheral></peripherals></device>";
  const auto parsed = donkey::read_svd(as_bytes(xml));
  ASSERT_TRUE(parsed.has_value()) << parsed.diagnostic().message;
  ASSERT_EQ(parsed.value().peripherals.size(), 1U);
  ASSERT_EQ(parsed.value().peripherals[0].registers.size(), 1U);
  const auto& fields = parsed.value().peripherals[0].registers[0].fields;
  ASSERT_EQ(fields.size(), 3U);
  EXPECT_EQ(fields[0].name, "BR");
  EXPECT_EQ(fields[0].bit_offset, 8U);
  EXPECT_EQ(fields[0].bit_width, 8U);
  EXPECT_EQ(fields[1].name, "ONE");
  EXPECT_EQ(fields[1].bit_offset, 0U);
  EXPECT_EQ(fields[1].bit_width, 1U);
  EXPECT_EQ(fields[2].name, "LM");
  EXPECT_EQ(fields[2].bit_offset, 4U);
  EXPECT_EQ(fields[2].bit_width, 4U);

  const auto wrap_field = [](const char* inner) {
    return std::string(
               "<device><peripherals><peripheral><name>P</name><baseAddress>0x40000000</"
               "baseAddress><registers><register><name>R</name><addressOffset>0</"
               "addressOffset><fields><field><name>F</name>") +
           inner + "</field></fields></register></registers></peripheral></peripherals></device>";
  };
  for (const char* bad : {"<bitRange>[4:8]</bitRange>", "<bitRange>[8:]</bitRange>",
                          "<bitRange>8:4</bitRange>", "<bitRange>[0x8:0]</bitRange>"}) {
    const auto res = donkey::read_svd(as_bytes(wrap_field(bad)));
    ASSERT_FALSE(res.has_value()) << bad;
    EXPECT_EQ(res.diagnostic().code, "svd.bad_field") << bad;
  }
  const auto missing_msb = donkey::read_svd(as_bytes(wrap_field("<lsb>4</lsb>")));
  ASSERT_FALSE(missing_msb.has_value());
  EXPECT_EQ(missing_msb.diagnostic().code, "svd.bad_number");
}

TEST(Svd, ResolvesDerivedFromAndRefusesCycles) {
  const auto index = donkey::read_svd(read_fixture_bytes("device.svd"));
  ASSERT_TRUE(index.has_value()) << index.diagnostic().message;
  const donkey::SvdPeripheral* timer = index.value().find_peripheral("DEMO_TIMER");
  ASSERT_NE(timer, nullptr);
  const donkey::SvdPeripheral* source = index.value().derived_source(*timer);
  ASSERT_NE(source, nullptr);
  EXPECT_EQ(source->name, "DEMO_UART");
  const donkey::SvdPeripheral* effective = index.value().effective_registers_source(*timer);
  ASSERT_NE(effective, nullptr);
  EXPECT_EQ(effective->name, "DEMO_UART");
  EXPECT_EQ(effective->registers.size(), 2U);
  std::uint64_t base = 0;
  ASSERT_TRUE(index.value().effective_base_address(*timer, base));
  EXPECT_EQ(base, 0x40012000U);  // its own base wins over the source's

  const auto self = donkey::read_svd(
      as_bytes("<device><peripherals><peripheral><name>A</name><derivedFrom>A</derivedFrom>"
               "<baseAddress>0x40000000</baseAddress></peripheral></peripherals></device>"));
  ASSERT_FALSE(self.has_value());
  EXPECT_EQ(self.diagnostic().code, "svd.derived_cycle");

  const auto forward = donkey::read_svd(
      as_bytes("<device><peripherals>"
               "<peripheral><name>A</name><derivedFrom>B</derivedFrom>"
               "<baseAddress>0x40000000</baseAddress></peripheral>"
               "<peripheral><name>B</name><baseAddress>0x40001000</baseAddress></peripheral>"
               "</peripherals></device>"));
  ASSERT_FALSE(forward.has_value());
  EXPECT_EQ(forward.diagnostic().code, "svd.unknown_derived_from");

  std::string chain = "<device><peripherals>";
  chain += "<peripheral><name>P0</name><baseAddress>0x40000000</baseAddress></peripheral>";
  for (int i = 1; i <= 9; ++i) {
    chain += "<peripheral><name>P" + std::to_string(i) + "</name><derivedFrom>P" +
             std::to_string(i - 1) +
             "</derivedFrom><baseAddress>0x40000000</baseAddress>"
             "</peripheral>";
  }
  chain += "</peripherals></device>";
  const auto too_long = donkey::read_svd(as_bytes(chain));
  ASSERT_FALSE(too_long.has_value());
  EXPECT_EQ(too_long.diagnostic().code, "svd.derived_chain_too_long");
}

TEST(Svd, RefusesTruncatedUnboundedAndDuplicateInput) {
  const auto expect_code = [](const std::string& text, const char* code,
                              const donkey::SvdOptions& options = {}) {
    const auto parsed = donkey::read_svd(as_bytes(text), options);
    EXPECT_FALSE(parsed.has_value()) << text;
    if (parsed) {
      return donkey::Status::Success;
    }
    EXPECT_EQ(parsed.diagnostic().code, code) << parsed.diagnostic().message;
    return parsed.diagnostic().status;
  };

  const auto fixture = read_fixture_bytes("device.svd");
  const std::span<const std::byte> truncated(fixture.data(), 200);
  const auto cut = donkey::read_svd(truncated);
  ASSERT_FALSE(cut.has_value());
  EXPECT_EQ(cut.diagnostic().code, "svd.truncated");
  EXPECT_EQ(expect_code("", "svd.truncated"), donkey::Status::InvalidInput);
  expect_code("<device><peripherals></device>", "svd.mismatched_tag");
  expect_code(
      "<device><peripherals>"
      "<peripheral><name>A</name><baseAddress>0x40000000</baseAddress></peripheral>"
      "<peripheral><name>A</name><baseAddress>0x40001000</baseAddress></peripheral>"
      "</peripherals></device>",
      "svd.duplicate_peripheral");
  const std::string long_name(129, 'A');
  EXPECT_EQ(expect_code("<device><peripherals><peripheral><name>" + long_name +
                            "</name><baseAddress>0x40000000</baseAddress></peripheral>"
                            "</peripherals></device>",
                        "svd.name_too_long"),
            donkey::Status::ResourceLimit);
  expect_code(
      "<device><peripherals><peripheral><name>A</name>"
      "<baseAddress>0x40000000</baseAddress><registers><register><name>R</name>"
      "<description>a&nbsp;b</description><addressOffset>0</addressOffset></register>"
      "</registers></peripheral></peripherals></device>",
      "svd.bad_entity");
  expect_code(
      "<device><peripherals><peripheral><name>A</name>"
      "<baseAddress>0x40000000</baseAddress><registers><register><name>R</name>"
      "<description><![CDATA[x]]></description><addressOffset>0</addressOffset></register>"
      "</registers></peripheral></peripherals></device>",
      "svd.cdata_refused");
  expect_code(
      "<device><peripherals><peripheral><name>A</name>"
      "<baseAddress>0xZZ</baseAddress></peripheral></peripherals></device>",
      "svd.bad_number");
  std::string deep = "<device>";
  for (int i = 0; i < 40; ++i) {
    deep += "<x>";
  }
  for (int i = 0; i < 40; ++i) {
    deep += "</x>";
  }
  deep += "</device>";
  EXPECT_EQ(expect_code(deep, "svd.too_deep"), donkey::Status::ResourceLimit);

  // The fixture declares two registers; a one-register cap refuses it.
  donkey::SvdOptions one_register;
  one_register.max_registers = 1;
  const auto capped = donkey::read_svd(fixture, one_register);
  ASSERT_FALSE(capped.has_value());
  EXPECT_EQ(capped.diagnostic().code, "svd.too_many_registers");
  EXPECT_EQ(capped.diagnostic().status, donkey::Status::ResourceLimit);
}

TEST(Firmware, SvdNamesRegistersAndInterruptHandlers) {
  const auto svd_bytes = read_fixture_bytes("device.svd");
  const std::string svd_text(reinterpret_cast<const char*>(svd_bytes.data()), svd_bytes.size());
  const auto image = load_firmware(valid_map_text(), firmware_bytes(valid_words()), svd_text);
  ASSERT_TRUE(image.has_value()) << image.diagnostic().message;
  EXPECT_FALSE(image.value().partial);  // labels never change the completeness claim
  EXPECT_NE(image.value().format_detail.find("firmware (user memory map)"), std::string::npos);
  EXPECT_NE(image.value().format_detail.find("user-supplied SVD"), std::string::npos)
      << image.value().format_detail;

  const donkey::Symbol* dr = find_symbol(image.value(), "DR", "DEMO_UART");
  ASSERT_NE(dr, nullptr);
  EXPECT_EQ(dr->kind, donkey::SymbolKind::Object);
  EXPECT_EQ(dr->address, 0x40011000U);
  const donkey::Symbol* cr = find_symbol(image.value(), "CR", "DEMO_UART");
  ASSERT_NE(cr, nullptr);
  EXPECT_EQ(cr->address, 0x40011004U);
  // The derived peripheral's registers sit at its own base, module is itself.
  const donkey::Symbol* timer_dr = find_symbol(image.value(), "DR", "DEMO_TIMER");
  ASSERT_NE(timer_dr, nullptr);
  EXPECT_EQ(timer_dr->address, 0x40012000U);

  const donkey::Symbol* uart_irq = find_symbol(image.value(), "DEMO_UART_IRQ");
  ASSERT_NE(uart_irq, nullptr);
  EXPECT_EQ(uart_irq->kind, donkey::SymbolKind::Function);
  EXPECT_EQ(uart_irq->address, kFlash + 0x1300);
  EXPECT_EQ(uart_irq->module, "DEMO_UART");
  const donkey::Symbol* timer_irq = find_symbol(image.value(), "DEMO_TIMER_IRQ");
  ASSERT_NE(timer_irq, nullptr);
  EXPECT_EQ(timer_irq->address, kFlash + 0x1400);
  ASSERT_NE(find_symbol(image.value(), "handler_2"), nullptr);  // unnamed slots keep their label

  // Without an SVD the same image has plain handler labels and no registers.
  const auto plain = load_firmware(valid_map_text(), firmware_bytes(valid_words()));
  ASSERT_TRUE(plain.has_value()) << plain.diagnostic().message;
  EXPECT_EQ(find_symbol(plain.value(), "DR", "DEMO_UART"), nullptr);
  EXPECT_EQ(find_symbol(plain.value(), "DEMO_UART_IRQ"), nullptr);
  ASSERT_NE(find_symbol(plain.value(), "handler_16"), nullptr);
}

TEST(Firmware, LoadsTheGeneratedFixtureFromDisk) {
  const auto map = donkey::parse_memory_map(read_fixture_bytes("memory_map.txt"));
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;
  const auto svd = donkey::read_svd(read_fixture_bytes("device.svd"));
  ASSERT_TRUE(svd.has_value()) << svd.diagnostic().message;
  donkey::LoadOptions options;
  options.memory_map = map.value();
  options.svd = svd.value();
  const auto loaded = donkey::load_binary_file(fixture_path("firmware.bin"), options);
  ASSERT_TRUE(loaded.has_value()) << loaded.diagnostic().message;
  EXPECT_EQ(loaded.value().entry_point, kReset);
  ASSERT_NE(find_symbol(loaded.value(), "DR", "DEMO_UART"), nullptr);
  ASSERT_NE(find_symbol(loaded.value(), "DEMO_TIMER_IRQ"), nullptr);
}

TEST(Firmware, ConflictingLoadOptionsAreRefused) {
  const auto bytes = firmware_bytes(valid_words());
  const auto map = donkey::parse_memory_map(valid_map_text());
  ASSERT_TRUE(map.has_value()) << map.diagnostic().message;

  donkey::LoadOptions with_dyld;
  with_dyld.memory_map = map.value();
  with_dyld.dyld_image = "#0";
  const auto conflict = donkey::parse_binary(bytes, "firmware.bin", with_dyld);
  ASSERT_FALSE(conflict.has_value());
  EXPECT_EQ(conflict.diagnostic().code, "fwmap.conflicting_options");

  donkey::LoadOptions svd_dyld;
  svd_dyld.svd = donkey::SvdIndex{};
  svd_dyld.dyld_image = "#0";
  const auto svd_conflict = donkey::parse_binary(bytes, "firmware.bin", svd_dyld);
  ASSERT_FALSE(svd_conflict.has_value());
  EXPECT_EQ(svd_conflict.diagnostic().code, "svd.conflicting_options");
}
