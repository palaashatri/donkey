#!/usr/bin/env python3
"""Writes the synthetic firmware fixture for G30-T3 (see PROVENANCE.md).

Deterministic: fixed words, no timestamps. Layout of ``firmware.bin``
(0x2000 bytes), placed by ``memory_map.txt`` in this directory:

- file offset 0x0000, 0x100 bytes: the Cortex-M vector table (64 words) at
  flash 0x08000000. Word 0 is the initial stack pointer (inside RAM), word 1
  the reset handler (odd, into the code slice), words 2 and 15 odd handlers,
  words 16 and 17 IRQ 0/1 handlers, the rest zero / even / out-of-image
  unused slots.
- file offset 0x1000, 0x1000 bytes: filler code at flash 0x08001000. The
  bytes are never asserted decoded (Thumb lifting is G13); they exist so the
  handler addresses land inside an executable file-backed slice.

Regenerate with:  python tests/fixtures/firmware/make_sample_firmware.py
"""

import struct
from pathlib import Path

HERE = Path(__file__).parent

FLASH = 0x08000000
RAM_TOP = 0x20008000  # inside the RAM region of memory_map.txt

words = [0] * 64
words[0] = RAM_TOP
words[1] = FLASH + 0x1000 + 1  # reset handler, Thumb bit set
words[2] = FLASH + 0x1100 + 1  # NMI slot handler
words[3] = 0  # unused
words[4] = FLASH  # even: unused slot, not an error
words[5] = 0xDEADBEF1  # odd but outside the image: unused slot
words[15] = FLASH + 0x1200 + 1
words[16] = FLASH + 0x1300 + 1  # IRQ 0 (DEMO_UART_IRQ in device.svd)
words[17] = FLASH + 0x1400 + 1  # IRQ 1 (DEMO_TIMER_IRQ in device.svd)

image = bytearray(0x2000)
image[0 : 64 * 4] = struct.pack("<64I", *words)
# Filler in the code slice; content is irrelevant (never decoded here) but
# keep it uniform so the file is stable byte for byte.
for i in range(0x1000, 0x2000):
    image[i] = 0x00

(HERE / "firmware.bin").write_bytes(bytes(image))
print(f"wrote {HERE / 'firmware.bin'} ({len(image)} bytes)")
