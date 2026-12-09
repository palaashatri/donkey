// libFuzzer entry point for the GDB remote serial protocol reader (G14-T1).
// The adapter treats every byte a GDB server sends as untrusted: this harness
// feeds arbitrary bytes through the framing decoder and every reply parser,
// and checks that a decoded payload re-encodes to a frame that decodes back to
// itself.
//
// Build: cmake -DDONKEY_BUILD_FUZZERS=ON with clang (see CMakeLists.txt)
// Run:   build/fuzz-rsp/fuzz_rsp <scratch corpus copy> -max_total_time=60

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include "gdb_remote_protocol.h"

namespace remote = donkey::debug::remote;

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  constexpr std::size_t kMaxFuzzInput = 1U * 1024U * 1024U;
  if (size > kMaxFuzzInput) {
    return 0;
  }

  remote::PacketDecoder decoder(4096);
  for (std::size_t i = 0; i < size; ++i) {
    const auto event = decoder.feed(static_cast<std::byte>(data[i]));
    if (event.kind != remote::EventKind::Packet) {
      continue;
    }
    // Whatever was accepted must survive the encoder.
    remote::PacketDecoder check(16 * 1024);
    remote::DecodeEvent round;
    const std::string frame = remote::encode_packet(event.payload);
    for (char c : frame) {
      const auto next = check.feed(static_cast<std::byte>(static_cast<unsigned char>(c)));
      if (next.kind != remote::EventKind::None) {
        round = next;
      }
    }
    if (round.kind != remote::EventKind::Packet || round.payload != event.payload) {
      std::abort();
    }
  }

  const std::string_view text(reinterpret_cast<const char*>(data), size);
  (void)remote::parse_qsupported(text);
  (void)remote::parse_stop_reply(text);
  (void)remote::parse_target_xml(text);
  (void)remote::parse_libraries_xml(text);
  std::vector<std::uint64_t> ids;
  (void)remote::parse_thread_list(text, ids);
  (void)remote::hex_decode(text);
  (void)remote::unescape_payload(text, 64 * 1024);
  (void)remote::expand_run_length(text, 64 * 1024);
  return 0;
}
