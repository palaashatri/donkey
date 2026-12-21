# Donkey

Donkey is a free, open-source, native binary reverse-engineering suite: a disassembler, analysis graphs, a decompiler and a debugger, written in C++20 with a Dear ImGui + SDL3 desktop shell and a headless core that also runs from the command line.

![Workspace on Linux x86-64](docs/images/screenshots/linux-x86_64/03-loop-and-dwarf.png)
![ELF x86-64 decompiler and stack frame variable recovery](docs/images/donkey-decompiler-x86.png)
![Native debugger stopped at a breakpoint](docs/images/donkey-linux-native-debugger.png)

## Features

- Imports ELF, PE and Mach-O (32/64-bit, fat Mach-O, raw), plus relocatable objects, static archives, Intel HEX, S-records, ELF core files and Windows minidumps; every reader is bounds-checked against malformed input.
- Disassembly for x86, x86-64 and AArch64, with decode-only support for 32-bit ARM, RISC-V, MIPS and PowerPC.
- Functions, CFG, call graph, strings, cross-references and jump-table recovery.
- A verified-IR decompiler: every result marked Complete is executed and compared with the compiled code.
- SQLite projects with undo/redo and crash-safe backup/restore, and safe patching from the GUI hex editor or `donkey-cli`.
- A native debugger on Linux (x86-64/AArch64) and Windows (x64): breakpoints, stepping, registers, memory, call stack, and ASLR-aware static/runtime mapping.
- DWARF 2-5 and PDB 7.00 debug information, C++ demangling and RTTI, library function signatures and type libraries.
- Scripting through a JSON-RPC server (`donkey-cli serve`) with an optional Python client, and versioned C ABI plugins.
- A desktop workbench and a CLI, packaged for Linux, macOS and Windows.

## Requirements

CMake ≥ 3.25, Ninja and a C++20 compiler (GCC 13+, Clang 16+/AppleClang, MinGW-w64 GCC 13+). Dependencies are fetched with `FetchContent` at pinned commits. Building the desktop app on Linux needs the X11/Wayland development headers SDL3 uses (see `.github/workflows/ci.yml` for the exact list).

## Build

```bash
# Headless core and CLI (replace macos with linux or windows):
cmake --preset headless-macos
cmake --build --preset headless-macos --parallel
ctest --preset headless-macos --output-on-failure

# Desktop app (dev-macos, dev-linux, dev-windows):
cmake --preset dev-linux
cmake --build --preset dev-linux --parallel

# Release packages (package-linux, package-macos, package-windows):
cmake --preset package-linux
cmake --build --preset package-linux --parallel
cd build/package-linux && cpack
```

`-DDONKEY_USE_SYSTEM_SQLITE=ON` links the system SQLite instead of the pinned amalgamation (for distribution packagers).

## Install

Download the package for your system from the [releases page](https://github.com/palaashatri/donkey/releases) (tagged builds) or from the artifacts of the latest `package` workflow run.

- **Debian/Ubuntu:** `sudo apt install ./donkey-<version>-linux-x86_64.deb`
- **Fedora/RHEL/openSUSE:** `sudo dnf install ./donkey-<version>-linux-x86_64.rpm`
- **Other Linux:** extract the `.tar.gz` and run `bin/donkey` / `bin/donkey-cli` (or copy `bin` and `share` under `/usr/local`).
- **macOS:** open the `.dmg` and drag **Donkey.app** to Applications. The build is ad-hoc signed, so the first launch needs right-click → Open (or `xattr -dr com.apple.quarantine /Applications/Donkey.app`). The CLI is at `Donkey.app/Contents/MacOS/donkey-cli`.
- **Windows:** run the `setup.exe` (it can add `donkey-cli` to `PATH`), or unzip the portable `.zip` anywhere. SmartScreen may warn because the installer is not code-signed.

## Run

The desktop app is `donkey`; the scriptable tool is `donkey-cli`. From a build tree:

```bash
./build/dev-linux/apps/donkey/donkey tests/fixtures/binaries/tiny-elf-x86_64
```

Opening a file never executes it. Only the debugger runs a program, after you confirm.

## License

MIT. See [LICENSE](LICENSE). Released binaries include third-party components; see [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES).
