# Donkey

![Donkey workspace on Linux x86-64: a demo function with its DWARF prototype above verified pseudocode](docs/images/screenshots/linux-x86_64/03-loop-and-dwarf.png)
![Mach-O AArch64 workspace](docs/images/donkey-overview-macho.png)
![ELF x86-64 decompiler and stack frame variable recovery](docs/images/donkey-decompiler-x86.png)
![Native debugger stopped at a breakpoint on Linux](docs/images/donkey-linux-native-debugger.png)
![Hex editing with staged patches](docs/images/donkey-linux-hex-patch.png)

## Build / Run / Install

Install a package from the [releases page](https://github.com/palaashatri/donkey/releases) (tagged builds) or from the artifacts of the latest `package` workflow run.

- **Debian/Ubuntu:** `sudo apt install ./donkey-<version>-linux-x86_64.deb`
- **Fedora/RHEL/openSUSE:** `sudo dnf install ./donkey-<version>-linux-x86_64.rpm`
- **Other Linux:** extract the `.tar.gz` and run `bin/donkey` / `bin/donkey-cli` (or copy `bin` and `share` under `/usr/local`).
- **macOS:** open the `.dmg` and drag **Donkey.app** to Applications. The build is ad-hoc signed, so the first launch needs right-click → Open (or `xattr -dr com.apple.quarantine /Applications/Donkey.app`). The CLI is at `Donkey.app/Contents/MacOS/donkey-cli`.
- **Windows:** run the `setup.exe` (it can add `donkey-cli` to `PATH`), or unzip the portable `.zip` anywhere. SmartScreen may warn because the installer is not code-signed.

Build from source with CMake ≥ 3.25, Ninja and a C++20 compiler (GCC 13+, Clang 16+/AppleClang, MinGW-w64 GCC 13+):

```bash
# Headless core and CLI (replace macos with linux or windows):
cmake --preset headless-macos
cmake --build --preset headless-macos --parallel
ctest --preset headless-macos --output-on-failure

# Desktop app (dev-macos, dev-linux, dev-windows):
cmake --preset dev-linux
cmake --build --preset dev-linux --parallel
./build/dev-linux/apps/donkey/donkey tests/fixtures/binaries/tiny-elf-x86_64

# Release packages (package-linux, package-macos, package-windows):
cmake --preset package-linux
cmake --build --preset package-linux --parallel
cd build/package-linux && cpack
```

`-DDONKEY_USE_SYSTEM_SQLITE=ON` links the system SQLite instead of the pinned amalgamation (for distribution packagers).

## License

MIT. See [LICENSE](LICENSE). Released binaries include third-party components; see [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES).
