# .i64 header multi-sample verification (F33)

Samples: all 5 `.i64` files in `C:\Users\palaa\code\re-comparison\scratch\ida\`.
Method: own hexdump of the first 0x100 bytes of each file (read-only read); fields decoded
little-endian at the named offsets. F33's original single-sample dump
(`i64-header-hexdump.txt`) matches `tiny-pe-x86_64.exe.i64`.

| file | size | magic @0x00 | marker @+0x1a | @+0x1e | @+0x20 / @+0x22 | GUID bytes @+0x60 |
|---|---|---|---|---|---|---|
| stack_argument-x86_64.i64 | 123890 | IDA2 | 0xAABBCCDD | 0x038e | 0x0000 / 0x0140 | 96 64 55 13 d8 c6 64 de a6 47 6c 63 59 00 00 00 |
| tiny-macho-arm64.i64 | 91124 | IDA2 | 0xAABBCCDD | 0x038e | 0x0000 / 0x00c0 | 98 ea 4a 79 d3 07 2c 1a b7 75 0f 9b b4 00 00 00 |
| tiny-pe-i386.exe.i64 | 82788 | IDA2 | 0xAABBCCDD | 0x038e | 0x0000 / 0x00c0 | d1 a3 60 d3 96 f9 41 b1 15 e7 0f 68 b8 00 00 00 |
| tiny-pe-x86_64.exe.i64 | 82798 | IDA2 | 0xAABBCCDD | 0x038e | 0x0000 / 0x00c0 | 72 37 25 1e c2 a1 41 e5 11 9f 47 d5 c3 00 00 00 |
| windows-exceptions-cpp-x64.exe.i64 | 325697 | IDA2 | 0xAABBCCDD | 0x038e | 0x0000 / 0x03e0 | 5c 16 df 32 52 c3 2d 10 81 fc 45 bb b1 00 00 00 |

## Per-claim verdicts

1. Magic "IDA2" at start: **CONFIRMED** (5/5).
2. Marker 0xAABBCCDD at +0x1a: **CONFIRMED** (5/5), stored little-endian as `dd cc bb aa`.
3. Version-like 0x038e at +0x1e: **CONFIRMED** (5/5), stored little-endian as `8e 03`.
4. Version-like 0x00c0 at +0x20: **REFUTED as stated**. In all 5 samples the u16 at +0x20 is
   `0x0000`. The 0x00c0 value is at **+0x22** (off by two), and even there it is not constant:
   `0x00c0` (tiny samples), `0x0140` (stack_argument), `0x03e0` (windows-exceptions) - it
   **VARIES** per database.
5. 16-byte GUID-like value at +0x60: **CONFIRMED** (5/5) as a 16-byte field, but the value is
   **per-database** (all 5 differ). Only the first 13 bytes vary; `+0x6d..+0x6f` are `00 00 00`.

## Constant vs per-database

- Constant across all 5 samples: `IDA2` magic; prologue bytes 0x04-0x19; `0xAABBCCDD` at +0x1a;
  `0x038e` at +0x1e; `0x0000` at +0x20; zero fill +0x70..+0xdf.
- Per-database: u16 at +0x22, u16 at +0x2a, counter dwords at +0x40..+0x5f, the 16-byte value
  at +0x60, and the byte at +0xed.

## Defect for F33

F33's "+0x20 = 0x00c0" is corrected to "+0x22, per-database (0x00c0 only for the tiny samples)",
and the GUID wording should call the value per-database identity rather than a fixed constant.
